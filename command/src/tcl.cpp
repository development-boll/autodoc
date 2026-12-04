/*********************************************
 *                                           *
 * autodocLX                                 * 
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * adapted for autodoc command 2021/22       *
 *                                           *
 *                                           *
 *                                           *
 *                                           *
 * (c) BOLL Engineering AG (www.boll.ch)     *
 *     all rights reserved, 2001-2022        *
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


#if defined(win)
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif
#include <ctype.h>

#include "autodoc.h"
#include "tcl.h"

#include "data.h"
//using namespace adxml;
#include "frame.h"
#include "base64.h"

//#include "table.h"

//#include "Download.h"

//extern CGlobals* pGlobals;

//char  *_fonts[2];

Fonts LastFont, HFFont;

// "standard" position */
//static xml_pos xpos;
static xt_node *xpos;

#define BM_FACT  0.38


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

ADCRect* pvPic = NULL;
int AdjustMode = 0;
//Tcl_HashTable xml_pointer;

char Gac_driver[128];		// global name of driver (same as props[autodoc.driver]) 
							// this is used by table to find out when exporting in HTML

	
void trb_dump (int lev, xt_node *pn);
ADCRect tableRow (Tcl_Interp *ip, int &ov, int colw[], int adjust[], int rmode, int iarg, int argc, char *argv[]);
int table4row (PDFgen *pDC, Tcl_Interp *ip, int &ov, int colw[], int adjust[], int rmode, int iarg, int argc, char *argv[]);
void table4line (void);
int printCmdEx (PDFgen *pDC, Tcl_Interp *ip, int adjust, int argc, const char *argv[]);


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

Ctcl::Ctcl(Tcl_Interp *pip, PDFgen *pdf)
{
	// create TCL interpreter
	interp = pip;

	// create Hash Table for XML position pointers (DOM)
//	Tcl_InitHashTable (&xml_pointer, TCL_STRING_KEYS);

	pDC = pdf;	// our DC is now the PDF generator

	// link in needed variables from framestack
	fs.linkvar (interp);

	// Generic Functions defined in all environments 
	register_utilities ();
	register_cmd();

}



Ctcl::~Ctcl()
{
	// release TCL interpreter
	Tcl_DeleteInterp (interp);

	//xpos = theDoc->xml_locate(0, NULL);
}

void dump (int argc, const char *argv[]) {
	int i;

	std::cerr << "|";
	for (i=1; i < argc; i++) {
		std::cerr << argv[i] << " ";
	}
	std::cerr << "|" << std::endl;
	return;
}

//////////////////////////////////////////////////////////////////////////
// interface methods
//////////////////////////////////////////////////////////////////////////

int Ctcl::check_code (int code) {

	//std::cerr << "Checkcode (" << code << ")" << std::endl;
	if (code == TCL_ERROR) {

		std::cerr << "Error on Line " << interp->errorLine << std::endl << interp->result << std::endl << Tcl_GetVar (interp, "errorInfo", 0) << std::endl;
		
		return 1;
	}
	return 0;
}


void Ctcl::gencode (char *driver, char *report) {

	// reset position to top
	// franestack only needed when
	// generating code in GDI

	fs.clean ();
	fs.page = 0;   // start at page 0
	fs.maxpage = 0;
	
	// run the tcl code
	runtcl (driver, report);
}

// RT entry point! ---------------------------------------------

void Ctcl::runtcl (char *driver, char *report) {

	// load standard scripts first
	// 1. common file (style and procedures)

	std::string script;
	int code;

	// set driver variable
	if (!strcmp(driver, "pdfdrv.adr")) {
		// we fake GDI anyway (let coverpage work on PDF)
		Tcl_SetVar2 (interp, "props", "autodoc.driver", "gdidrv.adr", TCL_GLOBAL_ONLY);
	}
	else {
		Tcl_SetVar2 (interp, "props", "autodoc.driver", driver, TCL_GLOBAL_ONLY);
	}
	strcpy (Gac_driver, driver);

	script = theDoc->libpath ("common.adr");
	std::cout << "Running: " << script << std::endl;
	code = Tcl_EvalFile (interp, script.c_str());

	if (check_code (code)) return;

	// attach driver
	script = theDoc->libpath(driver);
	std::cout << "Running: " << script << std::endl;
	code = Tcl_EvalFile (interp, script.c_str());
	if (check_code (code)) return;

	// run tcl report file

	script = theDoc->libpath(report);
	std::cout << "Running: " << script << std::endl;
	code = Tcl_EvalFile (interp, script.c_str());
	//std::cerr << "Obj.Result.bytes: " << po->bytes << std::endl;
	// this TCL version does NOT signal TCL_ERROR correctly, bad behaviour!!
	// code is always 0 whish is a big problem for us we do not stop
	// processing after fatal error.
	check_code (code);

	// call finalize to allow driver to endup
	std::cout << "Calling: finalize..." << std::endl;
	code = Tcl_Eval (interp, "finalize");
	check_code (code);
}


//////////////////////////////////////////////////////////////////////////////////
// Generic static functions defined in all environments
//////////////////////////////////////////////////////////////////////////////////

int runFileCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	// sytax: run_file <file>
	if (argc < 2) return TCL_ERROR;

	std::string script;
	int code;

	script = theDoc->libpath(argv[1]);

	cdeb << "Running+ " << script << std::endl;
	code = Tcl_EvalFile (intp, (char *)script.c_str());
	//if (theDoc->m_pInterp->check_code(code)) return TCL_ERROR;

	return TCL_OK;
}

// b64fileCmd: return file (image) as base stream

int b64fileCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	if (argc <= 1) return TCL_ERROR;
	std::string s;

	s = base64_encode_file (argv[1]);

	Tcl_SetResult (intp, (char *)s.c_str(), TCL_VOLATILE);

	return TCL_OK;
}

int inNetCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	// syntax: inNet <ip> <no> {<network> <netmask> <yes>}

	if (argc < 3) return TCL_ERROR;
	
	int i = 3;
	char *res = (char *)argv[2];
	unsigned long ip, net, mask;

	ip   = ntohl(inet_addr((char *)argv[1]));

	while (i < argc-2)  {

		net  = ntohl(inet_addr((char *)argv[i++]));
		mask = ntohl(inet_addr((char *)argv[i++]));

		// empty or empty lists {} not taken
		if (argv[i][0] == '\0' || !strcmp((char *)argv[i],"{}")) continue;

		// fix001: allow net to be an IP from subnet
		// net => (net & mask)
		if ((net & mask) == (ip & mask)) res = (char *)argv[i];

		i++;
	}

	Tcl_SetResult (intp, res, TCL_VOLATILE);

	return TCL_OK;
}

// slashCmd: convert from netmask to slash notation
int mask2bitsCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {


	// usage m2b mask
	unsigned long mask;

	mask = ntohl (inet_addr((char *)argv[1]));

	unsigned long i;
	int bits = 0;
	for (i=0x80000000; i > 0; i >>= 1) {
		if ((mask & i) == 0) break;
		bits++;
	}

	char res[32];
	snprintf (res, sizeof(res), (char *)"%d", bits);

	Tcl_SetResult (intp, res, TCL_VOLATILE);

	return TCL_OK;
}


// slashCmd: convert from netmask to slash notation
int bits2maskCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {


	// usage m2b mask
	unsigned long mask = 0L;

	int bits = atoi((char *)argv[1]);
	unsigned long i;
	for (i=0x80000000; i > 0; i >>= 1) {
		if (bits-- <= 0) break;
		
		mask |= i;		
	}
	struct in_addr addr;
	//addr.S_un.S_addr = htonl (mask);
	addr.s_addr = htonl (mask);

	char *pc = inet_ntoa (addr);

	Tcl_SetResult (intp, pc, TCL_VOLATILE);

	return TCL_OK;
}

// keyDecode: translate special binary stuff back to ascii
int keyDecodeCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {


	if (argc != 2) return TCL_ERROR;

	char *pcr;
	char *pnew;

	pnew = strdup ((char *)argv[1]);

	for (pcr = pnew; *pcr; pcr++) {

		if (*pcr == '\001') *pcr = '.';
	}

	Tcl_SetResult (intp, pnew, TCL_VOLATILE);
	(void)free (pnew);

	return TCL_OK;
}

// keyEncode: translate ascii stuff to binary
int keyEncodeCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {


	if (argc != 2) return TCL_ERROR;

	char *pcr;
	char *pnew;

	pnew = strdup ((char *)argv[1]);

	for (pcr = pnew; *pcr; pcr++) {

		if (*pcr == '.') *pcr = '\001';
	}

	Tcl_SetResult (intp, pnew, TCL_VOLATILE);
	(void)free (pnew);

	return TCL_OK;
}

// keyConvert: translate '.' into '\001' inside quoted strings (care about \" too)
int keyConvertCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {


	if (argc != 2) return TCL_ERROR;

	char *pcr;
	char *pnew;
	int backslash = 0;
	int quote = 0;

	pnew = strdup ((char *)argv[1]);

	for (pcr = pnew; *pcr; pcr++) {

		if (*pcr == '\\') {
			backslash++;
			continue;
		}
		if (backslash == 0 && *pcr == '"') {
			if (quote == 0) quote = 1;
			else            quote = 0;
		}
		backslash = 0;
		if (quote == 1 && *pcr == '.') *pcr = '\001';
	}

	Tcl_SetResult (intp, pnew, TCL_VOLATILE);
	(void)free (pnew);

	return TCL_OK;
}



// set max_min_code
int maxMinCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	//pGlobals->m_max_min = atoi (argv[1]);  // new max_min_code 
	
	return TCL_OK;
}

int versionCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	Tcl_SetResult (intp, (char *)theDoc->Version.c_str(), TCL_VOLATILE);

	return TCL_OK;
}

// mvPages: move pages around document
// from page1-page2 to pagepos
//
int mvpagesCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	theDoc->dfs->mvPages (atol((char *)argv[1]), atol((char *)argv[2]), atol((char *)argv[3]));
	
	return TCL_OK;
}

int sectionCmd (ClientData cdat, Tcl_Interp *intp, int argc, const char *argv[]) {

	long start_pos = 0L;
	int doit;

	if (!stricmp ((char *)argv[1], (char *)"end")) {
		if (argc != 3) return TCL_ERROR;
	
		start_pos = atol (argv[2]);
		doit = theDoc->dfs->Section (start_pos, 0);
		snprintf (intp->result, 100, "%d", doit); 

	}
	else if (!stricmp ((char *)argv[1], (char *)"kill")) {
		if (argc != 3) return TCL_ERROR;
	
		start_pos = atol (argv[2]);
		doit = theDoc->dfs->Section (start_pos, 1);
		snprintf (intp->result, 100, "%d", doit); 

	}
	else { // start
		if (argc != 2) return TCL_ERROR;

		start_pos = theDoc->dfs->nextIndex ();
		snprintf (intp->result, 100, "%ld", start_pos); 
	}

	return TCL_OK;
}

// display update warning if we cannot handle some input
int updateCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	std::cerr << "cannot handle input, check for new version" << std::endl;

	return TCL_OK;
}


// ----------------------- CURSORS ------------------------
//
// the cursor interface uses two functions:
//
// cursor 'name' path
//
// where name is the name of the cursor to create and
// path is the initial location of the cursor.
//

struct Cursor {
	int absolute;
	int homepos;
	int numeric;
	int value;
	int pairs;
	int locate;  // locate for add/create
	int options; // auxdata
	int strict;	 // create more errors! not resetted between calls
	xt_node *pn; // cureent position
	xt_node *home; // initial position
};


