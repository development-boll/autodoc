/*********************************************
 *                                           *
 * autodoc command                           *
 *                                           *
 * This is the core functionality of autodoc *
 *                                           *
 * This code runs on linux/macos and windows *
 *                                           *
 * adapted from autodocLX which was adapted  *
 * from autodoc classic                      *
 *                                           *
 *                                           *
 * (c) BOLL Engineering AG (www.boll.ch)     *
 * 			2001 - 2022                      *
 *     all rights reserved                   *
 *                                           *
 * 20220726 tb fix error in xml-reader       *
 * 20220903 tb many, many fixes              *                      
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


// AAARGHHH! 
// dont include winsock2 in header, when included
// before tcl.cpp the interpreter will go corrupt 
// and run crazy (by callin random functions not 
// even linked to: here pdf->AddPage())
// 
// only on win/mingw but tested with different releases

#if defined(win)
#include "winsock2.h"
#else
#include "netdb.h"
#endif

/*
	Due to similar problems with the crosscompiler
	we do not include "std" namespace as full anymore.
	There is a clash of definitions for "byte" in
	the standard and the network includes.
*/


// data object holding data buffer and read/write functions
//
//
#include <unistd.h>
#include <cerrno>

#include "autodoc.h"

#include "data.h"
#include "ctype.h"
#include "string.h"
//#include "malloc.h"
#include "stdlib.h"

#if defined(win)
#define SLASH '\\'
#else
#define SLASH '/'
#endif

#if defined(win)
#define USER_ENV	"APPDATA"
#define USER_DATA 	"\\autodoc\\autodoc.cfg"
#elif defined(__APPLE__)			
#define USER_ENV	"HOME"
#define USER_DATA 	"/Library/Application Support/autodoc/autodoc.cfg"
#endif

// from static to class
CData *theDoc;

int fexists (const char *path) {

	struct stat sstat;

	if (stat(path, &sstat) == 0) return 1;
	return 0;
}

CData::CData(Tcl_Interp *pip, PDFgen *pdfgen)
{
	// license info exported to PDF and HTML
	document_creator = (char *)VERSION;

	// exported to TCL
	Version = (char *)VERSION;

	// search adlib. For the moment we use ../adlib
	char *pce = getenv ("AUTODOC");

	if (pce) {
		ad_lib = pce;
		if (!fexists (pce)) {
			std::cerr << "autodoc: configuration mismatch, value of $AUTODOC="
				<< pce << " does not exist." << std::endl;
			exit(EXIT_CONFIG);
		}
	}
	else {
		pce = (char *)"adlib";
		if (fexists (pce)) ad_lib=pce;
#if defined(win)
		pce = (char*)"\\usr\\local\\adlib";
#else
		pce = (char*)"/usr/local/adlib";
#endif
		if (fexists (pce)) ad_lib=pce;

#if defined(win)
		pce = (char *)"\\usr\\local\\autodoc\\adlib";
#else
		pce = (char*)"/usr/local/adlib";
#endif
		if (fexists (pce)) ad_lib=pce;

#if defined(win)
		pce = (char *)"\\usr\\local\\autodoc\\adlib";
#else
		pce = (char *)"/usr/local/autodoc/adlib";
#endif
		if (fexists (pce)) ad_lib=pce;

#if defined(win)
		pce = (char *)"\\usr\\lib\\adlib";
#else
		pce = (char *)"/usr/lib/adlib";
#endif
		if (fexists (pce)) ad_lib=pce;

#if defined(win)
		pce = (char *)"..\\adlib";
#else
		pce = (char *)"../adlib";
#endif
		if (fexists (pce)) ad_lib=pce;
	}
	if (ad_lib == "") {
		std::cerr << std::endl << "Error: cannot find adlib. Please check your installation." << std::endl << "Use: # export AUTODOC=/path/to/adlib" << std::endl << std::endl;
		exit (EXIT_NO_ADLIB);
	}

	interp = pip;
	// we always need the PDF generator, even if we create text output.
	pdf = pdfgen;

	memset (&first, 0, sizeof(struct block));
    arena = &first;
	freeblocks = NULL;

	root = NULL;
	tmpl = NULL;

	theDoc = this;  // still needed by tcl.cpp

	dfs = new CDataFrames;	// create p-code container

	// try to locate autodoc.cfg

	std::string config;
	char *pc;

#if defined (win) || defined (__APPLE__)
	pc = getenv (USER_ENV);
	if (pc) {
		config = std::string(pc);
		config += USER_DATA; 
	}
	cdeb << "config located at: " << config << std::endl;
	int file_found =  (access( config.c_str(), 0 ) == 0);
	if (file_found) ReadXMLTemplate ((char *)config.c_str());
	else {
		cdeb << config << " not found, reverting to adlib" << std::endl;
		ReadXMLTemplate (libpath ("autodoc.cfg"));
	}
#else
	// linux and other platforms use config from adlib
	//
	// initialize data from config files
	// (mis-)use template buffer, not otherwise used by autodoc, to store config values

	ReadXMLTemplate (libpath ("autodoc.cfg"));
#endif

	xt_node *pn, *pn_conf;

	pn = xml_locate (tmpl, 1, "autodoc");
	if (pn)  pn = xml_locate (pn, 1, "config");

	if (pn == NULL) {
		std::cerr << "autodoc: invalid format of autodoc.cfg, abort" << std::endl;
		exit (EXIT_CONFIG);
	}
	pn_conf = pn;
	int i;


	// check all
	for (i=0; i < pn_conf->size; i++) {

      	// individual field
      	pn = pn_conf->p[i];

		cdeb << "Scanning config: Node=" << pn->name << std::endl;

		if (pn->name == std::string("header") || pn->name == std::string("footer")) {

			int ftype = FT_NONE;
			if (pn->auxdata && pn->auxdata == std::string("type=\"wsm\"")) ftype = FT_WSM;
			if (pn->auxdata && pn->auxdata == std::string("type=\"sonic\"")) ftype = FT_SONIC;
			if (pn->auxdata && pn->auxdata == std::string("type=\"fortinet\"")) ftype = FT_FORTINET;
			if (pn->auxdata && pn->auxdata == std::string("type=\"pan\"")) ftype = FT_PAN;

			//cdeb << "header config typ=" << ftype << " auxdata=" << (char *)(pn->auxdata?pn->auxdata:"NULL") << " SIZE=" << pn->size << std::endl;

			xt_node *pnx;
			int ix;

			for (ix=0; ix < pn->size; ix++) {
				pnx = pn->p[ix];
				//cdeb << "pn->name=" << pn->name << ", pnx->name=" << pnx->name << std::endl;

				if (pnx->value && pn->name == std::string("header") && pnx->name == std::string("left")) media.setMediaData (ftype, MD_HEADER_L, pnx->value);
				if (pnx->value && pn->name == std::string("footer") && pnx->name == std::string("left")) media.setMediaData (ftype, MD_FOOTER_L, pnx->value);
				if (pnx->value && pn->name == std::string("header") && pnx->name == std::string("middle")) media.setMediaData (ftype, MD_HEADER_M, pnx->value);
				if (pnx->value && pn->name == std::string("footer") && pnx->name == std::string("middle")) media.setMediaData (ftype, MD_FOOTER_M, pnx->value);
				if (pnx->value && pn->name == std::string("header") && pnx->name == std::string("right")) media.setMediaData (ftype, MD_HEADER_R, pnx->value);
				if (pnx->value && pn->name == std::string("footer") && pnx->name == std::string("right")) media.setMediaData (ftype, MD_FOOTER_R, pnx->value);
			}
		}
		if (pn->name == std::string("covertext") || pn->name == std::string("covertitle")) {

			int ftype = FT_NONE;
			if (pn->auxdata && pn->auxdata == std::string("type=\"wsm\"")) ftype = FT_WSM;
			if (pn->auxdata && pn->auxdata == std::string("type=\"sonic\"")) ftype = FT_SONIC;
			if (pn->auxdata && pn->auxdata == std::string("type=\"fortinet\"")) ftype = FT_FORTINET;
			if (pn->auxdata && pn->auxdata == std::string("type=\"pan\"")) ftype = FT_PAN;

			if (pn->value && pn->name == std::string("covertext")) media.setMediaData (ftype, MD_COVER_TEXT, pn->value);
			if (pn->value && pn->name == std::string("covertitle")) media.setMediaData (ftype, MD_COVER_TITLE, pn->value);
		}

	}
	Tcl_SetVar (interp, "document_creator", document_creator.c_str(), TCL_GLOBAL_ONLY);
}

