/*********************************************
 *                                           *
 * autodocCmd                                * 
 *                                           *
 * autodoc command line tool                 *
 *                                           *
 * media definitions                         *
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


#ifndef __MEDIA_H
#define __MEDIA_H

#include "autodoc.h"


// File Types 
const int FT_NONE = 0;
const int FT_WSM = 6;			// WatchGuard
const int FT_FORTINET = 7;		// since V3 (3,4,5)
const int FT_SONIC = 10;		// SonicWALL .exp format
const int FT_PAN = 11;			// Palo Alto Networks
const int FT_XML = 100;			// Generic XML
const int FT_ADMF = 1000;

// Media data
const int MD_COVER_TEXT = 1;
const int MD_COVER_TITLE = 2;
const int MD_HEADER_L = 3;
const int MD_HEADER_M = 4;
const int MD_HEADER_R = 5;
const int MD_FOOTER_L = 6;
const int MD_FOOTER_M = 7;
const int MD_FOOTER_R = 8;
const int MD_REPORT = 9;
const int MD_REGNAME = 10;


// the table 
typedef struct SmediaInfo {
	struct SmediaInfo *next;   // linked list
	unsigned		filetype;
	std::string		regname;
	std::string		desc;
	std::string 	extension;
	std::string		report;
	std::string		coverText;
	std::string		coverTitle;
	std::string		headerLeft;
	std::string		headerMiddle;
	std::string		headerRight;
	std::string		footerLeft;
	std::string		footerMiddle;
	std::string		footerRight;
} TmediaInfo;

// **mediaInfo = {
//	{	MEDIA_WGWFS,	FT_WGCFG,	".cfg",		"WFS",	"WatchGuard WFS (*.cfg)" },
//		NULL,
//};


// CMedia

class CMedia 
{
public:
	// last Media selected, Media Types FT_..
	int	Media;
	TmediaInfo *pmedia;

public:
	CMedia();
	virtual ~CMedia();

	int m_fileTypes[100]; // should be enough for a while...

	int mapFileType (char *regname, char *filename, std::string content="");
	std::string getFileDesc(int filetype);
	void listAllTypes();

	void setMediaOnFS (int);	// copy media data to fs

	int getMediaData (int fileType, int what, std::string &data);
	int setMediaData (int fileType, int what, std::string data);

	int getCoverText    (std::string &p_data) { return getMediaData (Media, MD_COVER_TEXT, p_data); }
	int getCoverTitle   (std::string &p_data) { return getMediaData (Media, MD_COVER_TITLE, p_data); }
	int getFooterLeft   (std::string &p_data) { return getMediaData (Media, MD_FOOTER_L, p_data); }
	int getFooterMiddle (std::string &p_data) { return getMediaData (Media, MD_FOOTER_M, p_data); }
	int getFooterRight  (std::string &p_data) { return getMediaData (Media, MD_FOOTER_R, p_data); }
	int getHeaderLeft   (std::string &p_data) { return getMediaData (Media, MD_HEADER_L, p_data); }
	int getHeaderMiddle (std::string &p_data) { return getMediaData (Media, MD_HEADER_M, p_data); }
	int getHeaderRight  (std::string &p_data) { return getMediaData (Media, MD_HEADER_R, p_data); }
	int getReport       (std::string &p_data) { return getMediaData (Media, MD_REPORT, p_data); }
	int getRegname      (std::string &p_data) { return getMediaData (Media, MD_REGNAME, p_data); }

	int setCoverText    (std::string p_data) { return setMediaData (Media, MD_COVER_TEXT, p_data); }
	int setCoverTitle   (std::string p_data) { return setMediaData (Media, MD_COVER_TITLE, p_data); }
	int setFooterLeft   (std::string p_data) { return setMediaData (Media, MD_FOOTER_L, p_data); }
	int setFooterMiddle (std::string p_data) { return setMediaData (Media, MD_FOOTER_M, p_data); }
	int setFooterRight  (std::string p_data) { return setMediaData (Media, MD_FOOTER_R, p_data); }
	int setHeaderLeft   (std::string p_data) { return setMediaData (Media, MD_HEADER_L, p_data); }
	int setHeaderMiddle (std::string p_data) { return setMediaData (Media, MD_HEADER_M, p_data); }
	int setHeaderRight  (std::string p_data) { return setMediaData (Media, MD_HEADER_R, p_data); }
	int setReport       (std::string p_data) { return setMediaData (Media, MD_REPORT, p_data); }


protected:
	void addMedia (unsigned filetype, const char *regname, const char *desc, const char *extension, const char *report);
};

#endif // __MEDIA_H
