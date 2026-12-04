/*********************************************
 *                                           *
 * autodocCmd                                *
 *                                           *
 * autodoc command line                      *
 *                                           *
 * media.cpp: supported media                *
 *                                           *
 *                                           *
 * (c) BOLL Engineering AG (www.boll.ch)     *
 *     all rights reserved                   *
 *                                           *
 *********************************************/

 /*

 This file is part of autodoc V14.
 
 Since Version 14 (2025) autodoc is free software:

 you can redistribute it and/or modify it under the terms of 
 the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 Autodoc is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with Autodoc. If not, see <http://www.gnu.org/licenses/>.

 */



#include "autodoc.h"
#include "media.h"
#include "frame.h"


// CMedia

CMedia::CMedia()
{
	// build up the list of media's
	// in general medias are hardcoded but the get enabled or disabled
	// their existence in the registry.

	// initialize tree
	pmedia = NULL;
	Media = FT_NONE;

	addMedia(FT_FORTINET, "fortigate","Fortigate Configuration Backup", "conf", "fortigate.adr");
	addMedia(FT_WSM,      "wsm",      "WatchGuard Fireware",			"xml", "fireware.adr");
	addMedia(FT_SONIC,    "sonic",    "SonicWALL export format",		"exp", "sonic.adr");
	addMedia(FT_PAN,	   "pan",	  "Paloalto Networks",              "xml", "pan.adr");
	addMedia(FT_XML,	   "xml",	  "Generic XML Type",              "xml", "");
}


void CMedia::addMedia (unsigned filetype, const char *regname, const char *desc, const char *extension, const char *report) {

	TmediaInfo *pm;

	if (pmedia == NULL) {

		pm = new TmediaInfo;
		pmedia = pm;

	} else {

		for (pm=pmedia; pm->next != NULL; pm=pm->next); // advance to end

		pm->next = new TmediaInfo;
		pm = pm->next;
	}

	pm->next = NULL;
	pm->filetype  = filetype;
	pm->regname   = regname;
	pm->desc	  = desc;
	pm->extension = extension;
	pm->report = report;
}


CMedia::~CMedia()
{
}


int CMedia::getMediaData (int fileType, int what, std::string &data) {

	// look for filetype index
	TmediaInfo *pm;

	for (pm=pmedia; pm != NULL; pm=pm->next) {

		if (fileType == pm->filetype) break;
	}
	if (pm == NULL) return 0; // Oops, not found


	switch (what) {
		case MD_COVER_TEXT:
			data = pm->coverText;
			break;
		case MD_COVER_TITLE:
			data = pm->coverTitle;
			break;
		case MD_HEADER_L:
			data = pm->headerLeft;
			break;
		case MD_HEADER_M:
			data = pm->headerMiddle;
			break;
		case MD_HEADER_R:
			data = pm->headerRight;
			break;
		case MD_FOOTER_L:
			data = pm->footerLeft;
			break;
		case MD_FOOTER_M:
			data = pm->footerMiddle;
			break;
		case MD_FOOTER_R:
			data = pm->footerRight;
			break;
		case MD_REPORT:
			data = pm->report;
			break;
		case MD_REGNAME:
			data = pm->regname;
			break;
	}
	return 1;
}

int CMedia::setMediaData (int fileType, int what, std::string data) {

	// look for filetype index


	TmediaInfo *pm;

	for (pm=pmedia; pm != NULL; pm=pm->next) {

		if ((fileType != FT_NONE) && (fileType != pm->filetype)) continue;

		switch (what) {
		case MD_COVER_TEXT:
			pm->coverText = data; 
			break;
		case MD_COVER_TITLE:
			pm->coverTitle = data;
			break;
		case MD_HEADER_L:
			pm->headerLeft = data;
			break;
		case MD_HEADER_M:
			pm->headerMiddle = data;
			break;
		case MD_HEADER_R:
			pm->headerRight = data;
			break;
		case MD_FOOTER_L:
			pm->footerLeft = data;
			break;
		case MD_FOOTER_M:
			pm->footerMiddle = data;
			break;
		case MD_FOOTER_R:
			pm->footerRight = data;
			break;
		case MD_REPORT:
			pm->report = data;
			break;
		}
	}
	return 1;
}