CData::~CData(void)
{
}


std::string CData::libpath (std::string stem) {

	std::string s;

	s = ad_lib;
#if defined(win)
	s += "\\";
#else
	s += "/";
#endif
	s += stem;

	return s;
}

std::string CData::picpath (const char *stem) {

	std::string s;
	s = ad_lib;
#if defined(win)
	s += "\\pics\\";
#else
	s += "/pics/";
#endif
	s += stem;

	// change .bmp to .png if needed
	// to be compatible with windows version
	size_t i;
	i = s.rfind (".bmp");
	if (i != std::string::npos) s.replace (i, 4, ".png");

	return s;
}

// gencode is called by tcl to generate dataframes
// autodocLX will generate PDF or HTML code later by re-reading all this frames

void CData::gencode (short opcode, short parameter, long page, ADRECT rect, char *data, size_t size) {

	if (data == NULL) {
		//cdeb << "data is NULL" << std::endl;
	}

	// we need to select the font to get a correct geometrical calculation
        switch (opcode) {
            case DFOP_FONT:
			Fonts *f;
			f = (Fonts *)data;
			//cdeb << "Font Selection: " << f->name << ", Size=" << f->height << std::endl;
			if (f->weight) pdf->SetFont (f->name, "B", f->height);
			else           pdf->SetFont (f->name, "", f->height);
			break;
	    case DFOP_WRITE:
	    case DFOP_WRITELN:
			// parameter: 0=data (what we want), 1=TOC, 2=cover
			size++; 	// copy '\0' as well
		break;
	    case DFOP_TEXT:
	    case DFOP_TEXTRIGHT:
			// this is raw text, we need the help of the driver
			// will be done later
			break;
	    case DFOP_CBITMAP:
			// not handled
			break;
	    }

	    // if no container, simply ignore the request,
	    // (relict from Viewer: we are just paginating...)

	    if (dfs) {
			dfs->add (opcode, parameter, page, rect, data, size);
	    }
}

void CData::SetOpt(char *option, char *value) {

	Tcl_SetVar2 (interp, "props", option, value, TCL_GLOBAL_ONLY);
}


void CData::dump (int lev, void *vn) {
	static int x;

	int y;
	static char buf[255];

	if (lev == 0) x = 0;

	xt_node *pn = (xt_node *)vn;

	if (pn == NULL) return;  // H�?

	if (pn->auxdata && *pn->auxdata) {
			//snprintf (buf, sizeof(buf), "%06d: %*s %3d [%04d]   %s {%-.20s}: %-30.30s",
						snprintf (buf, sizeof(buf), "%06d: %*s %3d [%04d]   %s {%s}: %-30.30s",

					x++, 6*lev, ">", lev, pn->size, pn->name, pn->auxdata, pn->value?pn->value:"*");
	}
	else {
			snprintf (buf, sizeof(buf), "%06d: %*s %3d [%04d]   %s: %-50.50s",
					x++, 6*lev, ">", lev, pn->size, pn->name, pn->value?pn->value:"*");
	}
	fprintf (stderr, "%s\n", buf);

	lev++;
	//if (lev > 5) return;
	for (y=0; y < pn->size; y++) {
			dump (lev, pn->p[y]);
	}
}


char *CData::xml_list (xt_node *pn, int &pos, int argc, char *argv[]) {
	xt_node *pn2 = NULL;

	if (pn == NULL) return NULL;

	while (pn->size > pos) {

		// constraints
		if ( argc > 0) {
			if ((pn2=xml_locate (pn->p[pos], argc, argv)) == NULL) {

				// skip this entry, constraint failed
				pos++;
				continue;
			}
		}
		if (pn2 != NULL) return pn2->value;
		else             return pn->p[pos]->name;
	}
	return NULL;
}

// list function with sublocate instead of constraint