char *_av[200];


int doReturnPath (xt_node *pn, int lev, xt_node *n_pos) {

	xt_node *p;
	int i;

	// try to scan the whole tree until we reach the current position.
	
	if (lev > 190) return 0;
	if (pn == NULL) return 0;

	_av[lev] = pn->name;

	if (pn == n_pos) {

		_av[lev+1] = NULL;
		return 1;
	}

	for (i=0; i < pn->size; i++) {

		p = pn->p[i];

		if (doReturnPath (p, lev+1, n_pos)) {
			return 1;
		}
						
	}		

	_av[lev] = NULL;
	return 0;
}


void returnPath (Tcl_Interp *ip, xt_node *n_pos) {
	int i;

	_av[1] = NULL;
	if (doReturnPath (theDoc->root, 0, n_pos)) {
	
		// start with #1 we wont show the root node
		for (i=1; (i < 190) && (_av[i] != NULL); i++) {
			Tcl_AppendElement (ip, _av[i]);
		}
	}
	
	return;
}


// cursorCmd: Do the real stuff when a cursor object is called

int cursorCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	struct Cursor *cp;
	xt_node *pn;
	int i, rec;
	char *element;
	char buff[256];
	int x,len;
	char *pcname, *pcvalue;

	cp = (struct Cursor *) cdat;

	// this is the main code
	if (cp == NULL) return TCL_ERROR;
	if (argc <= 1) return TCL_OK; // no command


	// check for options and set defauts
	cp->absolute = 0;
	cp->homepos = 0;
	cp->numeric = 0;
	cp->options = 0;
	cp->value = 0;
	cp->pairs = 0;
	cp->locate = 0;
	
	// defaults that depend on command...
	// must be done before option processing
	if (!stricmp (argv[1], "locate") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "locate"))) cp->absolute = 1;
	if (!stricmp (argv[1], "create") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "create"))) cp->absolute = 1;
	if (!stricmp (argv[1], "num") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "num"))) cp->numeric = 1;
	if (!stricmp (argv[1], "enum") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "enum"))) cp->numeric = 1;
	if (!stricmp (argv[1], "value") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "value"))) cp->value = 1;
	if (!stricmp (argv[1], "get") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "get"))) cp->value = 1;
	if (!stricmp (argv[1], "attr") || ((argc > 2) && (argv[1][0] == '-') && !stricmp (argv[2], "attr"))) cp->options = 1;
	
	i = 1;

	if (argv[i][0] == '-') {
		// options processing
		char *pc;

		for (pc=(char *)&argv[i][1]; *pc; pc++) {
			switch (*pc) {
				case 'a':
					cp->absolute = 1;
					break;
				case 'l':
					cp->locate = 1;
					break;
				case 'r':
					cp->absolute = 0;
					break;
				case 'n':
					cp->numeric = 1;
					break;
				case 'p':
					cp->pairs++;
					break;
				case 'o':
					cp->options = 1;
					break;
				case 'v':
					cp->value = 1;
					break;
				case 's':
					cp->strict = 1;
					break;
				case 'h':
					cp->homepos = 1;
					cp->absolute = 0;	// otherwise h is ignored   BUG 170625
					break;
			}
		}
		i++;
	}
	if (i >= argc) return TCL_OK; // options only, make no sense

	// COMMAND LOOP 
	if (!stricmp ((char *)argv[i], "locate") || !stricmp ((char *)argv[i], "sublocate") || !stricmp ((char *)argv[1], "=")) {
	
		i++;
		if (cp->absolute) {
			if ((argc-i) <= 0) cp->pn = theDoc->root; // reset to root position
			else cp->pn = theDoc->xml_locate (argc-i, (char **)&argv[i]);
		}
		else if (cp->homepos) {
			if ((argc-i) <= 0) cp->pn = cp->home; // reset to home position
			else cp->pn = theDoc->xml_locate (cp->home, argc-i, (char **)&argv[i]);
		}
		else cp->pn = theDoc->xml_locate (cp->pn, argc-i, (char **)&argv[i]); // default behaviour on argc==0 do nothing

	} 
	else if (!stricmp ((char *)argv[i], "home")) {

		i++;
		if (cp->absolute) {
			if ((argc-i) <= 0) cp->home = theDoc->root; // reset to root position
			else cp->home = theDoc->xml_locate (argc-i, (char **)&argv[i]);
		}
		else if (cp->homepos) {
			if ((argc-i) > 0) cp->home = theDoc->xml_locate (cp->home, argc-i, (char **)&argv[i]);
		}
		else {
			if ((argc-i) <= 0) cp->home = cp->pn;
			else cp->home = theDoc->xml_locate (cp->pn, argc-i, (char **)&argv[i]);
		}

	}
	else if (!stricmp ((char *)argv[i], "name") || !stricmp ((char *)argv[i], "value") || !stricmp ((char *)argv[i], "get") || !stricmp ((char *)argv[i], "?")) {

		int def_value;

		def_value = 0;

		// check for a default value. defaults are used as [-- value] at end of arguments
		if (argc > 2) {
			if (!strcmp ((char *)argv[argc-2], "--")) {  // default arg
				def_value = argc-1;
				argc -= 2; 
			}
		}

		// re-position first
		i++;
		element = NULL;

		if (cp->absolute) pn = theDoc->xml_locate (argc-i, (char **)&argv[i]);
		else if (cp->homepos) pn = theDoc->xml_locate (cp->home, argc-i, (char **)&argv[i]);
		else pn = theDoc->xml_locate (cp->pn, argc-i, (char **)&argv[i]);

		if (cp->options) {

			// retrieve auxdata
			if (pn != NULL) element = pn->auxdata;
		}
		else if (cp->value) {

			// value
			if (pn != NULL) element = pn->value;

		}
		else {

			// name
			if (pn != NULL) element = pn->name;
		
		}

		// append result or default value
		if (element != NULL) {
			Tcl_AppendResult (ip, element, NULL);
		}
		else if (def_value > 0) {
			Tcl_AppendResult (ip, (char *)argv[def_value], NULL);
		}

		return TCL_OK;

	}
	else if (!stricmp (argv[i], (char *)"attr")) {

		// Syntax: .cursor attr name [path...] [-- default]
		int def_value, name_value;

		def_value = 0;

		// check for a default value. defaults are used as [-- value] at end of arguments
		if (argc > 2) {
			if (!strcmp ((char *)argv[argc-2], "--")) {  // default arg
				def_value = argc-1;
				argc -= 2; 
			}
		}

		// re-position first
		i++; // attr
		name_value = i;
		i++; // name
		if ((argc-i) < 0) return TCL_OK;  // no name?
		element = NULL;

		if (cp->absolute) pn = theDoc->xml_locate (argc-i, (char **)&argv[i]);
		else if (cp->homepos) pn = theDoc->xml_locate (cp->home, argc-i, (char **)&argv[i]);
		else pn = theDoc->xml_locate (cp->pn, argc-i, (char **)&argv[i]);

		// dont work on NULL pointer
		if (pn == NULL) return TCL_OK; 	// could throw error here

		// atributes always from auxdata, so options should be set
		if (cp->options) {

			// retrieve auxdata
			if (pn != NULL) element = pn->auxdata;
		}
		else if (cp->value) {

			// value
			if (pn != NULL) element = pn->value;

		}
		else {

			// name
			if (pn != NULL) element = pn->name;
		
		}
		// search for the attribute
		// 
		// auxdata should look like: name1="value1" name2="value2"

		char *pc, *pcn=NULL, *pcv = NULL, *pcnew = NULL;

		//cdeb << "Searching in element (" << element << ")" << std::endl;

		if (element && strlen(element)) pcnew = strdup (element);

		for (pc = pcnew; pc && *pc; pc++) {
			//if (isspace(*pc)) continue;
			if (pcn==NULL) pcn = pc;
			if (*pc == '=') { 
				*pc++ = 0;
				if (pcn && strcmp (pcn, argv[name_value])) {
					pcn = NULL;
					if (*pc == '"') {
						pc++;
						while (*pc && *pc != '"') pc++;
					}
					else if (*pc == '\'') {	
						pc++;
						while (*pc && *pc != '\'') pc++;
					}
					else while (*pc && !isspace(*pc)) pc++;	// strictly incorrect in XML
					if (*pc) pc++;  // end-tag or blank
				}
				else if (!pcn || !strcmp (pcn, argv[name_value])) {
					// got it!
					pcv = pc;
					if (*pc == '"') {
						pcv++;
						pc++;	// first "
						while (*pc && *pc != '"') pc++;
					}
					else if (*pc == '\'') {
						pcv++;
						pc++;	// first '
						while (*pc && *pc != '\'') pc++;
					}
					else while (*pc && !isspace(*pc)) pc++;	// strictly incorrect in XML
					*pc = 0;
					break;	// DONE
				}
			}
		}
				
		//cdeb << "ATTR: " << pcv << std::endl;
		
		// append result or default value
		if (pcn != NULL) {
			Tcl_AppendResult (ip, pcv, NULL);
		}
		else if (def_value > 0) {
			Tcl_AppendResult (ip, (char *)argv[def_value], NULL);
		}

		return TCL_OK;

	}
	else if (!stricmp ((char *)argv[i], "list") || !stricmp ((char *)argv[i], "num") || !stricmp ((char *)argv[i], "enum") || !stricmp ((char *)argv[i], "*")) {
		
		i++; // command iteself
		// Syntax: list [sub-path] [? condition]

		if (cp->absolute) pn = theDoc->root;  // -a bugfix 201201
		else if (cp->homepos) pn = cp->home;
		else pn = cp->pn; // good starting point
		if (pn == NULL) {
			if (cp->strict) return TCL_ERROR;
			else return TCL_OK;
		}

		int cond;
		cond = 0;

		int z;
		for (z=i; z < argc; z++) {
			if (!strcmp ((char *)argv[z], "?")) cond = z;
		}

		// no condition but maybe sub-path
		if (cond == 0) {
			pn = theDoc->xml_locate (pn, argc-i, (char **)&argv[i]);
			if (pn == NULL) {
				if (cp->strict) return TCL_ERROR; 
				else return TCL_OK;
			}
		}

		// condition and maybe sub-path
		if (cond > i) {  // path from i to cond

			// .cu -v list name ? type=5       argc=6
			//             i=3  cond=4  
			pn = theDoc->xml_locate (pn, cond-i, (char **)&argv[i]);
			if (pn == NULL) {
				if (cp->strict) return TCL_ERROR;
				else return TCL_OK;
			}
		}

		for (rec=0; rec < pn->size; rec++) {
		
			// condition not met
			//if (cond && (theDoc->xml_locate (pn->p[rec], argc-cond-1, (char *)&argv[cond+1]) == NULL)) continue;
			if (cond && cond < argc-1) {
				
				if ((char)argv[cond+1][0] == '#') {

					sscanf ((char *)argv[cond+1], "#%d", &x);
					if (x != rec) continue; // its not me
				}
		
				// check for value arg: name=value
	
				pcname = (char *)argv[cond+1];
	
				pcvalue = strchr ((char *)argv[cond+1], (int)'=');
				if (pcvalue != NULL) len = pcvalue - pcname;
				else len = strlen(pcname);	

				// fix #001: match real item, not item starting in same name
				// fix #002: allow "=string" or "=" as wildcard for name 
				if ((len == 0) || ((strlen(pn->p[rec]->name) == len) && !strnicmp (pn->p[rec]->name, pcname, len))) {

					if ((pcvalue != NULL) && (strlen (pcvalue) > 1) &&
						((pn->p[rec]->value == NULL) || stricmp (pn->p[rec]->value, pcvalue+1))) continue;
				}
				else continue;

				if (cond && (theDoc->xml_locate (pn->p[rec], argc-cond-2, (char **)&argv[cond+2]) == NULL)) continue;
			}

			if (cp->value)				element = pn->p[rec]->value;
			else if (cp->options)		element = pn->p[rec]->auxdata;
			else						element = pn->p[rec]->name;
				
			snprintf (buff, sizeof(buff), (char *)"#%d", rec);
		
			if (cp->pairs == 2) {
				// name=value pairs
				size_t st = sizeof(buff);
				strncpy (buff, pn->p[rec]->name, st);
				st -= strlen (buff);
				strncat (buff, "=", st);
				st -= strlen (buff);
				strncat (buff, pn->p[rec]->value, st);
				Tcl_AppendElement (ip, buff);
			}
			else if (cp->pairs == 1) {
				Tcl_AppendElement (ip, pn->p[rec]->name);
				Tcl_AppendElement (ip, pn->p[rec]->value);
			}
			else if (cp->numeric) Tcl_AppendElement (ip, buff);
			else Tcl_AppendElement (ip, element);	
		
		}

	}
	else if (!stricmp ((char *)argv[i], "create")) {

		i++;
		if (cp->absolute) cp->pn  = theDoc->xml_create (argc-i, (char **)&argv[i]);
		else if (cp->homepos) cp->pn = theDoc->xml_create (cp->home, argc-i, (char **)&argv[i]);
		else cp->pn  = theDoc->xml_create (cp->pn, argc-i, (char **)&argv[i]);
	}
	else if (!stricmp ((char *)argv[i], "put")) {  // create with value. [a b] c [value]
	
		i++;
		if ((argc-i) <= 0) return TCL_OK;  // no arguments, ignore it
		if ((argc-i) > 1) {
		
			if (cp->absolute) pn  = theDoc->xml_create (argc-i-1, (char **)&argv[i]);
			else if (cp->homepos) pn = theDoc->xml_create (cp->home, argc-i-1, (char **)&argv[i]);
			else pn  = theDoc->xml_create (cp->pn, argc-i-1, (char **)&argv[i]);

			theDoc->xml_setval(pn, 1, (char **)&argv[argc-1]);

		} else { // one argument only
		
			if (cp->absolute) pn  = theDoc->xml_create (argc-i, (char **)&argv[i]);
			else if (cp->homepos) pn = theDoc->xml_create (cp->home, argc-i, (char **)&argv[i]);
			else pn  = theDoc->xml_create (cp->pn, argc-i, (char **)&argv[i]);		
		}

		if (cp->locate) cp->pn = pn;  // forward location to new position
	}
	else if (!stricmp (argv[i], (char *)"add")) {

		i++;

		if ((argc-i) == 1)  pn = theDoc->xml_add(cp->pn, (char *)argv[i], NULL);
		if ((argc-i) == 2)  pn = theDoc->xml_add(cp->pn, (char *)argv[i], (char *)argv[i+1]);


		// return relative branch number as #nn
		// xml_add always adds nodes at the end so the number is size-1
		if (cp->pn && (cp->pn->size > 0)) {

			snprintf (buff, sizeof(buff), (char *)"#%d", cp->pn->size-1);
			Tcl_AppendResult (ip, buff, NULL);
		}

		if (cp->locate) cp->pn = pn;  // forward location to new position
	}
	else if (!stricmp ((char *)argv[i], (char *)"setval") || !stricmp ((char *)argv[i], (char *)"set")) {
	
		i++;

		if (cp->absolute) element=theDoc->xml_setval (NULL, argc-i, (char **)&argv[i]);
		else if (cp->homepos) element=theDoc->xml_setval (cp->home, argc-i, (char **)&argv[i]);
		element=theDoc->xml_setval (cp->pn, argc-i, (char **)&argv[i]);

		// do we need that?
		if (element != NULL) {
			Tcl_AppendResult (ip, element, NULL);
		}
	
	}
	else if (!stricmp (argv[i], "path")) {

		i++;
		if (cp->absolute) pn = theDoc->xml_locate (argc-i, (char **)&argv[i]);
		else if (cp->homepos) pn = theDoc->xml_locate (cp->home, argc-i, (char **)&argv[i]);
		else pn = theDoc->xml_locate (cp->pn, argc-i, (char **)&argv[i]);
		
		returnPath (ip, pn);
	}

		
	return TCL_OK;
}


