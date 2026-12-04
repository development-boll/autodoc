/*--------------------------------------------------------*
 *                                                        *
 * autodocCMD   Universal Version of autdoc               *
 *                                                        *
 * this is a new version of autdoc, running on different  *
 * platforms, developed on linux. This version does not   *
 * have a graphical display anymore, it directly generates*
 * output files from configuration input.                 *
 *                                                        *
 * Autodoc V9, LX and CMD have the following in common:   *
 *                                                        *
 *    TRB Treebuffer                                      *
 *    HTML Output                                         *
 *    TCL Conversion scripts used in all versions         *
 *                                                        *
 * AutodocLX does not support:                            *
 *                                                        *
 *    Older config buffer (with exceptions)               *
 *    GDI Output, Viewer, Printing, GUI                   *
 *                                                        *
 *                                                        *
 * (c)BOLL Engineering AG, www.boll.ch, 2016              *
 * all rights reserved                                    *
 *                                                        *
 *--------------------------------------------------------*/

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


#include <stdlib.h>
#include <stdio.h>

#include "genopt.h"
#include "render.h"

#include "media.h"
#include "data.h"
#include "dframes.h"
#include "media.h"

#include "tcl.h"

/* --------------------------------------------------------------------- */

#define OPTIONS "i:r:DBEc:u:ldf:pso:1:2:3:4:5:6:7:8:F"
static const char *usage[] = {
        "[options] infile",
        "-i format   input format (default taken from extension)",
        "            wsm, fortigate, sonic, pan, xml (generic)",
        "-r report   report name, used with xml or to change default",
        "-l          list known input file types",
        "-f format   output format (default pdf)",
        "            pdf, html", /*, word*/
        "-o file     output file name (default input.EXT)",
        "-d          dump tree-buffer",
        "-F          dump frame buffer",
        "-p          hide passwords if possible",
        "-s          short form, cut some details",
        "-1 text     title top left",
        "-2 text     title top middle",
        "-3 text     title top right",
        "-4 text     title bottom left",
        "-5 text     title bottom middle",
        "-6 text     title bottom right",
        "-7 text     cover title",
        "-8 text     cover text",
        "",
        "-E          redirect stderr to stderr.txt",
        "",
	"We need access to adlib. If not found by default, try",
	"export AUTODOC=/path/to/adlib",
    NULL
};

/* --------------------------------------------------------------------- */

//gentag *ptag;		// error processing
int __DEBUG;	// set to 1 for debugging
int dump, dump_d;
int list_types;
Tcl_Interp *pip; // Tcl command interpreter
std::string driver;
std::string outfmt;
//char ofname[5000];
char *ofname = (char *)calloc (5000, 1);

/* --------------------------------------------------------------------- */