char *CData::xml_list3 (xt_node *pn, int &pos, int argc, char *argv[]) {

	//if (pn == NULL) return NULL;

	if (argc > 0) {
		pn = xml_locate (pn, argc, argv);
	}
	if (pn == NULL) return NULL;

	if ((pos >= 0) && (pn->size > pos)) return pn->p[pos]->name;

	return NULL;
}

// list VALUES maybe from one name, we do return the xnode and not the value
// because the value could be NULL

xt_node *CData::xml_list4 (xt_node *pn, int &pos, int argc, char *argv[]) {

	if (argc > 1) {
		pn = xml_locate (pn, argc-1, argv);
	}
	if (pn == NULL) return NULL;

	while (pn->size > pos) {

		// constraints
		if ( argc > 0) {
			if (stricmp (pn->p[pos]->name, argv[argc-1])) { // name does not match

				// skip this entry, constraint failed
				pos++;
				continue;
			}
		}
		return pn->p[pos];
	}
	return NULL;
}

int CData::xml_getitem (xt_node *pn, int &rec, char **name, char **value) {

        if (pn == NULL) return 1;

        if (rec >= pn->size) return 100; // end of list

        *name = pn->p[rec]->name;
        *value = pn->p[rec]->value;
        rec++;

        return 0;
}

char *CData::xml_name (xt_node *pn, int argc, char *argv[]) {

        if (argc > 0) {
                pn = xml_locate (pn, argc, argv);
        }
        if (pn == NULL) return NULL;

        return pn->name;
}

char *CData::xml_value (xt_node *pn, int argc, char *argv[]) {

        if (argc > 0) {
                pn = xml_locate (pn, argc, argv);
        }
        if (pn == NULL) return NULL;

        return pn->value;
}


char *CData::xml_enum (xt_node *pn, int &pos, int argc, char *argv[]) {

	if (pn == NULL) return NULL;

	while (pn->size > pos) {

		// constraints
		if ( argc > 0) {
			if (xml_locate (pn->p[pos], argc, argv) == NULL) {

				// skip this entry, constraint failed
				pos++;
				continue;
			}
		}
		return pn->p[pos]->name;
	}
	return NULL;
}


// add a new node.
// Warning if pn==NULL the whole tree is overwritten
//
xt_node *CData::xml_add (xt_node *pn, char *pcname, char *pcvalue) {

	xt_node *pn2;

	if (pn == NULL) pn = root; // back to root ;-)

	pn2 = (xt_node *)allocate (sizeof(xt_node));
	memset (pn2, 0, sizeof(xt_node));
    	if (pn == NULL) root = pn2;  // first element in list
    	else xml_concat (pn, pn2);

	pn2->name  = cpstring (pcname);
	if (pcvalue) pn2->value = cpstring (pcvalue);

	return pn2;
}

xt_node *CData::xml_copy (xt_node *src, xt_node *dst) {

	xt_node *pn;
	int i;

	if (src == NULL) return NULL;

	// copy one node recursively
	// me:
	pn = xml_add (dst, src->name, src->value);

	for (i=0; i < src->size; i++) {

		xml_copy (src->p[i], pn);
	}
	return pn;
}

xt_node *CData::xml_locate (xt_node *pn, int argc, ...) {

	va_list ap;
	char *argv[512];
	int i;

	if (argc > 512) {
		fprintf (stderr, "Arglist too long %d\n", argc);
		return NULL;
	}

	va_start (ap, argc);
	for (i=0; i < argc; i++) {
		argv[i] = va_arg(ap, char *);
	}
	va_end (ap);

	return xml_locate (pn, 0, argc, argv);
}

xt_node *CData::xml_locate (int argc, char *argv[]) {


	xt_node *__pn;
	/*return*/ __pn= xml_locate (root, argc, argv);
	//dump_trb(0, root);
	return __pn;
}

xt_node *CData::xml_locate (xt_node *pn, int argc, char *argv[]) {

	//if (pn == NULL) return NULL;
	if (argc == 0)  return pn;

	return xml_locate (pn, 0, argc, argv);
}


xt_node *CData::xml_locate (xt_node *pn, int lev, int argc, char *argv[]) {
	int x,y, len;
	char *pcname, *pcvalue;
	xt_node *pn2;

	// Strange effects? Here we changed the default behaviour for locate() when
	//					the starting node is NULL. Until now NULL was returned,
	//					now we use root as starting point. This means that
	//					locate(NULL, ...) will do an absolute position!!

	/**if (pn == NULL) return NULL;**/

	if (pn == NULL) pn = root;
	if (pn == NULL) return NULL;   /* Oops, tree completly empty */

	// Problem seen in autodocLX, if argc == 0 we crash here.
	//		- what sense should this make?
	//		- why did we autodocV9 not crash
	//		- we see such calls in sonic report
	//	lets return here.
	if (argc <= 0) return pn;

	// ordinal link: #14 -> entry 14

	if (argv[lev][0] == '#') {

			sscanf (argv[lev], "#%d", &x);
			if (x >= 0 && x < pn->size) pn = pn->p[x];
			else pn = NULL;

			if (lev < argc-1) return xml_locate (pn, lev+1, argc, argv);
			else              return pn;
	}

	// pattern link: search 'pattern'

	// check for value arg: name=value

	pcname = argv[lev];

	pcvalue = strchr (argv[lev], (int)'=');
	if (pcvalue != NULL) len = (int)(pcvalue - pcname);
	else len = (int)strlen(pcname);

	// search in the whole list

	for (x=0, y=pn->size; x < y; x++) {

		// fix #001: match real item, not item starting in same name
		// fix #002: allow "=std::string" or "=" as wildcard for name
		if ((len == 0) || (((int)strlen(pn->p[x]->name) == len) && !strnicmp (pn->p[x]->name, pcname, len))) {

			// candidate: a) tag matches, check value
			//            b) subtree match?

			// fix #002: dont crash if node has no value
			if ((pcvalue != NULL) && (strlen(pcvalue) > 1) &&
						((pn->p[x]->value == NULL) || stricmp (pn->p[x]->value, pcvalue+1))
				) continue;

			// fix #003: allow empty argument {} only if node value is NULL
			// i.e. {} matches only NULL while {=} matches everything
			if ((pcvalue == NULL) && (len <= 0) && (pn->p[x]->value != NULL)) continue;


			// this node is OK, check subtree

			if (lev < argc-1) pn2 = xml_locate (pn->p[x], lev+1, argc, argv);
			else return pn->p[x];

			// thats the trick: if subtree fails, check another node

			if (pn2 == NULL) continue;
			else return pn2;
		}
	}
	return NULL;
}

