/*********************************************
 *                                           *
 * autodocLX                                 *
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * pdfgenerator based on fpdf                *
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


#ifndef __PDFGEN
#define __PDFGEN

#include "autodoc.h"
#include "dframes.h"
#include "fpdf.h"

#ifdef DT_CALCRECT
#undef DT_CALCRECT
#endif
#ifdef DT_NOPREFIX
#undef DT_NOPREFIX
#endif
#ifdef DT_WORDBREAK
#undef DT_WORDBREAK
#endif
#ifdef DT_NOCLIP
#undef DT_NOCLIP
#endif
#ifdef DT_RALIGN
#undef DT_RALIGN
#endif

#define DT_CALCRECT 	0x01
#define DT_NOPREFIX	0x02
#define DT_WORDBREAK	0x04
#define DT_NOCLIP	0x08
#define DT_RALIGN	0x10


class PDFgen : public FPDF {

public:
	int box;	// draw a box around multicell

	PDFgen() : FPDF () {}
	PDFgen (e_orientation o, e_units u, e_page_sizes p) : FPDF (o, u, p) {}
        PDFgen (char o, char const * u, char const * p) : FPDF (o, u, p) {}
  	~PDFgen ();

	void Init ();
	void Header ();
	void Footer ();
	void Bookmark (char *, int, float);
	void Write (float, std::string);

	void SetFont(const char*, const char*, pdf_float_t);
	ADRECT getImageRect (const char *);

	// windows cross linker has problems with function overloading
	//
	ADRECT em_drawtext(const char *, ADCRect&, int);
	void DrawBox(ADCRect&, bool);
	void DrawLine(ADCRect&);
	void DrawImage(const char*, ADCRect&);

	std::string OutFileName;
	std::string document_creator;

};

#endif //__PDFGEN