// Destroy a cursor object

void cursorDeleteCmd (ClientData cdat) {
	struct Cursor *cp;

	cp = (struct Cursor *)cdat;
		
	if (cp != NULL) delete cp;
}

// cursorCmd: create a cursor object

int cursorNewCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	struct Cursor *cp;
	char buf[256];

	// check minimal syntax
	if (argc < 2) return TCL_ERROR;

	if (argv[1][0] != '.') snprintf (buf, sizeof(buf), ".%s", argv[1]); // cursor name
	else				   strncpy (buf, argv[1], sizeof(buf));

	// create a cursor struct
	cp = new Cursor;
	cp->strict = 0;
	cp->locate = 0;
	cp->pn = theDoc->xml_locate (argc-2, (char **)&argv[2]);	// non silly default
	cp->home = cp->pn;  // save initial position

	// create a TCL command, an existing command will be deleted
	Tcl_CreateCommand (ip, buf, &::cursorCmd, cp, &::cursorDeleteCmd); 

	return TCL_OK;
}

/* Table Object (V4) ----------------------------------------------*/

// ----------------------- Tables ------------------------
//
// This is the 4. approach to table handling in autodoc.
// Analogous to cursors we change here to an object model
// for table handling. Thus we have a table object creation 
// and an object command.
//
// table 'tabname' [coldef]...
//
// and
// 
// tabname function [args]
//
#define _MAXCOLS 360
#define _MAXHLEN  64
struct Table {
	int cols;				// number of columns
	int rows;				// row-counter for "current" row
	int colw[_MAXCOLS];		// size of cols in virtual pixels
	int adjust[_MAXCOLS];	// adjustment 0=left, 1=right
	int hcount;				// headers got
	char head[_MAXCOLS][_MAXHLEN];		// head line in TCL notation
	int rowpp;				// row per page
	int h_repeat;			// repeat header on every new page
	int h_tabul;			// underline table header
	int overflow_col;		// column that produced overflow (2022-10-29)
	PDFgen *pDC;			// DC pointer for drawing
};

/* ----------------------------------------------------- */

int table4ovrow (Table *tp, Tcl_Interp *ip, int rmode, int iarg, int argc, char *argv[]);

/* ----------------------------------------------------- */

#define ROW_TEXT 1
#define ROW_BOLD 2
#define ROW_RAW  3
#define ROW_PIC  4


// tableCmd: Do the real stuff when a table object is called

int tableCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	struct Table *tp;
	int i;
	ADCRect rect, BoundingRect;
	
	char *h_argv[_MAXCOLS];	// arg pointers
	
	int row_mode = ROW_TEXT;	// text
	int out_mode = OUT_GDI;
	if (!stricmp (Gac_driver, "htmldrv.adr")) out_mode = OUT_HTML;	// automatically swith to HTML

	tp = (struct Table *) cdat;

	// this is the main code
	if (tp == NULL) return TCL_ERROR;
	if (argc <= 1) return TCL_OK; // no command

	
	// argument counter
	i = 1;
	char *cmd;

	// save command
	cmd = (char *)argv[i++];

	// process options
	while ((argc > i) && argv[i][0] == '-') {
		// options processing
		char *pc;

		for (pc=(char *)&argv[i][1]; *pc; pc++) {
			switch (*pc) {
				case 't':   // text mode
					row_mode = ROW_TEXT;
					break;
				case 'b':   // bold face
					row_mode = ROW_BOLD;
					break;
				case 'r':	// raw mode
					row_mode = ROW_RAW; 
					break;
				case 'p':	// picture mode
					row_mode = ROW_PIC; 
					break;
				case 'h':	// html mode
					out_mode = OUT_HTML; 
					break;
			}
		}
		i++;
	}
	

	// COMMAND LOOP  --------- 
	if (!stricmp (cmd, "def")) {
		int width;

		// .t1 def col0 col1...	
	
		// .t def col-0 col-2 col-3 col-4 ...
		for (tp->cols = 0; i < argc; tp->cols++) {
			if (tp->cols == _MAXCOLS) return TCL_ERROR;
			width = atoi(argv[i++]);
		
			// negative values denote right alignment (text only)
			if (width < 0) tp->adjust[tp->cols] = 1;
			else           tp->adjust[tp->cols] = 0;

			tp->colw[tp->cols] = abs(width);
			//sprintf (tp->head[tp->cols], "");
			tp->head[tp->cols][0] = '\0';
		}		

		// HTML mode
		if (out_mode == OUT_HTML) {
		
			char buf[200];

			snprintf (buf, sizeof(buf), "%s", "<table cellspacing='0' cellpadding='0'>");

			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  buf, strlen(buf));
		}
	} 
	else if (!stricmp (cmd, "repeat")) {
		
		if (i >= argc) return TCL_ERROR;
		tp->h_repeat = atoi (argv[i]);
	}
	else if (!stricmp (cmd, "run")) {   // close table
		
		// HTML mode
		if (out_mode == OUT_HTML) {
		
			char buf[200];

			snprintf (buf, sizeof(buf), "%s", "</table>");

			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  buf, strlen(buf));
		}
	}
	else if (!stricmp (cmd, "tabul")) {
		
		if (i >= argc) return TCL_ERROR;
		tp->h_tabul = atoi (argv[i]);
	}
	else if (!stricmp (cmd, "rows")) {
	
		snprintf (ip->result, 100, "%d", tp->rows);
		return TCL_OK;
	}
	else if (!stricmp (cmd, "head")) {

		// save column headers
		
		// .t head "head 1" "head 2" ...
		for (tp->hcount=0; i < argc; tp->hcount++) {
			if (tp->hcount == _MAXCOLS) return TCL_ERROR;
			strncpy  (tp->head[tp->hcount], argv[i++], _MAXHLEN);
		}		

		// to keep the right ordring print it here
		int j;

		tp->rows++;
		
		// HTML mode
		if (out_mode == OUT_HTML) {
		
			char buf[200];

			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  (char *)"<tr>", 4);

			for (j=0; j < tp->cols; j++) {
			
				snprintf (buf, sizeof(buf),"<th width=\"%d\" align=\"%s\" valign='top'>%s</th>", tp->colw[j], tp->adjust[j]?"right":"left", tp->head[j]);

				theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  buf, strlen(buf));
			}
		
			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  (char *)"</tr>", 5);

			return TCL_OK;
		}

		// .t1 row col col col col...
		if (tp->rowpp++ == 0) { // row per page
			// ouput header first

			for (j=0; j < tp->cols; j++) h_argv[j] = tp->head[j];

			if (tp->h_repeat && tp->hcount) {
				if (tp->h_tabul > 1) table4line();
				table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, ROW_BOLD, 0, tp->cols, h_argv);
				if (tp->h_tabul) table4line();
			}
		}

	}
	else if (!stricmp (cmd, "line")) {
			
		// special rows 
		// "--": draw a line below last row (NEVER break a page here)
		//
		
		if (out_mode == OUT_HTML) {
		
			char buf[200];

			snprintf (buf, sizeof(buf), "<tr><td colspan=%d valign='top'><hr></td></tr>", tp->cols);

			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  buf, strlen(buf));
		
			return TCL_OK;
		}

		table4line();