xt_node *CData::xml_create (int argc, char *argv[]) {

	return xml_create (root, argc, argv);
}

xt_node *CData::xml_create (xt_node *pn, int argc, char *argv[]) {

	if (pn == NULL) return NULL;
	if (argc == 0)  return pn;

	//return
	xt_node *__pn;
		__pn=xml_create (pn, 0, argc, argv);
	//dump_trb(0, root);
	return __pn;
}

// return pointer to subtree like xm_locate() but create every node needed
// if it does not exist.
// !! ordinal links (#nn) need to exist however or the locator will break!
//
// st_node pn:  start here
// int lev:     current element to process (function works recursive)
// int argc:    total number of nodes to process
// char argv:   node list to traverse/create
//
// RETURN: subtree pointer if possible or NULL otherwise
//
xt_node *CData::xml_create (xt_node *pn, int lev, int argc, char *argv[]) {
	int x,y, len;
	char *pcname, *pcvalue;
	xt_node *pn2;

	if (pn == NULL) return NULL;

	// ordinal link: #14 -> entry 14
	// locate only!

	if (argv[lev][0] == '#') {

			sscanf (argv[lev], "#%d", &x);
			if (x >= 0 && x < pn->size) pn = pn->p[x];
			else pn = NULL;
			if (lev < argc-1) return xml_create (pn, lev+1, argc, argv);
			else              return pn;
	}

	// pattern link: search 'pattern'

	// check for value arg: name=value

	pcname = argv[lev];

	pcvalue = strchr (argv[lev], (int)'=');
	if (pcvalue != NULL) len = (int)(pcvalue - pcname);
	else len = (int)strlen(pcname);  // all is name

	// search in the whole list

	for (x=0, y=pn->size; x < y; x++) {

		// fix #001: match real item, not item starting in same name
		if (((int)strlen(pn->p[x]->name) == len) && !strnicmp (pn->p[x]->name, pcname, len)) {

			// candidate: a) tag matches, check value
			//            b) subtree match?

			// fix #002: dont crash if node has no value
			if ((pcvalue != NULL) &&
						((pn->p[x]->value == NULL) || stricmp (pn->p[x]->value, pcvalue+1))
				) continue;

			// fix #003: allow empty argument {} only if node value is NULL
			// i.e. {} matches only NULL while {=} matches everything
			if ((pcvalue == NULL) && (len <= 0) && (pn->p[x]->value != NULL)) continue;


			// this node is OK, check subtree
			if (lev < argc-1) pn2 = xml_create (pn->p[x], lev+1, argc, argv);
			else return pn->p[x];

			// thats the trick: if subtree fails, check another node

			if (pn2 == NULL) continue;
			else return pn2;
		}
	}
	// node could not be located, create it!
	// we have no value here! value must be set by xml_add() or xml_setval()

	if (pcvalue) *pcvalue++ = '\0';  // sorry we write to arglist here

	pn2 = xml_add (pn, pcname, pcvalue);
	if (lev < argc-1) pn2 = xml_create (pn2, lev+1, argc, argv);

	return pn2;
}

char *CData::xml_setval (xt_node *pn, int argc, char *argv[]) {

	if (argc > 1) {
		pn = xml_locate (pn, argc-1, argv);
	}
	if (pn == NULL) return NULL;

	int value_len = (int)(strlen (argv[argc-1]) + 1);

	pn->value = (char *)allocate (value_len);
    	memcpy (pn->value, argv[argc-1], value_len);

	return pn->value;
}

void CData::xml_concat (xt_node *parent, xt_node *child) {

	xt_node **pp;
	size_t alloc;


	if (parent == NULL) return;
	if (child  == NULL) return;

	/* add pointer to pointer list in parent */

	/* make room for new pointe if not present $
	*/
	if (parent->alloc <= parent->size) {

		/* need to reallocate space (we do not care about wasted original) */

		alloc = parent->alloc;
		parent->alloc += XT_PREALLOC;

		pp = parent->p;   /* old block, wasted */

		parent->p = (xt_node **)allocate (parent->alloc * sizeof (xt_node*));

		if (parent->p  == NULL) {
				/* do something... */
			return ;
		}
		if (alloc > 0) {
				memcpy (parent->p, pp, alloc * sizeof(xt_node *));
		}

	}
	/* now add the child! */

	parent->p[parent->size++] = child;
}



