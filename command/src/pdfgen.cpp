/*********************************************
 *                                           *
 * autodocLX                                 *
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * pdf generator                             *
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


#include "pdfgen.h"
#include "data.h"

void PDFgen::Init () {

	box = 0;

	SetCreator (theDoc->document_creator.c_str());
	//cerr << "document_creator:: " << theDoc->document_creator << std::endl;

	// we need some defaults, or it might crash
        SetFont ("Arial", "B", 16);

	//OutFileName = fname;
}

PDFgen::~PDFgen () {

        Output (OutFileName.c_str(), 'F');
}


void PDFgen::Header () {

	//cdeb << "fpdf calls header..." << std::endl;

}

void PDFgen::Footer () {

	//cdeb << "fpdf calls footer..." << std::endl;
}

void PDFgen::Bookmark (char *text, int level, float y) {
	FPDF::Bookmark (text, level, y/10);
}

void PDFgen::Write (float h, std::string text) {
	FPDF::Write (h, text.c_str(), 0);
}

void PDFgen::SetFont (char const * afamily, char const * astyle, pdf_float_t size) {

	// adapt to autodoc sizes
	FPDF::SetFont (afamily, astyle, size/4.5);
	return;
}

ADRECT PDFgen::getImageRect (const char *filename) {
	ADRECT rect;

	struct st_image info;
	std::string f = theDoc->picpath (filename);

	rect.left = 0;
	rect.top = 0;
	rect.right = 0;
	rect.bottom = 0;

	try {
		_parsepng (info, f.c_str());
	}
	catch (std::string s) {
		cdeb << s << std::endl;
		return rect;
	}
	//cdeb << "_parsepng (" << f << "): w=" << info.w << ", h=" << info.h << std::endl;

	rect.right = /* 10 */ info.w;
	rect.bottom = /*10 */ info.h;
	return rect;
}

void PDFgen::DrawImage (const char *filename, ADCRect& rect) {

	float x, y, w, h;
	std::string f = theDoc->picpath (filename);

	x = rect.left / 10;
	y = rect.top / 10;
	w = (rect.right - rect.left)/10;
	h = (rect.bottom - rect.top)/10;

	//cdeb << "DrawImage ('" << f << "', " << x << ", " << y << ", " << w << ", " << h << ", 'PNG', 0);" << std::endl;
	std::cout << "Embedd: " << f << std::endl;
	try {
		Image(f.c_str(),x,y,w,h,"PNG",0);
	}
	catch (std::string s) {
		cdeb << s << std::endl;
	}

	return;
}

// prntext: Draw Text to PDF surface returning rectangle needed
//           this mimics winapi CDC prntext function.
//

// draw a box in autodoc coordinates

void PDFgen::DrawBox (ADCRect &rect, bool fill) {
	float x1, y1, x2, y2;
	float w, h;

	x1 = rect.left / 10;
	y1 = rect.top / 10;
	x2 = rect.right / 10;
	y2 = rect.bottom / 10;

	w = x2 - x1;
	h = y2 - y1;

	// move to starting point
	SetXY (x1, y1);

	Cell (w, h, NULL, "1", 1, 'L', fill, 0);
}

void PDFgen::DrawLine (ADCRect &rect) {
	float x1, y1, x2, y2;

	x1 = rect.left / 10;
	y1 = rect.top / 10;
	x2 = rect.right / 10;
	y2 = rect.bottom / 10;

	// move to starting point
	SetXY (x1, y1);

	Line (x1, y1, x2, y2);
}

// this is the interface function to autodoc
// autodoc uses 1/10 mm resolution, while fpdf uses 1 mm resolution
//

ADRECT PDFgen::em_drawtext(const char *str, ADCRect &rect, int opts) {

	//cdeb << "em_drawtext ('" << str << "', " << rect << ", " << opts << ");" << std::endl;

	float x1, y1, x2, y2;
	float x, y;
	float w, h;
	font_settings_st fs;
	int lines;

	//st_pagesize page;
	//FPDF::_getpagesize (page, e_A4);

	//cdeb << "setup A4 height=" << this->GetH() << ", width=" << this->GetW() << std::endl;

	x1 = rect.left / 10;
	y1 = rect.top / 10;
	x2 = rect.right / 10;
	y2 = rect.bottom / 10;

	//cdeb << "Normalized Rect: " << x1 << "/" << y1 << "   <==>   " << x2 << "/" << y2 << std::endl;

	// calculate only
	GetFontSettings (fs);
	h = fs.size / 1.95;

	w = x2 - x1;
	lines = CalcLines (w, str);

	y2 = y1 + (lines * h);
	//cdeb << "Needed Lines: " << lines << " fs.size=" << fs.size << "  Y2=" << y2 << std::endl;

	if (lines == 1) {

		// if more than 1 line we assume that we need the full width, otherwise return needed length
		w = GetStringWidth (str) + 2.5;
		if (opts & DT_RALIGN) x1 = x2 - w;
		else                  x2 = x1 + w;
		//cdeb << "w=" << w << ", x1=" << x1 << ", x2=" << x2 << std::endl;

	}

	rect.left = 10 * x1;
	rect.top = 10 * y1;
	rect.right = 10 * x2;
	rect.bottom = 10 * y2;

	if (opts & DT_CALCRECT) {

		//cdeb << "Calc  Rect: " << rect.left/10 << "/" << rect.top/10 << "  <==>   " << rect.right/10 << "/" << rect.bottom/10 << std::endl;
		return rect;
	}

	//cdeb << "Enter Rect, left=" << rect.left << ", right=" << rect.right << ", top=" << rect.top << ", bottom=" << rect.bottom << std::endl;


	// store current position
	x = GetX();
	y = GetY();

	//cdeb << "Starting at: (x/y):" << x << "/" << y << std::endl;

	// move to starting point
	SetXY (x1, y1);

	//cdeb << "Moved to: (x/y):" << x1 << "/" << y1 << std::endl;

	//cdeb << "Multicell (" << w << ", " << h << "..." << std::endl;

	char align;
	align = 'L';
	if (opts & DT_RALIGN) align = 'R';

	if (box) MultiCell (w, h, str, "1", align, false);
	else     MultiCell (w, h, str, "0", align, false);

	x = GetX();
	y = GetY();

	//cdeb << "After MultiCell at: (x/y):" << x << "/" << y << std::endl;

	//cdeb << "Leave Rect: " << rect.left/10 << "/" << rect.top/10 << "  <==>   " << rect.right/10 << "/" << rect.bottom/10 << std::endl;

	return rect;
}