int main (int argc, char *argv[])
{
	int i;
	std::string outname;
	std::string intype;
	std::string repname;		// report name

	__DEBUG = 0;	// default
	dump = dump_d = 0;
	list_types = 0;

	// parse options
	genopt opts (argc, argv);

	opts.version = VERSION;
	opts.usage = usage;

	// error and debugging lib
    //    ptag = new gentag (opts.program);

	// default fmt
	outfmt = "pdf";

	// we scan twice, expecially for debug options
	// options processing, not much here
	while ((i=opts.getopt (OPTIONS)) != EOF) {
		switch (i) {
		case 'D':
			__DEBUG = 1;
			break;
		case 'E':
			std::stringstream ss;
			ss << "stderr" << ".txt";
			std::cerr << opts.program << " logfile=" << ss.str() << std::endl;
			std::ofstream *ps = new std::ofstream (ss.str().c_str());
			std::cerr.rdbuf (ps->rdbuf());
			break;
		}
	}
	opts.reset (argc, argv);
	while ((i=opts.getopt (OPTIONS)) != EOF) {
		switch (i) {
		case 'i':
			intype = opts.argval;
			break;
		case 'r':
			repname = opts.argval;
			break;
		}
	}
	// check for options
	if ((intype == "xml") && (repname.length() == 0)) {
		std::cerr << "Error: Option -i xml also needs option -r report" << std::endl;
		exit (8);
	}
		

	// create needed objects
	// the frame stack (fs) is auto-generated statically

	PDFgen *pdf = new PDFgen ('P', "mm", "A4"); // PDF generator based on fpdf

	cdeb << "PDFgen created." << std::endl;

	pip = Tcl_CreateInterp();		// TCL interpreter

	cdeb << "Interpreter created." << std::endl;

	CData trb(pip, pdf);	// allocate treebuffer, including media
	Ctcl tcl(pip, pdf);	// generate TCL engine
	
	// initialze PDF 
	pdf->Init();				// need default or crash

	cdeb << "TCL Engine and TRB created." << std::endl;

	trb.media.Media = FT_NONE; 	// no media yet (needed by setXX functions)

	// options processing part 2
	opts.reset (argc, argv);
  	while ((i=opts.getopt (OPTIONS)) != EOF) {

      switch (i) {

		case '1':
			trb.media.setHeaderLeft (opts.argval);
			break;
		case '2':
			trb.media.setHeaderMiddle (opts.argval);
			break;
		case '3':
			trb.media.setHeaderRight (opts.argval);
			break;
		case '4':
			trb.media.setFooterLeft (opts.argval);
			break;
		case '5':
			trb.media.setFooterMiddle (opts.argval);
			break;
		case '6':
			trb.media.setFooterRight (opts.argval);
			break;
		case '7':
			trb.media.setCoverTitle (opts.argval);
			break;
		case '8':
			trb.media.setCoverText (opts.argval);
			break;
		case 'f':
			outfmt = opts.argval;
			break;
		case 'o':
			outname = opts.argval;
			break;
		case 'd':
			dump = 1;
			break;
		case 'F':
			dump_d = 1;
			break;
		case 'l':
			list_types = 1;
			break;
		case 'u':
			break;
		case 'B':
			pdf->box = 1;
			break;
		case 'p':
			fs.hidepasswords = 1;
			break;
		case 's':
			fs.detailreport = 0;
			break;
		}
	}


	// normal processing

	int type;
	std::string fname;

	Tcl_LinkVar (pip, "exportfile", (char *)&ofname, TCL_LINK_STRING);

	// only show file types and exit
	if (list_types)	{
		trb.media.listAllTypes();
		exit(EXIT_OK);
	}

	char *pc;

	// read input file, if any
	for (i=0; i < opts.argc; i++) {

		fname = opts.args[i];

		strcpy (ofname, opts.args[i]);
		pc = strrchr (ofname, '/');
		if (pc) strcpy (ofname, pc+1);

		// cut old suffix
		pc = strrchr (ofname, '.');
		if (pc && (pc > ofname)) *pc = '\0';

		// check output
		if (outfmt == "pdf") {
			driver = "pdfdrv.adr";
			strcat (ofname, ".pdf");
		}
		if (outfmt == "html") {
			driver = "htmldrv.adr";
			strcat (ofname, ".html");
		}
		if (outfmt == "word") {
			driver = "wordml.adr";
			strcat (ofname, ".xml");
		}
		if (outname.length()) strcpy (ofname, outname.c_str());	// overwritten by -o

		// check data type
		// try to guess type:

		std::ifstream ifs(fname.c_str());
		char buf[1024];		// read sample data from file, dont use -itype to autoselect
		ifs.read (buf, 1024);
		ifs.close ();

		type = trb.media.mapFileType ((char *)intype.c_str(), opts.args[i], buf);
		
		cdeb << "FileType: " << type << "  (" << opts.args[i] << ")" << std::endl;

		if (type == FT_NONE) {
			std::cout << "autodoc: unknown file type" << std::endl;
			exit (EXIT_FILETYPE);
		}

		switch (type) {

		case FT_WSM: // WatchGuard
			std::cout << "Processing WatchGuard File: " << fname << std::endl;
			if (!trb.ReadXMLFile (fname)) exit(EXIT_NOT_WG);
			break;
		case FT_FORTINET:
			std::cout << "Processing Fortinet File: " << fname << std::endl;
			if (!trb.ReadFGConfigFile (fname)) exit(EXIT_NOT_FORTI);
			break;
		case FT_SONIC:
			std::cout << "Processing Sonicwall File: " << fname << std::endl;
			if (!trb.ReadSonicConfigFile (fname)) exit(EXIT_NOT_SONIC);
			break;
		case FT_PAN:
			std::cout << "Processing Paloalto Networks File: " << fname << std::endl;
			if (!trb.ReadXMLFile (fname)) exit(EXIT_NOT_PAN);
			break;
		case FT_XML:
			std::cout << "Processing Generic XML File: " << fname << std::endl;
			if (!trb.ReadXMLFile (fname)) exit(EXIT_NOT_XML);
			break;
		default:
			std::cout << "autodoc: unknown file type" << std::endl;
			exit (EXIT_FILETYPE);
		}
		if (dump) {
			trb.dump (0, trb.root);
		}

		std::string report;
		trb.media.getReport (report);

		// did we overwrite report-name?
		//
		if (repname.length()) report = repname;

		std::cerr << "Media: " << trb.media.Media << " Report: " << report << std::endl;

		// run TCL with selected driver
		tcl.runtcl ((char *)driver.c_str(), (char *)report.c_str());

		std::cerr << "TCL Run Terminated" << std::endl;

		if (dump_d) {
			dump_dframes (trb.dfs);
			exit (EXIT_OK);
		}

		// generate Output

		std::cout << "Generating: " << ofname << std::endl;
		if (outfmt == "pdf") {
			pdf_coding (trb.dfs, pdf, ofname);
		}
		if (outfmt == "html") {
			text_coding (trb.dfs, ofname);
		}
		if (outfmt == "word") {
			// not yet supported
			//text_coding (has_license, trb.dfs, ofname);
		}
		break; // more than one input file currently not supported
	}

	return 0;
}