// add one node to the TRB while reading an XML file
//
void CData::xml_add_node (std::iostream &fpi, xt_node *parent, char *node_name, char *aux, int sm) {
	char ch;
	xt_node *pn;
	int single_marker;
	char value[VALUE_SIZE];
	int value_len = 0;
	int string_marker = 0; // std::strings in auxdata
	char mark_char;

	// auxilary data in tag name <tag aux=auxval>
	char auxdata[1024];
	int aux_len = 0;

	nodes++;

	pn = (xt_node *)allocate (sizeof(xt_node));
	memset (pn, 0, sizeof(xt_node));
        if (parent == NULL) root = pn;
        else xml_concat (parent, pn);

        pn->name = cpstring (node_name);
	if (aux && *aux) {
		pn->auxdata = cpstring (aux);
	}
	else pn->auxdata = NULL;
        pn->value = NULL;
        name_len = 0;


	if (sm) return; /* no data, no end-tag */

	state = pre_data;

	while (fpi.get (ch)) {

		if (ch == (int)'\n') line++;

		switch (state) {

		case comment:
			if (ch == '?') {
				state = close_comment;
				continue;
			}
		/* fall down */
		case close_comment:
			if (ch == '>') {
				state = pre_data;
				continue;
			}
			break;
		case pre_tag:
			if (ch == '?') {
				state = comment;
				continue;
			}
			if (ch == '!') {
				state = comment;
				continue;
			}
			if (ch == '/') {
				state = end_tag;
				name_len = 0;
				continue;
			}
			state = tag;
			name_len = 0;
			single_marker = 0;
			
		/* fall down */
		case tag:

			if (isspace (ch)) {
				
				state = tag_aux;
				string_marker = 0; // should already be this way
				continue; /* ignore white space in tags */
			}

			if (isupper (ch)) ch = tolower(ch); /* convert everything to small caps */

			if (ch == '>') {
				name[name_len] = '\0';
				xml_add_node (fpi, pn, name, NULL, single_marker);
				state = pre_data;
			}
			else if (ch == '/') {
				single_marker = 1;
			}
			else {
				name[name_len++] = (char)ch;
			}
			break;
	
		case tag_aux:   // auxiliary info behind tag

			// ignore everything until end of tag

			if ((string_marker == 1) &&  (ch == mark_char)) {
				string_marker = 0;
				//continue;				// bypass if you would like to keep the markers in the aux_data
				// YES we need themn or tcl: "".curser attr" will not work
			}
			else if ((string_marker == 0) && (ch == '"' || ch == '\'')) {
				string_marker = 1;
				mark_char = ch;
				//continue;				// bypass if you would like to keep the markers in the aux_data
			}

			if (!string_marker && (ch == '>')) {
				name[name_len] = '\0';
				auxdata[aux_len] = '\0';
				xml_add_node (fpi, pn, name, auxdata, single_marker);
				state = pre_data;
				aux_len = 0;		// BUG: 160404
			}
			else if (!string_marker && (ch == '/')) {
				single_marker = 1;
			}
			else {
							
				if (aux_len >= 1024) std::cerr << "auxdata overflow!" << std::endl;
				else auxdata[aux_len++] = (char)ch;
			}						
			break;

		case pre_data:
			if (isspace (ch)) continue;
			else state=data;
		/* fall down */
		case data:
			if (ch == '<') {
				state = pre_tag;
			}
			else {
				value[value_len++] = (char)ch;
				if (value_len >= VALUE_SIZE) {
					fprintf (stderr, "ERROR 1002 - OUT OF MEMORY");
					exit (EXIT_MEMORY);
				}
			}
			break;
		case end_tag:
			if (isspace (ch)) continue; /* ignore white space in tags */
			if (isupper (ch)) ch = tolower(ch); /* convert everything to small caps */

			if (ch == '>') {
				name[name_len] = '\0';
				if (stricmp (pn->name, name)) {

					fprintf (stderr, "SYNTAX ERROR (%s != %s) IN XML FILE ON LINE %d\n", pn->name, name, line);
					return;
				}
				if (value_len > 0) {
					value[value_len++] = '\0';
					pn->value = (char *)allocate (value_len);
#if 0  // ? for conversion we might better keep it raw
					// do html special char treating
					int zz, xx;
					for (zz=0, xx=0; zz < value_len; zz++) {
						if (value[zz] == '&') {  // some html special chars
							if (!strncmp (value+zz+1, "amp;", 4))		{ pn->value[xx++] = '&'; zz += 4; }
							else if (!strncmp (value+zz+1, "lt;", 3))	{ pn->value[xx++] = '<'; zz += 3; }
							else if (!strncmp (value+zz+1, "gt;", 3))	{ pn->value[xx++] = '>'; zz += 3; }
							else if (!strncmp (value+zz+1, "quot;", 5)) { pn->value[xx++] = '"'; zz += 5; }
							else if (!strncmp (value+zz+1, "auml;", 5)) { pn->value[xx++] = '�'; zz += 5; }
							else if (!strncmp (value+zz+1, "uuml;", 5)) { pn->value[xx++] = 'u'; zz += 5; }
							else if (!strncmp (value+zz+1, "ouml;", 5)) { pn->value[xx++] = '�'; zz += 5; }
							else pn->value[xx++] = '&';
						}
						else {
							pn->value[xx++] = value[zz];
						}
					}
#else
					//pn->value[xx] = '\0';   #080613: = already copied in above loop. Blow here behind buffer
					memcpy (pn->value, value, value_len);
#endif
				}
				else pn->value = NULL;

				return;  /* end recursion */
			}
			else {
					name[name_len++] = (char)ch;
			}
			break;
		}
	}
	if (parent == NULL) {
		/* root-value (if any) */
		if (value_len > 0) {
			value[value_len++] = '\0';
			pn->value = (char *)allocate (value_len);
			memcpy (pn->value, value, value_len);
		}
		else pn->value = NULL;
	}
}

// generic File Reader Function
int CData::ReadFile (int type, std::string fname) {

	std::fstream ifile;
	int ret;

	ifile.open (fname.c_str(), std::ifstream::in);
	if (ifile.fail()) {
		std::cerr << "Cannot open file " << fname << std::endl;
		exit (EXIT_FILE);
		//return -1;
	}
	ret = ReadStream (type, ifile);
	return ret;
}

int CData::ReadStream (int type, std::iostream &is) {

    switch (type) {

    case FT_WSM: // WatchGuard
        if (!ReadXMLStream (is)) exit(EXIT_NOT_WG);
        break;
    case FT_FORTINET:
        if (!ReadFGConfigStream (is)) exit(EXIT_NOT_FORTI);
        break;
    case FT_SONIC:
        if (!ReadSonicConfigStream (is)) exit(EXIT_NOT_SONIC);
        break;
    case FT_PAN:
        if (!ReadXMLStream (is)) exit(EXIT_NOT_PAN);
        break;
    default:
        std::cout << "autodoc: unknown file type" << std::endl;
        exit (EXIT_FILETYPE);
    }

	return 0;
}


// Xml Reader Function. Quite generic should work with any XML File
// This routine is complete inline and does not require any external
// XML Parser.
// We generate somtething like a 'mini-DOM' to keep all data
//
// Parameters:
//             File name with XML coding
//
int CData::ReadXMLFile (std::string PathName) {

	std::fstream ifile;
	int ret;

	ifile.open (PathName.c_str(), std::ifstream::in);
	if (ifile.fail()) {
		std::cerr << "Cannot open file " << PathName << " (" << strerror(errno) << ")" << std::endl;
		exit (EXIT_FILE);
		//return -1;
	}
	ret = ReadXMLStream (ifile);
	ifile.close ();
	return ret;
}