/*
		rect = fs.get();
		
		rect.SetRect (rect.TopLeft().x, rect.TopLeft().y+6,
			rect.BottomRight().x, rect.TopLeft().y+6);

		fs.reset ();
		fs.add (rect);

		// generate code (if permitted)
		theDoc->gencode (DFOP_LINE, 0, fs.page, rect,  NULL, 0);
	
		// enlarge rect to provide some lines of space
		//
		rect.SetRect (rect.TopLeft().x, rect.TopLeft().y,
			rect.BottomRight().x, rect.BottomRight().y+6);

		fs.replace (rect);

		rect = fs.get_next (rect);
		fs.add (rect);
*/
	}
	else if (!stricmp (cmd, "row")) {
		
		int j;
		
		tp->rows++;
		
		// HTML mode
		if (out_mode == OUT_HTML) {
		
			char buf[200];

			//writeln "<td width=\"$tw($i)\" align=\"$aj($i)\" valign='top'>"	

			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  (char *)"<tr>", 4);

			for (j=0; j < tp->cols; j++) {

				if ((i+j) > argc) break;
			
				if (row_mode == ROW_BOLD) {
					snprintf (buf, sizeof(buf), "<td width=\"%d\" align=\"%s\" valign='top'><b>%s</b></td>", tp->colw[j], tp->adjust[j]?"right":"left", argv[i+j]);
				}
				else {
					snprintf (buf, sizeof(buf), "<td width=\"%d\" align=\"%s\" valign='top'>%s</td>", tp->colw[j], tp->adjust[j]?"right":"left", argv[i+j]);
				}

				theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  buf, strlen(buf));
			}
		
			theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(),  (char *)"</tr>", 5);

			return TCL_OK;
		}

		// Here we  print a single row. ****************************************************************
		//

		// prepare header
		for (j=0; j < tp->cols; j++) h_argv[j] = tp->head[j];

		// first we want to know if the new row can be placed on the pager we have.
		// we will put the row on the page and erase it if it was successful

		int section_start = theDoc->dfs->nextIndex ();

		// place header first
		
		if (tp->rowpp == 0) { // row per page
			
			// ouput header first
			if (tp->h_repeat && tp->hcount) {
				if (tp->h_tabul > 1) table4line();
				table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, ROW_BOLD, 0, tp->cols, h_argv);
				if (tp->h_tabul) table4line();
			}
		}

		// now place the row

		int place =  table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, row_mode, i, argc, (char **)argv);

		if (place == 0) {

			tp->rowpp++;

			// placement worked, all we need
			return 0;
		}

		// placement did not work, try on fresh page

		// now undo everthing
		theDoc->dfs->Section (section_start, 1);

		// create a new page
		fs.newpage(tp->pDC, ip);
		fs.reset();
		fs.set_framedir(FRD_VERTREL);
		tp->rowpp = 0;

		// keep this position
		section_start = theDoc->dfs->nextIndex ();
		
		// place header first
		
		if (tp->rowpp == 0) { // row per page
			
			// ouput header first
			if (tp->h_repeat && tp->hcount) {
				if (tp->h_tabul > 1) table4line();
				table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, ROW_BOLD, 0, tp->cols, h_argv);
				if (tp->h_tabul >= 0) table4line();
			}
		}

		// and now the row
		place = table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, row_mode, i, argc, (char **)argv);

		// success on new page?
		if (place == 0) {

			tp->rowpp++;

			// placement worked, all we need
			return 0;
		}

		// row does not fit a new page, we need to split it

		// now undo everthing
		theDoc->dfs->Section (section_start, 1);
	/*	
		// create a new page
		fs.newpage(tp->pDC, ip);
		fs.reset();
		fs.set_framedir(FRD_VERTREL);
*/
		// we have an oversized row bigger than one page, call table4ovrow to handle this
		table4ovrow (tp, ip, row_mode, i, argc, (char **)argv);

		return 0;		// thats all folks
	}	
	return TCL_OK;
}

// print an oversized row. We come here when the row is bigger than a full free page
//

int table4ovrow (Table *tp, Tcl_Interp *ip, int rmode, int iarg, int argc, char *argv[]) {

	char *h_argv[_MAXCOLS];
	char *p1_argv[_MAXCOLS];
	char *p2_argv[_MAXCOLS];
	std::string s, s1, s2;

	// prepare header
	for (int j=0; j < tp->cols; j++) h_argv[j] = tp->head[j];

	// the column that posed the problem is argv[ov]. We split the contents and try again.
	// split row into two parts
	//
	int len = strlen (argv[tp->overflow_col+iarg]);			// length of failing col

	for (int j=0; j < argc; j++ ) {

		if (j == (tp->overflow_col+iarg)) {

			// failing column

			s = argv[j];
			size_t pos;
			pos = s.find_first_of (" \t\r\n", len/2);
			if (pos != std::string::npos)
				pos = s.find_first_not_of (" \t\r\n", pos);		// non white after half of buffer
			
			//cdeb << "len=" << len << ", pos=" << pos << std::endl;
			
			if (pos == std::string::npos) pos = len/2;			// not found

			s1 = s.substr(0, pos);
			s2 = s.substr(pos);
			p1_argv[j] = (char *)s1.c_str();
			p2_argv[j] = (char *)s2.c_str();
		}
		else {

			// dont need to touch

			p1_argv[j] = argv[j];
			p2_argv[j] = argv[j];
		}
	}

	// keep this position
	int section_start = theDoc->dfs->nextIndex ();
	
	// place header first
	
	if (tp->rowpp == 0) { // row per page
		
		// ouput header first
		if (tp->h_repeat && tp->hcount) {
			if (tp->h_tabul > 1) table4line();
			table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, ROW_BOLD, 0, tp->cols, h_argv);
			if (tp->h_tabul >= 0) table4line();
		}
	}
	
	// try to print smaller col of row
	int place = table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, rmode, iarg, argc, (char **)p1_argv);

	if (place == 1) {

		// still to big

		// now undo everthing (including header, if we have one)
		theDoc->dfs->Section (section_start, 1);

		fs.reset();
		tp->rowpp = 0;

		// still too big, retry in recursion
		table4ovrow (tp, ip, rmode, iarg, argc, (char **)p1_argv);
	}

	// done, for lower part as well

	tp->rowpp = 1; // we do it here	
	fs.newpage(tp->pDC, ip);

	section_start = theDoc->dfs->nextIndex ();

	if (tp->h_repeat && tp->hcount) {
		if (tp->h_tabul > 1) table4line();
		table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, ROW_BOLD, 0, tp->cols, h_argv);
		if (tp->h_tabul >= 0) table4line();  // tabul 0: only for overflow (table 3 emualtion mode)
	}

	place = table4row (tp->pDC, ip, tp->overflow_col, tp->colw, tp->adjust, rmode, iarg, argc, (char **)p2_argv);

	if (place == 1) {

		// still to big

		// now undo everthing (including header, if we have one)
		theDoc->dfs->Section (section_start, 1);

		fs.reset();
		tp->rowpp = 0;

		// still too big, retry in recursion
		table4ovrow (tp, ip, rmode, iarg, argc, (char **)p2_argv);
	}
	
	return 0;
}

// Destroy a Table object

void tableDeleteCmd (ClientData cdat) {
	struct Table *tp;

	tp = (struct Table *)cdat;
		
	if (tp != NULL) delete tp;
}

// tableCmd: create a table object

int table4Cmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	struct Table *tp;
	PDFgen *pDC = (PDFgen *)cdat;


	// check minimal syntax
	if (argc < 2) return TCL_ERROR;

	// create a cursor struct
	tp = new Table;

	// defaults
	tp->pDC = pDC;
	tp->rowpp = 0; // row per page
	tp->rows = 0;  // absolute number of rows
	tp->cols = 0;
	tp->hcount = 0;
	tp->h_repeat = 1;
	tp->h_tabul = 1;
	tp->overflow_col = 0;		// no overflow yet


	// create a TCL command, an existing command will be deleted
	Tcl_CreateCommand (ip, (char *)argv[1], &::tableCmd, tp, &::tableDeleteCmd); 

	return TCL_OK;
}


/*-----------------------------------------------------------------*/

int xml_exportCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *filename;


	// write Tree-buffer to file as xml
	filename = NULL;
	if (argc > 1) filename = (char *)argv[1];

	if (filename == NULL) {
		theDoc->WriteXMLFile("outfile.xml");
	} 
	else { 
		theDoc->WriteXMLFile(filename);
	}

	return TCL_OK;
}

// ----------------------- X M L --------------------------

// Due to historical reasons we have a somehow strange mapping here
//
// TCL-Function		Equivalent		C++-Function
// ----------------------------------------------------
//
//	xlocate			xml_locate		xml_locateCmd
//	xslocate		xml_sublocate	xml_sublocateCmd
//	xlist			xml_list3		xml_list3Cmd
//	xalist							xalistCmd
//	xclist			xml_list2		xml_listCmd
//					xml_list		xml_listCmd
//	xnum							xnumCmd
//	xanum							xanumCmd
//	xcnum			xml_enum		xml_enumCmd
//	xname			xml_name		xml_nameCmd
//	xaname							xanameCmd
//	xvalue			xml_value		xml_valueCmd
//	xavalue							xavalueCmd
//  xgetrec			xml_getrec		xml_getrecCmd
//	

// xml stuff: return a "horizontal" list

int xml_listCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;


	while ((element=theDoc->xml_list (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		rec++;
		Tcl_AppendElement (ip, element);
	}

	return TCL_OK;
}

// list2: always list located elements not constraint 

int xml_list2Cmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;


	while ((element=theDoc->xml_enum (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		rec++;
		Tcl_AppendElement (ip, element);
	}

	return TCL_OK;
}

// list2: always list located elements not constraint 

int xml_list3Cmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;


	while ((element=theDoc->xml_list3 (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		rec++;
		Tcl_AppendElement (ip, element);
	}

	return TCL_OK;
}

// list4: list values [of same name]: xvlist

int xvlistCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	xt_node *element;
	int rec = 0;


	while ((element=theDoc->xml_list4 (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		rec++;
		if (element->value != NULL) {
			Tcl_AppendElement (ip, element->value);
		}
	}

	return TCL_OK;
}



// alist: like list3 but with absolute path (no locator) 

int xalistCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;


	while ((element=theDoc->xml_list3 (NULL, rec, argc-1, (char **)&argv[1])) != NULL) {
		rec++;
		Tcl_AppendElement (ip, element);
	}

	return TCL_OK;
}

// xml stuff: return a "horizontal" as item numbers

int xml_enumCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;
	char buff[100];

	while ((element=theDoc->xml_enum (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		snprintf (buff, sizeof(buff), (char *)"#%d", rec++);
		Tcl_AppendElement (ip, buff);
	}

	return TCL_OK;
}

// xml stuff: return a "horizontal" as item numbers

int xnumCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;
	char buff[100];

	while ((element=theDoc->xml_list3 (xpos, rec, argc-1, (char **)&argv[1])) != NULL) {
		snprintf (buff, sizeof(buff), (char *)"#%d", rec++);
		Tcl_AppendElement (ip, buff);
	}

	return TCL_OK;
}

// xml stuff: return a "horizontal" as item numbers

int xanumCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int rec = 0;
	char buff[100];

	while ((element=theDoc->xml_list3 (NULL, rec, argc-1, (char **)&argv[1])) != NULL) {
		snprintf (buff, sizeof(buff), (char *)"#%d", rec++);
		Tcl_AppendElement (ip, buff);
	}

	return TCL_OK;
}

// get single value 

int xml_valueCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int def_value = 0;
	
	if (argc > 2) {
		if (!strcmp ((char *)argv[argc-2], (char *)"--")) {  // default arg
			def_value = argc-1;
			argc -= 2; 
		}
	}

	element=theDoc->xml_value (xpos, argc-1, (char **)&argv[1]);
	if (element != NULL) {
		Tcl_AppendResult (ip, element, NULL);
	}
	else if (def_value > 0) {
		Tcl_AppendResult (ip, (char *)argv[def_value], NULL);
	}

	return TCL_OK;
}

int xavalueCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;
	int def_value = 0;

	if (argc > 2) {
		if (!strcmp ((char *)argv[argc-2], (char *)"--")) {  // default arg
			def_value = argc-1;
			argc -= 2; 
		}
	}

	element=theDoc->xml_value (NULL, argc-1, (char **)&argv[1]);
	if (element != NULL) {
		Tcl_AppendResult (ip, element, NULL);
	}	
	else if (def_value > 0) {
		Tcl_AppendResult (ip, (char *)argv[def_value], NULL);
	}

	return TCL_OK;
}

