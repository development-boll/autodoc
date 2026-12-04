
/* --------------------------------------------------------------------- */

// autodoc rendering functions used in all frontends

/* --------------------------------------------------------------------- */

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


#include "dframes.h"
#include "pdfgen.h"

// dump_dframes (): dump out all data-frames

void dump_dframes (CDataFrames *df);

// pdf_coding (): generate PDF code from dfs output
//
void pdf_coding (CDataFrames *df, PDFgen *pdf, char *outfile);

// text_coding (): generate text (html, xml etc.) code from dfs output
//
void text_coding (CDataFrames *df, char *outfile); 

