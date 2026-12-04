/*********************************************
 *                                           *
 * autodocLX                                 * 
 *                                           *
 * autodoc for linux                         *
 *                                           *
 *                                           *
 *                                           *
 *                                           *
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


#ifndef __TCL
#define __TCL 

#include "dframes.h"
#include "frame.h"
#include "autodoc.h"
#include "pdfgen.h"

//#include "tcl/tcl.h"
//#include "../tcl8.6.4/generic/tcl.h"


// tcl based DOM pointers
/*	
typedef struct Sxml_pos {
	struct Sxt_node *node;
	int pos;
} xml_pos;
**/

// most of this class is static functions 
// this needed for c-dll linking to TCL

class Ctcl  
{
public:
	// Device context 
	PDFgen *pDC;

	// low level TCL interpreter
	Tcl_Interp *interp;

	
	
	// Generated code (linked to document)
	//CDataFrames *dfs;
	
	int check_code (int code);

	void register_utilities();
	void register_cmd();
	void EnableBatchMode (void);


	// pagination, must be run before geneartimg code	
//	void paginate(char *);
	// generate data frames for GDI display/printing
	void gencode(char *, char *);
	void runtcl(char *, char *);
	void rungdi (char *acfile);
	void debug_print(char *);
	void trb_dump (int lev, void *vn);
	
	Ctcl(Tcl_Interp*, PDFgen*);
	virtual ~Ctcl();

};

#endif