// write single value 

int xml_setvalCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;


	element=theDoc->xml_setval (xpos, argc-1, (char **)&argv[1]);

	// do we need that?
	if (element != NULL) {
		Tcl_AppendResult (ip, element, NULL);
	}

	return TCL_OK;
}

// create new node (should we use subpath here??)

int xml_addCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	
	xt_node *pn = NULL;

	if (argc == 2)
		pn = theDoc->xml_add(xpos, (char *)argv[1], NULL);

	if (argc == 3)
		pn = theDoc->xml_add(xpos, (char *)argv[1], (char *)argv[2]);

	// return relative branch number as #nn
	// xml_add always adds nodes at the end so the number is size-1
	if (xpos && (xpos->size > 0)) {

		char buf[100];

		snprintf (buf, sizeof(buf), (char *)"#%d", xpos->size-1);
		Tcl_AppendResult (ip, buf, NULL);
	}

	return TCL_OK;
}

// get single name (useful for #nn arguments) 

int xml_nameCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;

	element=theDoc->xml_name (xpos, argc-1, (char **)&argv[1]);
	if (element != NULL) {
		Tcl_AppendResult (ip, element, NULL);
	}

	return TCL_OK;
}

int xanameCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *element;

	element=theDoc->xml_name (NULL, argc-1, (char **)&argv[1]);
	if (element != NULL) {
		Tcl_AppendResult (ip, element, NULL);
	}

	return TCL_OK;
}

// locate new position and reposition to item 0

int xml_locateCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	xpos = theDoc->xml_locate (argc-1, (char **)&argv[1]);

	return TCL_OK;
}

int xml_sublocateCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	xpos = theDoc->xml_locate (xpos, argc-1, (char **)&argv[1]);

	return TCL_OK;
}

int xml_createCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	xpos = theDoc->xml_create (argc-1, (char **)&argv[1]);

	return TCL_OK;
}

int xml_subcreateCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	xpos = theDoc->xml_create (xpos, argc-1, (char **)&argv[1]);

	return TCL_OK;
}



int xml_getrecCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	char *name, *value, *pc, *args[2];
	int rec = 0;
	xt_node *pn;

	// syntax: xml_getrec <array_name> [sub_loc's]

	//if (argc < 2) return TCL_ERROR;

	pn = xpos;
	if (argc > 2) {
		pn = theDoc->xml_locate(xpos, argc-2, (char **)&argv[2]);
		if (pn == NULL) return TCL_OK;
	}

	if (argc > 1) Tcl_UnsetVar (ip, (char *)argv[1], 0);

	while (theDoc->xml_getitem (pn, rec, &name, &value) == 0) {
		
		if (argc > 1) {
			Tcl_SetVar2 (ip, argv[1], name, value, 0);
		}
		args[0] = name;
		args[1] = value;
		pc = Tcl_Merge (2, args);
		Tcl_AppendElement (ip, pc);
		Tcl_Free (pc);
	}
	return TCL_OK;
}

int mboxCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	int i;

	for (i=1; i < argc; i++) {
		std::cerr << argv[i] << std::endl;
	}

	return TCL_OK;
}


int mboxConsoleCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	int i;

	for (i=1; i < argc; i++) {
		std::cerr <<  (char *)argv[i] << std::endl;
	}

	return TCL_OK;
}


void Ctcl::register_utilities()
{
	Tcl_CreateCommand (interp, "cursor", &::cursorNewCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_export", &::xml_exportCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_enum", &::xml_enumCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xnum", &::xnumCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xanum", &::xanumCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xcnum", &::xml_enumCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_list", &::xml_listCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_list2", &::xml_list2Cmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_list3", &::xml_list3Cmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xlist", &::xml_list3Cmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xalist", &::xalistCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xclist", &::xml_list2Cmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xvlist", &::xvlistCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_value", &::xml_valueCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xvalue", &::xml_valueCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xavalue", &::xavalueCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_name", &::xml_nameCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xname", &::xml_nameCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xaname", &::xanameCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_locate", &::xml_locateCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_sublocate", &::xml_sublocateCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xlocate", &::xml_locateCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xslocate", &::xml_sublocateCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	
	Tcl_CreateCommand (interp, "xml_getrec", &::xml_getrecCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xgetrec", &::xml_getrecCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "xml_create", &::xml_createCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_subcreate", &::xml_subcreateCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_add", &::xml_addCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "xml_setval", &::xml_setvalCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "inNet", &::inNetCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "b2m", &::bits2maskCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "m2b", &::mask2bitsCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "movepages", &::mvpagesCmd, (ClientData)0, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "df_section", &::sectionCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "update_dialog", &::updateCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "set_maxmin", &::maxMinCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "get_version", &::versionCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "keyDecode", &::keyDecodeCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "keyEncode", &::keyEncodeCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "keyConvert", &::keyConvertCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "run_file", &::runFileCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);

	Tcl_CreateCommand (interp, "mbox", &::mboxCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);

	return;
}

////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////

int writeCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	
	// generate code (if permitted)
	theDoc->gencode (DFOP_WRITE, 0, 0, ADCRect(), (char *)argv[1], strlen((char *)argv[1]));

	return TCL_OK;
}

int writelnCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	
	// generate code (if permitted)
	if (argc == 3) {
		if (!stricmp ((char *)argv[1], (char *)"cover")) {		// 20220225: changed from frameset (tb)
			theDoc->gencode (DFOP_WRITELN, 2, 0, ADCRect(), (char *) argv[2], strlen((char *)argv[2]));
		} else if (!stricmp ((char *)argv[1], (char *)"toc")) {
			theDoc->gencode (DFOP_WRITELN, 1, 0, ADCRect(), (char *) argv[2], strlen((char *)argv[2]));
		}
	}
	if (argc == 2) {
		theDoc->gencode (DFOP_WRITELN, 0, 0, ADCRect(), (char *) argv[1], strlen((char *)argv[1]));
	}

	return TCL_OK;
}

int frameCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	ADCRect rect;
	PDFgen *pDC = (PDFgen *)cdat;
	int olddir = -1;

	//TRACE ("==============S> frame %s\n", argv[1]);
	
	extern void hf_print (PDFgen *, std::string, int, ADCRect);
	static int ypos = 0;
	
	rect = fs.get_modified (2, argc, (char **)argv);

	if (!stricmp ((char *)argv[1], (char *)"add"))		fs.add (rect);
	if (!stricmp ((char *)argv[1], (char *)"replace"))	fs.replace (rect);
	if (!stricmp ((char *)argv[1], (char *)"reset"))	fs.reset();
	if (!stricmp ((char *)argv[1], (char *)"clean"))	fs.clean();
	if (!stricmp ((char *)argv[1], (char *)"push"))		fs.push ();
	if (!stricmp ((char *)argv[1], (char *)"pop"))		fs.pop ();
	if (!stricmp ((char *)argv[1], (char *)"union"))	fs.mk_union ();
	if (!stricmp ((char *)argv[1], (char *)"clip"))		fs.set_clip ();
	if (!stricmp ((char *)argv[1], (char *)"hfrect"))	fs.set_hfrect ();
	if (!stricmp ((char *)argv[1], (char *)"del"))		fs.del();
	if (!stricmp ((char *)argv[1], (char *)"next"))		fs.add (fs.get_next (fs.get()));
	if (!stricmp ((char *)argv[1], (char *)"new"))	{
		fs.newpage(pDC, ip);
	}
	if (!stricmp ((char *)argv[1], (char *)"vert"))		olddir = fs.set_framedir(FRD_VERT);
	if (!stricmp ((char *)argv[1], (char *)"vertrel"))	olddir = fs.set_framedir(FRD_VERTREL);
	if (!stricmp ((char *)argv[1], (char *)"horiz"))	olddir = fs.set_framedir(FRD_HORIZ);
	if (!stricmp ((char *)argv[1], (char *)"horizcol"))	olddir = fs.set_framedir(FRD_HORIZCOL);
	if (!stricmp ((char *)argv[1], (char *)"dump"))		Tcl_AppendElement(ip, fs.dump(argv[2]));
	if (!stricmp ((char *)argv[1], (char *)"cb"))		fs.cond_break (pDC, ip, rect.TopLeft().x);
	if (!stricmp ((char *)argv[1], (char *)"printheader"))	fs.PrintHeader (pDC, ip);
	if (!stricmp ((char *)argv[1], (char *)"printfooter"))	fs.PrintFooter (pDC, ip);
	if (!stricmp ((char *)argv[1], (char *)"setfooter"))	fs.SetFooter ((char *)argv[2], (char *)argv[3], (char *)argv[4]);
	if (!stricmp ((char *)argv[1], (char *)"setheader"))	fs.SetHeader ((char *)argv[2], (char *)argv[3], (char *)argv[4]);


	if (!stricmp ((char *)argv[1], (char *)"debug"))	fs.debug ^= 1; 

	// alignement directions return value
	switch (olddir) {
	case FRD_VERT:		Tcl_AppendElement (ip, (char *)"vert");		break;
	case FRD_HORIZ:		Tcl_AppendElement (ip, (char *)"horiz");	break;
	case FRD_VERTREL:	Tcl_AppendElement (ip, (char *)"vertrel");	break;
	case FRD_HORIZCOL:	Tcl_AppendElement (ip, (char *)"horizcol");	break;
	}

	
	if (fs.debug) {
		
		int y2pos = rect.TopLeft().y;

		if (ypos > 2600) ypos = 0;
		if (y2pos >= (ypos+40)) ypos = y2pos;
		else                    ypos = ypos + 40;
		

		rect.SetRect (4, ypos, 200, 3000);
		hf_print (pDC, argv[1], 0, rect);
	}

	return 0;
}


int echoCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	int i;

	for (i=1; i < argc; i++) Tcl_AppendElement (ip, (char *)argv[i]);

	return TCL_OK;
}




ADCRect bm_getrect (int width, int height, int pos, int argc, char *argv[]) {
	extern int add_modified (char *, int, int); // static in CFrame
	ADCRect rect;

	int x1 = 0;
	int y1 = 0;
	int x2 = width-1;
	int y2 = height-1;

	if (pos < argc)	x1 = add_modified (argv[pos++], x1, x2);
	if (pos < argc)	y1 = add_modified (argv[pos++],	y1, y2);
	if (pos < argc)	x2 = add_modified (argv[pos++], x2, x1);
	if (pos < argc) y2 = add_modified (argv[pos++], y2, y1);

	rect.SetRect (x1, y1, x2, y2);

	return rect;
}

int TOCCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	ADCRect rect; // dummy

	// generate Table of Contents
		
	theDoc->gencode (DFOP_TOC, 0, fs.page, rect,  NULL, 0);
	return TCL_OK;
}

int drawCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	PDFgen *pDC = (PDFgen *)cdat;
	ADCRect rect;
	int x, y;
	int cx=0, cy=0;
	int bounding_right = 0;


	if (!stricmp (argv[1], "bbox")) {

		if (pvPic != NULL) {
			rect = pvPic;
		} else {
			rect = fs.get_modified (2, argc, (char **)argv);
		}
		// generate code (if permitted)
		theDoc->gencode (DFOP_BOX, 0, fs.page, rect,  NULL, 0);

		return TCL_OK;
	}

	if (!stricmp (argv[1], "box")) {

		if (pvPic != NULL) {
			rect = bm_getrect (pvPic->Width(), pvPic->Height(), 2, argc, (char **)argv);
			// ?? rect += pvPic->TopLeft();
		} else {
			rect = fs.get_modified (2, argc, (char **)argv);
		}

		fs.reset ();
		fs.add (rect);

		// generate code (if permitted)
		theDoc->gencode (DFOP_BOX, 0, fs.page, rect,  NULL, 0);
		
		rect = fs.get_next (rect);
		fs.add (rect);

		return TCL_OK;
	}

	if (!stricmp (argv[1], "line")) {

		if (pvPic != NULL) {
			rect = bm_getrect (pvPic->Width(), pvPic->Height(), 2, argc, (char **)argv);
			// ?? rect += pvPic->TopLeft();
		} else {
			rect = fs.get_modified (2, argc, (char **)argv);
		}

		fs.reset ();
		fs.add (rect);

		// generate code (if permitted)
		theDoc->gencode (DFOP_LINE, 0, fs.page, rect,  NULL, 0);
	
		rect = fs.get_next (rect);
		fs.add (rect);

		return TCL_OK;
	}
/**
	string FilePath;

	//FilePath = theDoc->Settings.getPicFilePath(argv[1]);
	FilePath = "../install/pics/";
	FilePath += argv[1];
***/
/**
	if (!zDib.Load (FilePath)) {
		//AfxMessageBox(FilePath);
		
		return TCL_OK;
	}			
	size = zDib.GetSize();
**/
	ADCRect irect;
	irect = pDC->getImageRect (argv[1]);

	// if rectangle is 0, ignore request
    if (irect == 0) {
		return TCL_OK;  // we dont break here
	}

	double factor = 1.0;
	if (argc > 3  && !stricmp((char *)argv[2], "resize")) {
	
		factor = atof ((char *)argv[3]);
		
		if (pvPic != NULL) {
			rect = bm_getrect (pvPic->Width(), pvPic->Height(), 4, argc, (char **)argv);
			// ?? rect += pvPic->TopLeft();
		} else {
			rect = fs.get_modified (4, argc, (char **)argv);
		}
	} else if (argc > 3  && !stricmp((char *)argv[2], "size")) {
		
		double width = (double)atof ((char *)argv[3]);
		
		// ? factor = width/(double)size.cx;

		if (pvPic != NULL) {
			rect = bm_getrect (pvPic->Width(), pvPic->Height(), 4, argc, (char **)argv);
			// ?? rect += pvPic->TopLeft();
		} else {
			rect = fs.get_modified (4, argc, (char **)argv);
		}
	} else {
		if (pvPic != NULL) {
			rect = bm_getrect (pvPic->Width(), pvPic->Height(), 2, argc, (char **)argv);
			// ?? rect += pvPic->TopLeft();
		} else {
			rect = fs.get_modified (2, argc, (char **)argv);	
		}
	}	

	// enlarge horizontally for column processing
	bounding_right = rect.right;

	// calculate df (data frame)
	x = rect.TopLeft().x;
	y = rect.TopLeft().y;
	cx = x + (irect.right * factor);
	cy = y + (irect.bottom * factor);

	//std::cerr << "x=" << x << " y=" << y << " cx=" << cx << " cy=" << cy << std::endl;
	rect.SetRect (x,y,cx,cy);	

	// generate code
	theDoc->gencode (DFOP_BITMAP, (int)(100*factor), fs.page, rect, (char *)argv[1], 0);
	
	if (fs.framdir != FRD_HORIZ) rect.right = bounding_right; // column processing

	fs.setpage (pDC, ip, rect);	
	fs.reset ();
	fs.add (rect);	
	
	// calculate ff (following frame)
	rect = fs.get_next (rect);
	fs.add (rect);

    return TCL_OK;
}


void mkfont (PDFgen *pDC, char *fontname, int fi, int height, int weight) {
#if 0
	CFont *_oldie;
	int ret;

	if (fi < 0 || fi > 1) fi = 0;

	_oldie = _fonts[fi];
	_fonts[fi] = NULL;

	_fonts[fi] = new CFont();
  
	ret = _fonts[fi]->CreateFont(height, 0, 0, 0,
         weight, FALSE, FALSE,
         FALSE, ANSI_CHARSET, OUT_TT_PRECIS /*OUT_DEFAULT_PRECIS*/, CLIP_DEFAULT_PRECIS,
         /* DEFAULT_QUALITY */ ANTIALIASED_QUALITY, VARIABLE_PITCH | FF_DONTCARE, fontname);

	// if we cannot generate that font, we cannot select it.
	if (ret != 0) pDC->SelectObject (_fonts[fi]);

	if (_oldie != NULL) {
		delete _oldie;
	}
#endif
	return;
}


int fontCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	PDFgen *pDC = (PDFgen *)cdat;
	int i;
	int fontno = 0;  // 0=normal, 1=header
	Fonts fontstruct;

	// defaults
	fontstruct.height = 100;
	fontstruct.weight = FW_NORMAL;


	//	options
	i = 1;
	if ((argc > i) && !stricmp ((char *)argv[i], "-head")) {
		i++;
		fontno = 1;
	}

	if (argc > i) {
		strcpy (fontstruct.name, (char *)argv[i]);
		i++;
	}
	else return TCL_OK;     // fontname needed

	if (argc > i) { 
		fontstruct.height = atoi ((char *)argv[i]);
		i++;
	}
	
	// modifiers 
	for (; i < argc; i++) {
		if (!stricmp ((char *)argv[i], "bold")) fontstruct.weight = FW_BOLD;
	}

	// generate code
	ADRECT rect; // dummy
	rect.left = 0; rect.top = 0; rect.bottom = 0; rect.right = 0;

	theDoc->gencode (DFOP_FONT, fontno, fs.page, rect, (char *)&fontstruct, sizeof(Fonts));

	// Save Font
	if (fontno == 1) HFFont = fontstruct; // struct copy
	else LastFont = fontstruct;

	// create and save font
	// we need it for geometry calculations
	//mkfont (pDC, fontstruct.name, fontno, fontstruct.height, fontstruct.weight);

	return TCL_OK;
}

void hf_print (PDFgen *pDC, std::string str, int pos, ADCRect bound) {

	int x, y;
	ADCRect rect = bound;
	// change font temporarily if we have one!		
	theDoc->gencode (DFOP_FONT, 1, fs.page, rect, (char *)&HFFont, sizeof(Fonts));

	// calculate needed rectangle
	pDC->em_drawtext(str.c_str(),rect,DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);
	rect.right += RectOffset;

	switch (pos) {

	// header
	case 0:
		y = bound.TopLeft().y;
		x = bound.TopLeft().x;
		break;

	case 1:
		y = bound.TopLeft().y;
		x = bound.CenterPoint().x - (rect.Width()/2);
/**
		TRACE ("bound.x1=%d, bound.x2=%d, rect.x1=%d, rect.x2=%d\n",
			bound.TopLeft().x, bound.BottomRight().x,
			rect.TopLeft().x, rect.BottomRight().x);

		TRACE ("x=%d, width/2=%d, str=%s\n", 
			bound.CenterPoint().x, (rect.Width()/2), (LPCSTR)str);

**/
		break;

	case 2:
		y = bound.TopLeft().y;
		x = bound.BottomRight().x - rect.Width();
		break;
	
	// footer
	case 3:
		y = bound.BottomRight().y - rect.Height();
		x = bound.TopLeft().x;
		break;

	case 4:
		y = bound.BottomRight().y - rect.Height();
		x = bound.CenterPoint().x - (rect.Width()/2);

		break;
	case 5:
		y = bound.BottomRight().y - rect.Height();
		x = bound.BottomRight().x - rect.Width();

		break;
	}

	rect.SetRect (x, y, bound.BottomRight().x, bound.BottomRight().y);

	//cdeb << "hf_print:: Text='" << str << "' rect=" << rect << std::endl; 

	// generate code
	theDoc->gencode (DFOP_TEXT, 1, fs.page, rect, (char *)str.c_str(), 0);

	// restore font
	theDoc->gencode (DFOP_FONT, 0, fs.page, rect, (char *)&LastFont, sizeof(Fonts));
	return;
}

// return correct full qualified pic picture path
int picpathCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {


	if (argc > 1) {

		std::string res; 

		res = theDoc->picpath(argv[1]);

		Tcl_SetResult (ip, (char *)res.c_str(), TCL_VOLATILE);

		return TCL_OK;
	}
	return TCL_OK;
}

int printCmdEx (ClientData cdat, Tcl_Interp *ip, int adjust, int argc, const char *argv[]) {


	ADCRect rect;
	PDFgen *pDC = (PDFgen *)cdat;
	int right_bound;
	
	// origin
	if (pvPic != NULL) {
		rect = bm_getrect (pvPic->Width(), pvPic->Height(), 2, argc, (char **)argv);
		// TODO! rect += pvPic->TopLeft();
	} else {
		rect = fs.get_modified (2, argc, (char **)argv);
	}
	right_bound = rect.right;

	// calculate needed rectangle

	//pDC->em_drawtext((char *)argv[1], rect, DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);
	pDC->em_drawtext(argv[1], rect, DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);

	if (fs.framdir != FRD_HORIZ) rect.right = right_bound;
	//rect.right += RectOffset;

	// add logical rectangle onto frame stack
	fs.reset ();
    fs.setpage (pDC, ip, rect);
	fs.add (rect);

	// really draw it
	// generate code
	if (adjust == 1) theDoc->gencode (DFOP_TEXTRIGHT, 0, fs.page, rect, (char *)argv[1], 0);
	else		 	 theDoc->gencode (DFOP_TEXT, 0, fs.page, rect, (char *)argv[1], 0);
	
	// frame debugging
//	theDoc->gencode (DFOP_BOX, 0, fs.page, rect,  NULL, 0);

	// calculate ff (following frame)
	rect = fs.get_next (rect);
	fs.add (rect);

//			theDoc->gencode (DFOP_BOX, 0, fs.page, rect,  NULL, 0);

    return TCL_OK;
}

int printCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {


	// AdjustMode is normally 0 unless negative column size
	// has bee given.

	return printCmdEx (cdat, ip, AdjustMode, argc, argv);

}

int printRightCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	return printCmdEx (cdat, ip, 1, argc, argv);
}