int CData::ReadXMLStream (std::iostream &fs) {

	nodes = 0;

	cdeb  << "XML stream reader" << std::endl;

	/* free memory */
	if (root != NULL) deallocate ();
	root = NULL;
	line = 1;

	/* start tree */
	xml_add_node (fs, root, (char *)"root", NULL, 0);

	cdeb << "XML file " << " processed, " << nodes << " nodes created.\n";

	return TRUE;
}

// Xml Reader Function. Quite generic should work with any XML File
// This routine is complete inline and does not require any external
// XML Parser.
// We generate somtething like a 'mini-DOM' to keep all data
//
// Parameters:
//             File name with XML coding
//
int CData::ReadXMLTemplate (std::string PathName) {

	nodes = 0;

	std::fstream ifile;

	ifile.open (PathName.c_str(), std::ifstream::in);
	if (ifile.fail()) {
		std::cerr << "Cannot open file " << PathName << std::endl;
		return -1;
	}

	//
	tmpl = NULL;
	line = 1;

	/* start tree */
	xml_add_node (ifile, tmpl, (char *)"templates", NULL, 0);

	// bad hack
	tmpl = root;
	root = NULL;

	//fprintf (stderr, "XML template file %s processed, %d nodes created.\n", PathName.c_str(), nodes);
	cdeb << "XML template file " << PathName << " processed, " << nodes << " nodes created.\n";
	return TRUE;
}

void CData::xml_export_node (FILE *fpo, xt_node *pn, int level) {
	int z;
	int collapse = 1;  // back in neptune

	nodes++;

	// check for collapse
	if (collapse && (pn->size == 0) && (pn->value == NULL)) {
		for (z=0; z < level; z++) fprintf (fpo, " ");
		fprintf (fpo, "<%s />", pn->name);
		return;
	}

	for (z=0; z < level; z++) fprintf (fpo, " ");
	fprintf (fpo, "<%s>", pn->name);
	if (pn->value) fprintf (fpo, "%s", pn->value);		// was fp, bug? 10/17

	// descend list
	int x;
	for (x=0; x < pn->size; x++) {

		fprintf (fpo, "\n");
		xml_export_node (fpo, pn->p[x], level+1);
	}

	if (pn->size > 0) {
		fprintf (fpo, "\n");
		for (z=0; z < level; z++) fprintf (fpo, " ");
	}
	fprintf (fpo, "</%s>", pn->name);

	return;
}