void CMedia::setMediaOnFS (int ftype) {
	getMediaData (ftype, MD_HEADER_L, fs.header[0]);
	getMediaData (ftype, MD_HEADER_M, fs.header[1]);
	getMediaData (ftype, MD_HEADER_R, fs.header[2]);
	getMediaData (ftype, MD_FOOTER_L, fs.footer[0]);
	getMediaData (ftype, MD_FOOTER_M, fs.footer[1]);
	getMediaData (ftype, MD_FOOTER_R, fs.footer[2]);

	std::string ctitle, ctext;
	getMediaData (ftype, MD_COVER_TEXT, ctext);
	getMediaData (ftype, MD_COVER_TITLE, ctitle);
	// must be done via this function or we miss TCL

	fs.SetCover ((char *)ctitle.c_str(), (char *)ctext.c_str());

}

// select correct file type.
//
// 1. check media name
// 2. check file content
// 3. check file extension 
//
// 
//int CMedia::mapFileType (char *name, std::string s) {

int CMedia::mapFileType (char *regname, char *filename, std::string s) {

	char *pc;
	pc = strrchr (filename, '.');

	if (pc) pc++;
	else pc = filename;	// no '.', maybe ext only.

	TmediaInfo *pm;

	// if regname is given, we force it even if it makes no sense

	if (regname && *regname) {
		for (pm=pmedia; pm != NULL; pm=pm->next) {

			if (regname == pm->regname) {

				cdeb << "Media Map(1): " << regname << std::endl;
				Media = pm->filetype;
				setMediaOnFS (Media);
				return pm->filetype;
			}
		}
	}
	

	// 3. check file content
	// (no guess for sonic, bad file format)

	std::string rname;

	cdeb << "Guess media: " << s.substr (0, 50) << std::endl;

	// fortinet is special, not really XML
	if (!s.compare (0, strlen("#config-version="), "#config-version=")) {
		rname = (char *)"fortigate";
	} 

	// can be WatchGuard or PAN (sometimes PAN uses this head?)

	if (s.find("<profile>") != std::string::npos) rname = "wsm";
	if (s.find("urldb=\"paloaltonetworks\"") != std::string::npos) rname = "pan";		
	if (s.find("<mgt-config>") != std::string::npos) rname = "pan";		

	cdeb << "Guesswork is: " << rname << std::endl;;
/*
	if (!s.compare (0, strlen("<?xml version="), "<?xml version=")) {
		regname = "wsm";
	}
	if (!s.compare (0, strlen("<config version="), "<config version=")) {
		regname = "pan";
	}
*/	

	for (pm=pmedia; pm != NULL; pm=pm->next) {

		// could be type or extension

		//cdeb << regname << " !==! " << pm->regname << std::endl;
		if (rname == pm->regname) {
			cdeb << "Media Map(3): " << rname << std::endl;
			Media = pm->filetype;
			setMediaOnFS (Media);
			return pm->filetype;
		}
	}

	if (pc == std::string("xml")) return FT_NONE;		// .xml not unique

	// 3. try extension

	for (pm=pmedia; pm != NULL; pm=pm->next) {

		// could be type or extension

		if (pc == pm->extension) {
			cdeb << "Media Map(4): " << pc << std::endl;
			Media = pm->filetype;
			setMediaOnFS (Media);
			
			return pm->filetype;
		}
	}
	return FT_NONE;
}

std::string CMedia::getFileDesc(int filetype) {

	TmediaInfo *pm;
	std::string desc = "none";

	for (pm=pmedia; pm != NULL; pm=pm->next) {

		if (filetype == pm->filetype) {
			return pm->desc;
		}
	}
	return desc;
}

void CMedia::listAllTypes (void) {

	// list all infos

	TmediaInfo *pm;

	printf ("%-20s %-10s %-16s %s\n", "TYPE", "EXT", "REPORT", "DESCRIPTION");
	for (pm=pmedia; pm != NULL; pm=pm->next) {

		printf ("%-20s %-10s %-16s %s\n", pm->regname.c_str(), pm->extension.c_str(), pm->report.c_str(), pm->desc.c_str());
	}
}