int bm_fontCmd (ClientData cdat, Tcl_Interp *ip, int argc, char *argv[]) {
#if 0
	CBitmapDC *pDC = (CBitmapDC *)cdat;
	int i;
	Fonts fontstruct;

	// defaults
	fontstruct.height = 100;
	fontstruct.weight = FW_NORMAL;


	//	options
	i = 1;
	if (argc > i) {
		strcpy (fontstruct.name, argv[i]);
		i++;
	}
	else return TCL_OK;     // fontname needed

	if (argc > i) { 
		fontstruct.height = atoi (argv[i]);
		i++;
	}
	
	// modifiers 
	for (; i < argc; i++) {
		if (!stricmp (argv[i], "bold")) fontstruct.weight = FW_BOLD;
	}

	// generate code
	ADRECT rect; // dummy
	rect.left = 0; rect.top = 0; rect.bottom = 0; rect.right = 0;

	// create and save font
	// we need it for geometry calculations
	// resize font to -4!!
	mkfont (pDC, fontstruct.name, 2, (int)((double)fontstruct.height*BM_FACT), fontstruct.weight);
#endif
	return TCL_OK;
}

int bm_printCmd (ClientData cdat, Tcl_Interp *ip, int argc, char *argv[]) {
#if 0
	CBitmapDC *pDC = (CBitmapDC *)cdat;

	ADCRect rect;

	/*********
	x1 = atoi (argv[2]);
	y1 = atoi (argv[3]);
	x2 = atoi (argv[4]);
	y2 = atoi (argv[5]);

	rect.SetRect (x1, y1, x2, y2);
*/

	rect = bm_getrect (pDC->m_width, pDC->m_height, 2, argc, argv);
	
	// resize to 30%
	rect.SetRect ((int)((double)rect.TopLeft().x*BM_FACT), 
				   (int)((double)rect.TopLeft().y*BM_FACT),
			rect.BottomRight().x, rect.BottomRight().y);

	pDC->em_drawtext(argv[1],&rect,DT_NOPREFIX|DT_WORDBREAK|DT_NOCLIP);
#endif
	return TCL_OK;
}

int bm_printRightCmd (ClientData cdat, Tcl_Interp *ip, int argc, char *argv[]) {
#if 0
	CBitmapDC *pDC = (CBitmapDC *)cdat;

	ADCRect rect;

	rect = bm_getrect (pDC->m_width, pDC->m_height, 2, argc, argv);
	
	// resize to 30%
	rect.SetRect ((int)((double)rect.TopLeft().x*BM_FACT), 
				   (int)((double)rect.TopLeft().y*BM_FACT),
			rect.BottomRight().x*BM_FACT, rect.BottomRight().y*BM_FACT);

	pDC->em_drawtext(argv[1],&rect,DT_NOPREFIX|DT_WORDBREAK|DT_NOCLIP|DT_RIGHT);
#endif
	return TCL_OK;
}

int bm_drawCmd (ClientData cdat, Tcl_Interp *ip, int argc, char *argv[]) {
#if 0
	CBitmapDC *pDC = (CBitmapDC *)cdat;
	ADCRect rect;
	CDib zDib;
	CString FilePath;
	int x, y, cx, cy;

	if (!stricmp (argv[1], "box")) {

		rect = bm_getrect (pDC->m_width, pDC->m_height, 2, argc, argv);
		
		theView->DrawBox (*pDC, rect, false);

		return TCL_OK;
	}

	if (!stricmp (argv[1], "line")) {

		rect = bm_getrect (pDC->m_width, pDC->m_height, 2, argc, argv);
		
		// resize to 30%
		rect.SetRect ((int)((double)rect.TopLeft().x*BM_FACT), 
					(int)((double)rect.TopLeft().y*BM_FACT),
					(int)((double)rect.BottomRight().x*BM_FACT), 
					(int)((double)rect.BottomRight().y*BM_FACT));

		theView->DrawLine (*pDC, rect.left, rect.top, rect.right, rect.bottom, false);		

		return TCL_OK;
	}


	FilePath = theDoc->Settings.getPicFilePath(argv[1]);

	if (!zDib.Load (FilePath)) {
		//AfxMessageBox(FilePath);
		
		return TCL_ERROR;
	}			

	CSize size = zDib.GetSize();

	// resize to 30%
	double factor = BM_FACT; //1.0;
	if (argc > 3  && !stricmp(argv[2], "resize")) {
	
		factor *= atof (argv[3]);
			
		rect = bm_getrect (size.cx, size.cy, 4, argc, argv);

	}
	else if (argc > 3  && !stricmp(argv[2], "size")) {
		double width = (double)atof (argv[3]);
		
		factor *= width/(double)size.cx;
		rect = bm_getrect (size.cx, size.cy, 4, argc, argv);

	}
	else {
		rect = bm_getrect (size.cx, size.cy, 2, argc, argv);		
	}	

	// calculate df (data frame)
	x = (int)((double)rect.TopLeft().x * BM_FACT);
	y = (int)((double)rect.TopLeft().y * BM_FACT);
	cx = x + (int)((double)size.cx * factor);
	cy = y + (int)((double)size.cy * factor);

	rect.SetRect (x,y,cx,cy);	


	// really draw it	 
	zDib.Draw (*pDC, &rect, NULL, false, NULL, false);
#endif
	return TCL_OK;
}



int bitmapCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
#if 0	
	PDFgen *pDC = (PDFgen *)cdat; 
	CDib zDib;
	int x, y;
	int cx=0, cy=0;
	int bounding_right = 0;
	int i_arg;
	CString SaveJpg = "";

	// default size is full width and 1/4 page height
	int size_x, size_y;
	ADCRect rect = fs.get_clip();

	// this seems to be a reasonable default
	// but what if we have NO framestack 
	// or at least no satzspiegel?
	//size_x = (int)rect.Width();
	//size_y = (int)rect.Height()/4;
	
	// this are the arcane defaults, same as above! 
	size_x = 1750;
	size_y = 592;


	// check parameters
	for (i_arg = 1; i_arg < argc; ) {

		if (!stricmp (argv[i_arg], "height")) {
			i_arg++;
			size_y = atoi(argv[i_arg++]);
			continue;
		}

		if (!stricmp (argv[i_arg], "width")) {
			i_arg++;
			size_x = atoi(argv[i_arg++]);
			continue;
		}

		if (!stricmp (argv[i_arg], "savejpg")) {
			i_arg++;
			SaveJpg = (argv[i_arg++]);
			continue;
		}
		break;
	}

	double factor = 1.0;
	if (i_arg < argc && !stricmp(argv[i_arg], "resize")) {
	
		i_arg++;
		factor = atof (argv[i_arg++]);

		rect = fs.get_modified (i_arg, argc-1, argv);
	}
	else if (i_arg < argc  && !stricmp(argv[i_arg], "size")) {

		i_arg++;
		double width = (double)atof (argv[i_arg++]);
		
		factor = width/(double)size_x;
		rect = fs.get_modified (i_arg, argc-1, argv);
	}
	else {

		rect = fs.get_modified (i_arg, argc-1, argv);		
	}	

	// enlarge horizontally for column processing
	bounding_right = rect.right;

	// calculate df (data frame)
	x = rect.TopLeft().x;
	y = rect.TopLeft().y;
	cx = x + (int)((double)size_x * factor);
	cy = y + (int)((double)size_y * factor);

	rect.SetRect (x,y,cx,cy);	

	// this one is used to relativley position the
	// objects on the screen
	pvPic = &rect;
	
	CBitmapDC* pbmDC;
	
	if (SaveJpg.GetLength() > 0) {

		// we scale to 30% to get a reasonably large image 
		pbmDC = new CBitmapDC((int)((double)size_x*BM_FACT),
							(int)((double)size_y*BM_FACT), 
							pDC, RGB(255,255,255));
	
		Tcl_CreateCommand (ip, "print", &::bm_printCmd, (ClientData)pbmDC, (Tcl_CmdDeleteProc *)NULL);
		Tcl_CreateCommand (ip, "rprint", &::bm_printRightCmd, (ClientData)pbmDC, (Tcl_CmdDeleteProc *)NULL);
		Tcl_CreateCommand (ip, "draw", &::bm_drawCmd, (ClientData)pbmDC, (Tcl_CmdDeleteProc *)NULL);
		//Tcl_CreateCommand (ip, "saveAsJpeg", &::bm_SaveAsJpegCmd, (ClientData)pbmDC, (Tcl_CmdDeleteProc *)NULL);
		Tcl_CreateCommand (ip, "font", &::bm_fontCmd, (ClientData)pbmDC, (Tcl_CmdDeleteProc *)NULL);
	}

	if (argc > 1) {

		Tcl_GlobalEval (ip, argv[argc-1]);
	}

	pvPic = NULL;

	// re-register the 'normal' way
	theDoc->m_pInterp->register_cmd();
	if (SaveJpg.GetLength() > 0) {
		
		CBitmap *pBitmap = pbmDC->Close();
		pbmDC->SaveAsJPEG(pBitmap,(LPCTSTR)SaveJpg);
		delete pbmDC;

		// dont manipulate fs in case of export!!
		return TCL_OK;
	}

	// generate code
//	theDoc->gencode (DFOP_CBITMAP, (int)(100*factor), fs.page, rect, (char *)pBitmap, sizeof(CBitmap *));

	if (fs.framdir != FRD_HORIZ) rect.right = bounding_right; // column processing

	fs.setpage (pDC, ip, rect);	
	fs.reset ();
	fs.add (rect);	
	
	// calculate ff (following frame)
	rect = fs.get_next (rect);
	fs.add (rect);
#endif
	return TCL_OK;
}


ADCRect tableRow (Tcl_Interp *ip, int &ov, int colw[], int adjust[], int rmode, int iarg, int argc, char *argv[]) {

	int row = 0;
	ADCRect rect, BoundingRect;

	fs.set_framedir(FRD_HORIZCOL);

	// this one is the free frame for the
	// whole row!

	ADCRect rectF = fs.get();
	int xpos = 0;

	//cdeb << "tableRow:: free frame for the whole row: " << rectF << std::endl;

	// process all rows
	while (iarg < argc) {

		// we expect a 'free frame' on stack
		// restrict it to column width
		//CRect rectF = fs.get();


		//rect = fs.get();
		rect.SetRect (rectF.TopLeft().x+xpos, rectF.TopLeft().y,
			rectF.TopLeft().x+xpos+colw[row], rectF.BottomRight().y );
		fs.add(rect);
		xpos += colw[row];
		//xpos = 0;

		// execute column code
		int this_page = fs.page;
		AdjustMode = adjust[row];  // check for right processing in there 

/*
int ss1, ss2;
ss1 = ss2 = 0;
		if (strlen (argv[iarg]) > 800) {
			argv[iarg][799] = '#';
			ss1 = argv[iarg][800]; argv[iarg][800] = '}';
			ss2 = argv[iarg][801]; argv[iarg][801] = '\0';
		}*/


		// Tcl_Eval (ip, argv[iarg]);

		// we integrate the (b)text macro now
		if ( argv[iarg][0] == '\0') {
			Tcl_Eval (ip, "text { }"); 
		} else {
			if (rmode == ROW_RAW)  Tcl_Eval (ip, argv[iarg]);
			if (rmode == ROW_TEXT) Tcl_VarEval (ip, "text {", argv[iarg], "}", NULL);
			if (rmode == ROW_BOLD) Tcl_VarEval (ip, "btext {", argv[iarg], "}", NULL);
		}

/*		if (ss1) {
		
			argv[iarg][800] = '{';
			argv[iarg][801] = ss2;
			Tcl_Eval (ip, &argv[iarg][800]);
			argv[iarg][800] = ss1;
		}*/


		AdjustMode = 0;  // back to norml in any case!!
		iarg++;
		ov = 0;
		if (fs.page > this_page) {
			ov = row;					// column that produced overflow
			return BoundingRect;
		}

		/* next free frame */
		rect = fs.get();
		fs.del ();	

		if (row == 0) {
			BoundingRect = fs.get();

			//cdeb << "Initialize Bounding Rect: " << BoundingRect << std::endl;
		}
		else {
			// zero size union dont work!
			ADCRect cr;
			cr = fs.get();

			if (cr.Height()==0 || cr.Width()==0) {
//				cr.InflateRect(1,1);
//				TRACE ("** RECT INFLATED **");
			}

			//cdeb << "About to combine: BR: " << BoundingRect << " with fs: " << fs.get() << std::endl;
			BoundingRect |= fs.get();
			//cdeb << "Resuling Rect is: " << BoundingRect << std::endl;
			//theDoc->gencode (DFOP_BOX, 0, fs.page, BoundingRect,  NULL, 0);

		}
		row++;
	}
	return BoundingRect;
}