int CData::WriteXMLFile (std::string PathName) {

	FILE *fp;
	nodes = 0;

	if ((fp = fopen (PathName.c_str(), "wt")) == NULL) {
		fprintf(stderr,"Cannot create file %s",PathName.c_str());
		return FALSE;
	}

	if (root == NULL) return FALSE;

	// prologue for fireware, should of course be read from
	// file and not be fixed. Wgcc takes this from template!
	fprintf (fp, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");

	// only one root node allowed in XML
	// keep "root" if there is more than one child

	if (root->size == 1) xml_export_node (fp, root->p[0], 0);
	else				 xml_export_node (fp, root, 0);

	fprintf (fp, "\n<!--DOCTYPE rs-profile SYSTEM \"profile.dtd\"-->\n\n");

	fclose (fp);
	fp = NULL;

	fprintf (stderr, "XML file exported, %d nodes written.\n", nodes);

	return TRUE;
}

// FORTINET SECTION -------------------------------------------------------------


// FortiOS 3.00
//
// Starting with V7, FortiOS 3.0 Properties are stored in the (former) XML Memory Tree (DOM).
// Even if the input is not in XML format, output reading must be done with xml_XXX functions,
// this functions provide a better interface to the TCL code as the old getprop()/enumprop()
// functions based on the WFS/Xcode Property Strings. The following positive changes will occur:
//
// - multiple records with same name are now possible (use relative pathes to resolve)
// - records with dots in the name are easily processed now
// - the reading order of properties is retained (important for firewall policy rules)
// - no sorting of property names takes place
//
// Mapping (Example):
//
// DOM-Object:    /---------\
//				  | name    |
//                | value   |
//                |---------|
//                | child-> |
//				  | child-> |
//                | ...     |
//
// config antivirus service http
//		set port 70
//		set port 80
// end
//
// /--------\   /-----------\  /---------\   /------\    /------\
// | config |   | antivirus |  | service |   | http |    | port |
// |--------|   |-----------|  |---------|   |------|    | 70   |
// | ---------->|------------->|------------>|---------->\------/
// \--------/   \-----------/  \---------/   |---------->/------\
//                                           \------/    | port |
//                                                       | 80   |
//                                                       \------/
//
// as opposed to: config.antivirus.service.http.port=80
//
// FortiOS 3.0 SYNTAX arg0 = [config|edit|set|next|end]
//
// config key1 key2 ..      => xml_create (root, key1, key2...)
//		config key3	..		=> xml_create (current, key3)
//			edit key4		=> xml_create (current, key4)
//				set n v		=> xml_add (current, n, v)
//			next/edit/end	=> end recursion
// ...
//		end					=> current = root (end recursion)
// end
//
int CData::ReadFGConfigFile (std::string pathName) {
    std::fstream ifile;
	int ret;

    ifile.open (pathName.c_str(), std::ifstream::in);
    if (ifile.fail()) {
        std::cerr << "Cannot open file " << pathName << std::endl;
        return -1;
    }
    ret = ReadFGConfigStream (ifile);
	ifile.close ();

	return ret;
}

int CData::ReadFGConfigStream (std::iostream &is) {

	char buff[MAX_LINE];
	int Policy = 0;    // global policy counter
	int StaticRoutes = 0;
	//int COUNTER = 0;
	xt_node *pn;


	/* prepare TRB: free memory */
	if (root != NULL) deallocate ();
	root = NULL;
	line = 1;

	// add 'root' node
	pn = xml_add (root, (char *)"root", (char *)"added by readFGConfigFile()");

	// add rest of file

	while (!is.eof()) trb_add_line (is, pn);

	return 1;
}


// return codes/token
// be shure that RTC_END end's last open config

#define RTC_NONE		0x00
#define	RTC_NEXT		0x01
#define RTC_EDIT		0x02
#define	RTC_END			0x03

// read a line from input preserving escaped end of line's (eol in "")
//
// reason:   set message "line1
//			 line2
//			 line3
//			 "
//
char *zgets (char *buf, size_t buflen, std::iostream &is) {

	size_t idx;
	char this_char;
	int quote = 0;
	int slash = 0;

	for (idx=0; idx < buflen; ) {

		if ((this_char = is.get ()) == EOF) break;

		// copy char to buffer
		buf[idx++] = (unsigned char)this_char;

		// end of line
		if (!quote && !slash && (this_char == '\n')) break;

		if (!slash && (this_char == '"')) quote = quote ? 0 : 1;

		if (this_char == '\\')  slash = 1;
		else                    slash = 0;
	}
	buf[idx] = '\0';

	if ((idx == 0) && (this_char == EOF)) return NULL;
	return buf;
}

int CData::trb_add_line (std::iostream &is, xt_node *pn) {

	// read from file, fp must point to open file
	if (!is.good()) return RTC_NONE;

	while (zgets(acline,sizeof(acline),is) != NULL) {

		line++;   // line and acline are object members too
		acline[sizeof(acline)-1] = '\0';    // just in case we overwrote this large buffer

		switch (acline[0]) {
        case '#':

			// normally comment but we want to read the initial
			// 2.8: #config-version=FGT500-2.80-FW-build169-040603
            // 3.0: #config-version=FGT500-3.00-FW-build242-060322:opmode=0:vdom=1:user=admin
            if (!strncmp (acline, "#config-version=", 16)) {

				// we could add a node but prefer to use simpler variable.
				// for historical reasons we keep $props(config.version)
               Tcl_SetVar2 (interp, "props", "config.version", acline+16, TCL_GLOBAL_ONLY);

			}
			if (!strncmp (acline, "#conf_file_ver=", 15)) {
				Tcl_SetVar2 (interp, "props", "config.file_ver", acline+15, TCL_GLOBAL_ONLY);
			}
			continue;

		case '\n': // empty line
		case '\r':
			continue;
        }

        char *pc, *pc1;

        // remove leding white space (if pasted or edited)
		for (pc=acline;
			isspace((*pc&0x7f));
			pc++)
		; // keep clang happy
        if (pc != acline) memmove (acline, pc, strlen(pc)+1);

		// right trim
		for (pc=acline+strlen(acline)-1; (pc > acline) && isspace((*pc&0x7f)); pc--) *pc='\0';

		if (*acline == '\0') continue;      // nothing left over


		// break into individual arguments

		int items = 0;
        int at_end = 0;

		char *argstr[100];		// splitted args for adding to TRB

		for (pc = acline; *pc && items < 100; ) {

			int quote = 0;

			// trimm left
			while (isspace (*pc)) pc++;

			if (!*pc) break; // end reached
			if (*pc == '"' && quote == 1) quote = 0;
			if (*pc == '"' && quote == 0) quote = 1;

			// look for the std::string end
			if (quote) {
				for (pc1=pc+1; *pc1 && *pc1 != '"'; ) pc1++;
			}
			else {
				for (pc1=pc; *pc1 && !isspace(*pc1); ) pc1++;
			}

			// *pc1 == [\0, ' ', '"']
			// trimmming on set values does only work for
			// single arguments like: set monitor "dmz"
			// for multiple agruments we dont trimm
			// like set monitor "dmz" "internal".

			if (*pc1 == '\0') at_end = 1;

			if (items != 2 || stricmp(argstr[0], (char *)"set") || // not 3rd arg of set command
				(*pc1=='"' && pc1[1]=='\0')) {             // only one set argument

				if (*pc == '"') pc++;		// remove '"'
				if (*pc1 == '"') *pc1='\0';   // remove '"'
			}

			// 20060703 tb buffer overflow
			argstr[items] = pc;

			items++;

			// treat all argiments of SET command as single argument
			if (!stricmp(argstr[0], (char *)"set") && items == 3) break;

			// moved HERE
			*pc1 = '\0';

			if (at_end) break;

			pc = ++pc1;
        }

		if (items <= 0) continue;               // no items

        //int i;


		// **** CONFIG -------------------------------------------

		// set locator and go recursive and set back locator

		if (!stricmp (argstr[0], (char *)"config")) {
			//if (items < 2) continue; // bad syntax

			// fortinet tree hacking

			if (pn==root) {

				if ((items >= 2) && !stricmp (argstr[1], (char *)"vdom")) {

					// left out 'config' and 'vdom'...
					// might be 0, so name follows with next edit
					trb_add_line (is, xml_create (pn, items-2, &argstr[2]));
					continue;
				}

				// if not under 'global' put it there
				if ((items >= 2) && stricmp (argstr[1], (char *)"global")) {
					argstr[0] = (char *)"global";
					trb_add_line (is, xml_create (pn, items, argstr));
					continue;
				}
			}

			// initial 'config' node now added globally.
			trb_add_line (is, xml_create (pn, items-1, &argstr[1]));
			continue;
		}

        // **** END -----------------------------------------------

		// end => end recursion
		if (!stricmp (argstr[0], (char *)"end")) {
			return RTC_END;
		}

		// **** EDIT ----------------------------------------------

		// this is similiar to config.

		if (!stricmp (argstr[0], (char *)"edit")) {

			if ((items >=2) && (pn == root)) {

				// looks like a vdom, mark it as so. (not guaranteed)
				char *vdom_arg[1];
				vdom_arg[0] = (char *)"vdom";

				xml_setval (xml_create(pn, 1, &argstr[1]), 1, vdom_arg);
			}

			// if we close with 'end' go back to last config
			//
			// here we use xml_create() too and not xml_add()
			// the reason is that fortinet never uses two of the same
			// pathes but multiple references of such pathes!
			//
			if (trb_add_line (is, xml_create (pn, items-1, &argstr[1])) == RTC_END)
				return RTC_END;
			continue;
		}

		// **** NEXT ----------------------------------------------------

		if (!stricmp (argstr[0], (char *)"next")) {

			return RTC_NEXT;
		}

		// **** SET ------------------------------------------------------

		if (!stricmp (argstr[0], (char *)"set")) {

			if (items == 2) {
				xml_add (pn, argstr[1], NULL);
				continue;
			}
			if (items == 3) {
				xml_add (pn, argstr[1], argstr[2]);
				continue;
			}
        }

		// **** UNSET ----------------------------------------------------

		if (!stricmp (argstr[0], (char *)"unset")) {

			// unset means no value, even no default
			//
			// if we use xml_add (pn, node, NULL)
			// cursor get node -- default
			// would return default. Now it returns ""

			xml_add (pn, argstr[1], (char *)"");
			continue;

        }


	}
	return RTC_NONE;
}

// SONICWALL SECTION ------------------------------------------------------------


// read a line from base64 coded export file
// the file is coded as base64 but with no line breaks and only one final '=' coding.
// line ends are coded as '&', feof is coded as '&&'

char B64codes[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

char *CData::fgetb64s (char *buf, size_t b_size, std::iostream &is) {

	char ac[100];
	char *pc1, *pc2, *pc3, *pc4;
	static unsigned u1 = 0, u2 = 0;
	unsigned u;
	int pos = 0;   // buffer position
	int i;

	// offending bytes?
	if (u1) buf[pos++] = u1; u1 = 0;
	if (u2) buf[pos++] = u2; u2 = 0;

	for (; !is.eof() && b_size > (size_t)pos+3;) {

		// read 4 bytes per char to decode 3 bytes of data

		is.read (ac, 4);
		//i = fread (ac, sizeof(char), 4, fp);
		if ( is.gcount() < 4 ) break;

		// we dont really care about filler-bytes?

		pc1 = strchr (B64codes, ac[0]);
		pc2 = strchr (B64codes, ac[1]);
		pc3 = strchr (B64codes, ac[2]);
		pc4 = strchr (B64codes, ac[3]);

		if ( (pc1 == NULL) || (pc2==NULL) || (pc3==NULL) || (pc4==NULL) ) {
			// syntax error
			break;
		}

		u = (unsigned)(pc1-B64codes) << 2 | (unsigned)(pc2-B64codes) >> 4;
		u &= 0xff;

		u1 = (unsigned)(pc2-B64codes) << 4 | (unsigned)(pc3-B64codes) >> 2;
		u1 &= 0xff;

		u2 = (unsigned)(pc3-B64codes) << 6 | (unsigned)(pc4-B64codes);
		u2 &= 0xff;

		// ignore ampersand its end of line

		if (u == '&') break;
		else 	buf[pos++] = u;

		if (u1 == '&') {
			u1 = 0;
			break;
		} else {
			buf[pos++] = u1;
			u1 = 0;
		}

		if (u2 == '&') {
			u2 = 0;
			break;
		} else {
			buf[pos++] = u2;
			u2 = 0;
		}

	}
	buf[pos] = '\0';

	if (pos == 0) return NULL;
	return buf;
}

int hex2bin (char hexchar) {
	char *hexstr = (char *)"0123456789abcdef";
	char *pc;

	pc = strchr (hexstr, hexchar);
	if (pc == NULL) return 0;

	return ((int)(pc - hexstr));
}

// sonicWALL export file format
int CData::ReadSonicConfigFile (std::string pathName) {
    std::fstream ifile;
    int ret;

    ifile.open (pathName.c_str(), std::ifstream::in);
    if (ifile.fail()) {
        std::cerr << "Cannot open file " << pathName << std::endl;
        return -1;
    }
    ret = ReadSonicConfigStream (ifile);
    ifile.close ();
    return ret;
}

int CData::ReadSonicConfigStream (std::iostream &is) {

	char buff[1024];
	xt_node *pn;


	/* prepare TRB: free memory */
	if (root != NULL) deallocate ();
	root = NULL;
	line = 1;

	// add 'root' node
	pn = xml_add (root, (char *)"root", (char *)"added by readSonicConfigFile()");

	// file is base64 coded but with no line breaks.
	// read one line of code

	char *pc, *pc1;
	char *pa[200];
	int count_ul = 0;
	unsigned x;

	while (fgetb64s(acline,sizeof(acline),is) != NULL) {

		pc = strchr (acline, '=');
		if (pc) *pc++ = 0;

		// decrypt %hex usage
		if (pc) {
			for (pc1=pc; *pc1; pc1++) {
				if (*pc1 == '%') {
					x = hex2bin(pc1[1])*16 + hex2bin(pc1[2]);
					*pc1 = x;
					memmove (pc1+1, pc1+3, strlen(pc1));
				}
			}
		}

		count_ul = 0;
		for (pc1=acline; *pc1; ) {

			pa[count_ul++] = pc1;
			for (; *pc1 && *pc1 != '_'; ) pc1++;

			if (*pc1 == '_') *pc1++ = 0;

		}
		// fix empty records in sonicwall
		if (pc && *pc) xml_setval (xml_create (pn, count_ul, pa), 1, &pc);
		else xml_create (pn, count_ul, pa);

		//xml_add (pn, acline, pc);

	}

	return TRUE;
}



// memory management  ------------------------------------------------------------

void *CData::allocate(unsigned long n) {
	struct block *ap;

	ap = arena;
	n = roundup(n, sizeof (union align));
	while (n > (unsigned long)(ap->limit - ap->avail)) {
		if ((ap->next = freeblocks) != NULL) {
			freeblocks = freeblocks->next;
			ap = ap->next;
		} else
				{
					unsigned m = sizeof (union header) + n + roundup(10*1024, sizeof (union align));
					ap->next = (block *)malloc(m);
					//memset (ap->next, 0, m);
					ap = ap->next;
					if (ap == NULL) {
							fprintf (stderr, "Error 1034 - Out of memory");
							exit(EXIT_MEMORY);
					}
					ap->limit = (char *)ap + m;
				}
		ap->avail = (char *)((union header *)ap + 1);
		ap->next = NULL;
		arena = ap;

	}
	ap->avail += n;
	return ap->avail - n;
}

void CData::deallocate(void) {
        arena->next = freeblocks;
        freeblocks = first.next;
        first.next = NULL;
        arena = &first;
}

char *CData::cpstring(const char *str) {
    int len;
	char *pc;

	if (str == NULL) return NULL;

	len = (int)strlen (str);

	pc = (char *)allocate (len+1);
	memcpy (pc, str, len+1);
	return pc;
}