// draw a line

void table4line (void) {

	ADCRect rect;

	rect = fs.get();
		
	rect.SetRect (rect.TopLeft().x, rect.TopLeft().y+6,
			rect.BottomRight().x, rect.TopLeft().y+6);

	fs.reset ();
	fs.add (rect);

	// generate code (if permitted)
	theDoc->gencode (DFOP_LINE, 0, fs.page, rect,  NULL, 0);
	
	// enlarge rect to provide some lines of space
	//
	rect.SetRect (rect.TopLeft().x, rect.TopLeft().y,
			rect.BottomRight().x, rect.BottomRight().y+6);

	fs.replace (rect);
	
	//fs.set_framedir(FRD_VERTREL);
	fs.set_framedir(FRD_VERT);
	rect = fs.get_next (rect);
	fs.add (rect);
}

// draw single row
int table4row (PDFgen *pDC, Tcl_Interp *ip, int &ov, int colw[], int adjust[], int rmode, int iarg, int argc, char *argv[]) {

	long section_start = 0L;
	
	if (iarg >= argc) {
		// no data
		return 0;
	}

	ADCRect rect, BoundingRect;

	// start a section
	section_start = theDoc->dfs->nextIndex ();

	// run this row
	BoundingRect = tableRow (ip, ov, colw, adjust, rmode, iarg, argc, argv);

	//cdeb << "table4row: BoundingRect=" << BoundingRect << std::endl;
	
	// end column section
	if (theDoc->dfs->Section (section_start, 0) == 1) {

		fs.newpage(pDC, ip);
		fs.reset();
		fs.set_framedir(FRD_VERTREL);

		return 1; // we need to do that outside

		// everything from last exec was undone
		// create a new page and try again
		// Oops: there must be NO chapter headings in this sections!
		// ==> chapter headings cannot be placed inside tables!
		
/*		fs.newpage(pDC, ip);
		BoundingRect = tableRow (ip, colw, adjust, iarg, argc, argv);
*/
	}

	// put BoundingRect back to stack
	fs.reset();
	fs.add (BoundingRect);
	fs.set_framedir(FRD_VERTREL);
	rect = fs.get_next(BoundingRect);
	fs.add (rect);

	return 0;
}


// static column data (we cant use class members we are all static)
//static int Grepeat_header;

// table constraint V3
// SYNTAX: {coldef} {{{col} {col}}...} [{...}]

int table3Cmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {
	PDFgen *pDC = (PDFgen *)cdat; 
	int iarg = 1;

	long section_start = 0L;

//#define_MAXCOLS   360
	int colw[_MAXCOLS];
	int adjust[_MAXCOLS];
//	char *colTitles[_MAXCOLS];
	int colcount = 0;

	if (iarg >= argc) {
		// no coldef
		return TCL_ERROR;
	}

	// get column width definitions
	// negative size imposes right adjustment
	// (currently only honored by print statement)
	char *pc;
	int i;
	int width;

	for (pc=(char *)argv[iarg]; pc && *pc; ) {

		i=(int)strtol (pc, &pc, 10);
		if( pc == NULL || *pc == '\0') break;		

		if (i < 0 || i >= _MAXCOLS) break;

		width = (int)strtol (pc, &pc, 10);

		if (width < 0) adjust[i] = 1;
		else           adjust[i] = 0;

		colw[i]=abs(width);
	}
	iarg++;

	ADCRect rect, BoundingRect;

	// special rows 
	// "--": draw a line below last row (NEVER break a page here)
	//
	if (((iarg+1) == argc) && !strcmp ((char *)argv[iarg], "--")) {
	
		rect = fs.get();
		
		rect.SetRect (rect.TopLeft().x, rect.TopLeft().y+6,
			rect.BottomRight().x, rect.TopLeft().y+6);

		fs.reset ();
		fs.add (rect);

		// generate code (if permitted)
		theDoc->gencode (DFOP_LINE, 0, fs.page, rect,  NULL, 0);
	
		// enlarge rect to provide some lines of space
		//
		rect.SetRect (rect.TopLeft().x, rect.TopLeft().y,
			rect.BottomRight().x, rect.BottomRight().y+6);

		fs.replace (rect);

		rect = fs.get_next (rect);
		fs.add (rect);
		
		return TCL_OK;
	}

	/***
	if (!strncmp ("text {5.39", argv[iarg], 10)) {
		int s;
		s=2;
	}
	*****/

	// start a section
	section_start = theDoc->dfs->nextIndex ();

	int overflow = 0;

	// run this row
	BoundingRect = tableRow (ip, overflow, colw, adjust, ROW_RAW, iarg, argc, (char **)argv);
	
	
	// end column section
	if (theDoc->dfs->Section (section_start, 0) == 1) {
		
		// everything from last exec was undone
		// create a new page and try again
		// Oops: there must be NO chapter headings in this sections!
		// ==> chapter headings cannot be placed inside tables!
		fs.newpage(pDC, ip);
		BoundingRect = tableRow (ip, overflow, colw, adjust, ROW_RAW, iarg, argc, (char **)argv);
	}

	// put BoundingRect back to stack
	fs.reset();
	fs.add (BoundingRect);
	fs.set_framedir(FRD_VERTREL);
	rect = fs.get_next(BoundingRect);
	fs.add (rect);

	return TCL_OK;
}

/********
CTable *_tab = NULL;

int tableCmd (ClientData cdat, Tcl_Interp *ip, int argc, char *argv[]) {

	PDFgen *pDC = (PDFgen *)cdat;
	ADCRect rect;
	int col = 0, cols = 0;
	int i;

	if (!stricmp (argv[1], "def")) {
		if (_tab != NULL) delete _tab;

		cols = argc-2;
		if (cols > 0) {

			_tab = new CTable (argc-2);
			for (i=0; i < cols; i++) {
				_tab->coldef (i, argv[i+2]);
			}
		
			rect = fs.get();
			_tab->setypos (rect.TopLeft().y);

		}
		return TCL_OK;
	}

	if (!stricmp (argv[1], "set")) {
		
		if (_tab == NULL) {
			Tcl_SetErrorCode (ip, "No Table", "cannot set attribute on nihil");
			return TCL_ERROR;
		}
		if (argc < 3) return TCL_OK;
		if (!stricmp (argv[2], "ul"))	{ _tab->line = true; }
		if (!stricmp (argv[2], "noul")) { _tab->line = false; }
	
		return TCL_OK;
	}


	if (_tab == NULL) return TCL_OK;

	if (!stricmp (argv[1], "print")) {
		
		int xpos, ypos, width;
		int next_ypos = 0;
		ADCRect BoundingBox;


		// pass I: calculate sizes
		cols = argc-2;  // table print
		// dont set a NULL bounding box or we fail
		if (cols == 0) return TCL_OK;
		
		// we must do this twice, because
		// we could change the page at any time.
		
		for (i = 0; i < cols; i++) {
				
			xpos = _tab->getxpos (i);
			ypos = _tab->getypos ();
			width = _tab->getcw (i);

			rect = fs.get_modified (xpos, ypos, width);
			
			pDC->em_drawtext(argv[i+2],rect,DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);	
			rect.right += RectOffset;

			fs.setpage (pDC, ip, rect);
								
			// setpos will modify rect if a page break is
			// necessary
			// safe new ypos if page has changed
			_tab->setypos (rect.TopLeft().y);
		}

		BoundingBox.SetRect (0,0,0,0);

		for (i = 0; i < cols; i++) {
				
			xpos = _tab->getxpos (i);
			ypos = _tab->getypos ();
			width = _tab->getcw (i);

			rect = fs.get_modified (xpos, ypos, width);

			pDC->em_drawtext(argv[i+2],rect,DT_NOPREFIX|DT_WORDBREAK|DT_CALCRECT);
			rect.right += RectOffset;
			
			if (next_ypos < rect.BottomRight().y) 
				next_ypos = rect.BottomRight().y;

			// calculate rectangle union
			BoundingBox |= rect;  // calculate complete row

			fs.add (rect);
				
			// really draw it		
			// generate code
			theDoc->gencode (DFOP_TEXT, 0, fs.page, rect, argv[i+2], 0);
		}

		// Version 1.0.3: calculation was made on current page
		// < version 1.0.3 -> text magically disapars.
		// tb 20011015
		if (_tab->line == true) {
							 			
			fs.add (BoundingBox);
			rect = fs.get_modified ("*", "*", "*", "+12");
			BoundingBox = rect;
			fs.del ();
			fs.add (rect);
			next_ypos = rect.BottomRight().y;
				
			// draw a line
			rect.SetRect (_tab->getxpos(0), rect.BottomRight().y-6,
				_tab->getxpos(_tab->cols), rect.BottomRight().y-6);
			
			theDoc->gencode (DFOP_LINE, 1, fs.page, rect, NULL, 0);

			fs.del();
			
			_tab->line = false;
		}
		
		_tab->setypos (next_ypos);
		fs.reset ();
		fs.add (BoundingBox);
		rect = fs.get_next (BoundingBox);
		fs.add (rect);

		return TCL_OK;
	}

	return 0;
}
**********/

int labelCmd (ClientData cdat, Tcl_Interp *ip, int argc, const char *argv[]) {

	ADRECT rect;

	rect = fs.get_modified (3, argc, (char **)argv);

	if (argc < 3) {
		std::cerr << "Syntax error: label <level> <text> [<rect>]" << std::endl;
	}

	// simply generate a label
	//
	theDoc->gencode (DFOP_LABEL, atoi((char *)argv[1]), fs.page, rect, (char *)argv[2], 0);

	return TCL_OK;
}

// print a line of debugging code to report surface.
//
// use printCmdEx to print a line to report window.
// we want to have all that frame/paging stuff so
// this is the most easy way.
// printCmdEx is TCL callback, we need some mimic
// to call it directly.
//
void Ctcl::debug_print(char *text) {

	int argc = 2;
	const char *argv[2];

	argv[0] = "print";
	argv[1] = (const char *)text;

	printCmdEx ((ClientData)pDC, interp, 0, argc, argv);

	return;
}

void Ctcl::EnableBatchMode (void) {

	// dont allow pop-ups in batch mode
	// re-register mbox to writeln
	Tcl_CreateCommand (interp, "mbox", &::mboxConsoleCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);

	return;
}

void Ctcl::register_cmd()
{
	Tcl_CreateCommand (interp, "draw", &::drawCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "print", &::printCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "rprint", &::printRightCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "font", &::fontCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "frame", &::frameCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "table3", &::table3Cmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "table4", &::table4Cmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "echo", &::echoCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "picpath", &::picpathCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "b64file", &::b64fileCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	
	Tcl_CreateCommand (interp, "gentoc", &::TOCCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "label", &::labelCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "write", &::writeCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "writeln", &::writelnCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);
	Tcl_CreateCommand (interp, "bm_bitmap", &::bitmapCmd, (ClientData)pDC, (Tcl_CmdDeleteProc *)NULL);

	return;
}
