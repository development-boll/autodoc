/*********************************************
 *                                           *
 * autodocLX                                 * 
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * screen frames, rectangle stack            *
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


#include "frame.h"


// must be global for callback's to acess
CFrame fs;	// framestack

// Manifest
const int PageWidth  = 2100;  // now in mm/A4 
const int PageHeight = 2970;  // now in mm/A4
      int PageSeparator = 20;
      int PageDisplayHeight = (PageHeight+PageSeparator);
	  int PageDisplayWidth = (PageWidth+PageSeparator+(PageSeparator/3));
const int RectOffset = 70;	  // ~1/10mm enlarge font boxes


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFrame::CFrame()
{
	clippos = 0;
	fixpos = 0;
	varpos = 0;
	page = 0;
	maxpage = 0;

	style_tabul = 0;
	debug = 0;
	hidepasswords = 0;
	detailreport = 1;

	time_t t = time(NULL);
	date_buf = (char *)calloc (128, 1);
	time_buf = (char *)calloc (128, 1);
	strftime (date_buf, 128, "%m/%d/%y", localtime(&t));
	strftime (time_buf, 128, "%H:%M:%S", localtime(&t));

	//(void)_strdate (date_buf);
	//(void)_strtime (time_buf);

	m_iPrintHF = 3;

	// looks bad if empty
	coverTitle = "Firewall Configuration Report";
	//coverText = "";

	set_framedir(FRD_VERT); // vertical alignement

	// add physical frame
	add (ADCRect(0,0,PageWidth,PageHeight));
	push();

}

CFrame::~CFrame()
{
	free(date_buf);
	free(time_buf);
}

int CFrame::thisPage(PDFgen *pDC) {

	return page;
}

void CFrame::linkvar (Tcl_Interp *interp) {

	// this is one-way. 
	// we read the settings and export them to TCL, but currently
	// we do not take the TCL value back to the Settings.
	// we could easily do this by catching the TCL change event
	// on this variable, but do we need this?

	//hidepasswords = 0; //theDoc->HidePasswords;
	//detailreport = 1; //theDoc->DetailReport;

	// Link Variables to TCL

	Tcl_LinkVar (interp, "page",        (char *)&page,        TCL_LINK_INT);
	Tcl_LinkVar (interp, "maxpage",     (char *)&maxpage,     TCL_LINK_INT);
	Tcl_LinkVar (interp, "date",        (char *)&date_buf,    TCL_LINK_STRING);
	Tcl_LinkVar (interp, "time",        (char *)&time_buf,    TCL_LINK_STRING);
	Tcl_LinkVar (interp, "style_tabul", (char *)&style_tabul, TCL_LINK_INT); 
	Tcl_LinkVar (interp, "frame_debug", (char *)&debug,		  TCL_LINK_INT); 
	Tcl_LinkVar (interp, "hidepasswords",(char *)&hidepasswords,TCL_LINK_INT); 
	Tcl_LinkVar (interp, "details",     (char *)&detailreport,TCL_LINK_INT); 
	
	Tcl_LinkVar (interp, "printhf",		(char *)&m_iPrintHF,  TCL_LINK_INT); 
	Tcl_LinkVar (interp, "dumpsteps",	(char *)&dumpsteps,  TCL_LINK_INT); 


	// this must be done always!! even if the string is empty we need the TCL var
	Tcl_SetVar (interp, "coverText", (char *)fs.coverText.c_str(),   TCL_GLOBAL_ONLY);
	Tcl_SetVar (interp, "coverTitle", (char *)fs.coverTitle.c_str(), TCL_GLOBAL_ONLY);
}

void CFrame::add (ADCRect cr) {

	FrameStack[varpos++] = cr;
	//dump ("add");
	return;
}

void CFrame::replace (ADCRect cr) {
	int pos;

	pos = varpos;
	if (pos > 0) pos--;

	FrameStack[pos] = cr;
	//dump ("replace");
	return;
}


void CFrame::del () {
	if (varpos > fixpos) varpos--;
	//dump ("del");
	return;
}

void CFrame::clean () {

	clippos = varpos = fixpos = 1;
	//dump ("clean");
}

void CFrame::reset () {
	varpos = fixpos;

	//dump ("reset");

	return;
}

void CFrame::push () {
	fixpos++;
	//dump ("push");
	return;
}

void CFrame::pop () {
	if (fixpos) fixpos--;
	//dump ("pop");
	return;
}

ADCRect CFrame::get () {
	int pos;
	pos = varpos;
	if (pos > 0) pos--;
	 
	return FrameStack[pos];
	
}

ADCRect CFrame::get_fix () {
	int pos;
	pos = fixpos;
	if (pos > 0) pos--;
	 
	return FrameStack[pos];
	
}

ADCRect CFrame::get_clip () {
	int pos;
	pos = clippos;
	if (pos > 0) pos--;
	 
	return FrameStack[pos];
	
}

// rlease top element in favor of a union
// created one below.
// (table processing)

// THIS union is SPECIAL!!
//
// we use e(fixpos)=(e(varpos)|=e(fixpos)) !!!
//

void CFrame::mk_union () {
	int pos1, pos2;
	pos1 = varpos;

	pos2 = fixpos;
	if (pos2) pos2--;

	//if (pos2==3&&varpos==7) {
	//	pos2=3;
	//}

	if (pos1 > 0) pos1--;
	if (pos1 > 0) {
	
		//	pos2 = pos1-1;

		// windows ignores rect with no height or width in union 
//		ASSERT (FrameStack[pos1].TopLeft().y != FrameStack[pos1].BottomRight().y);
//		ASSERT (FrameStack[pos1].TopLeft().x != FrameStack[pos1].BottomRight().x);
	//	ASSERT (FrameStack[pos2].TopLeft().y != FrameStack[pos2].BottomRight().y);
	//	ASSERT (FrameStack[pos2].TopLeft().x != FrameStack[pos2].BottomRight().x);

		FrameStack[pos2] |= FrameStack[pos1];
		varpos--;
	}
	//TRACE ("union: (%d)=(%d)|(%d) varpos=%d\n", pos2, pos1, pos2, varpos); 
	//dump ("mk_union");
	return;	
}

void CFrame::set_clip () {

	clippos = fixpos;
	//dump ("set_clip");
}

void CFrame::cond_break(PDFgen *pDC, Tcl_Interp *interp, int yspace) {
	
	ADCRect rect;

	// confitional break if less than yspace
	// fits on current page
	rect = get ();

	if (rect.Height() < yspace) {
		newpage(pDC, interp);
	}

	return;
}

void CFrame::PrintFooter (PDFgen *pDC, Tcl_Interp *interp) {
	
	extern void hf_print (PDFgen *, std::string, int, ADCRect);

	int i;

	for (i=0; i < 3; i++) {
		char buf[1024];
		
		snprintf (buf, sizeof(buf), "set __foot(%d) \"%s\"", i, footer[i].c_str());
		(void)Tcl_GlobalEval (interp, buf);
	
		if (*interp->result) hf_print (pDC, interp->result, i+3, hf_rect);
	}
	return;
}

void CFrame::PrintHeader (PDFgen *pDC, Tcl_Interp *interp) {
	extern void hf_print (PDFgen *, std::string, int, ADCRect);
	int i;
	
	// check for footer processing
	for (i=0; i < 3; i++) {
		char buf[1024];
		
		snprintf (buf, sizeof(buf), "set __head(%d) \"%s\"", i, header[i].c_str());
		(void)Tcl_GlobalEval (interp, buf);

		if (*interp->result) hf_print (pDC, interp->result, i, hf_rect);
	}

	return;
}

void CFrame::newpage (PDFgen *pDC, Tcl_Interp *interp) {

	page++;
	if (maxpage < page) maxpage = page;
	reset ();
	
	// add new free frame to page brakes.
	ADCRect rect;
	//rect.SetRectEmpty ();

// HUA!!!
//	framdir = FRD_VERTREL;

	rect = get_clip();
	rect.SetRect (rect.TopLeft().x, rect.TopLeft().y,
		rect.TopLeft().x,rect.TopLeft().y);
	
	add (rect);

	rect = get_next(rect);
	add (rect);
	
	// create page break on PDFgen
	theDoc->gencode (DFOP_PBREAK, 0, page, rect,  NULL, 0);

	// check for footer processing
	if (m_iPrintHF) {
		PrintHeader (pDC, interp); 
		PrintFooter (pDC, interp);
	}

	//dump ("newpage");
	return;
}

void CFrame::set_hfrect () {
	hf_rect = get_fix ();
}

int CFrame::set_framedir(int dir) {
	int i = framdir;

	framdir = dir;

	return i; // return old value
}

// set dumpcount to 0 before dump
char *CFrame::dump (const char *str) {

	char buf[128];

	// this is a TCL var!!!
	if (dumpsteps > 0) {
		cdeb << "ACTION: " << str << "   clip: " << clippos << ", fix: " << fixpos << ", var: " << varpos << std::endl;
		
		for (int i=0; i < varpos; i++) {

			if (i==fixpos) {
				cdeb << "----------------------------------------- " << str << std::endl;
			}

			snprintf(buf, sizeof(buf), "%04d/%04d   <=>   %04d/%04d", 
				FrameStack[i].TopLeft().x, FrameStack[i].TopLeft().y, FrameStack[i].BottomRight().x, FrameStack[i].BottomRight().y);

			cdeb << buf;
			if (i == (clippos-1)) cdeb << " C";
			cdeb << std::endl;
			
/**
			snprintf(buf,sizeof(buf),"%d/%d",FrameStack[i].TopLeft().x,
					FrameStack[i].TopLeft().y);
			if (strlen(buf) < 4) {
				//TRACE("%d\t=\t%d/%d\t\t\t%d/%d",
					i,	FrameStack[i].TopLeft().x,
						FrameStack[i].TopLeft().y,
						FrameStack[i].BottomRight().x,
						FrameStack[i].BottomRight().y);
			} else if (strlen(buf) < 8) {
				//TRACE("%d\t=\t%d/%d\t\t%d/%d",
					i,	FrameStack[i].TopLeft().x,
						FrameStack[i].TopLeft().y,
						FrameStack[i].BottomRight().x,
						FrameStack[i].BottomRight().y);
			} else {
				//TRACE("%d\t=\t%d/%d\t%d/%d",
					i,	FrameStack[i].TopLeft().x,
						FrameStack[i].TopLeft().y,
						FrameStack[i].BottomRight().x,
						FrameStack[i].BottomRight().y);

			}
			if (i == (clippos-1)) //TRACE(" C\n");
			else                  //TRACE("\n");
**/
		}
		//TRACE("\n");
		dumpsteps--;
	}
	return (char *)"";
}

void CFrame::setpage (PDFgen *pDC, Tcl_Interp *ip, ADCRect& pr) {

	ADCRect rect;
	int x1, y1, x2, y2;

	x1 = pr.TopLeft().x;
	y1 = pr.TopLeft().y;
	x2 = pr.BottomRight().x;
	y2 = pr.BottomRight().y;

	rect = get_clip();

	if (y2 > rect.BottomRight().y) {

		newpage (pDC, ip);

		pr.SetRect (pr.TopLeft().x, rect.TopLeft().y,
				pr.BottomRight().x, rect.TopLeft().y + pr.Height());
	}
}

// get_next(): claculate next frame on same page.
// use upper left x-coordinate from last fix-frame
//
ADCRect CFrame::get_next (ADCRect rec1) {

	ADCRect rect, r_clip;

	r_clip = get_clip();


	switch (framdir) {

	case FRD_VERTREL:

		// vertrel: vertical relative
		// vertical alignement but x-ccordinate is
		// relative to last frame	
		rect.SetRect (rec1.TopLeft().x, rec1.BottomRight().y, 
			r_clip.BottomRight().x, r_clip.BottomRight().y);
		break;

	case FRD_HORIZ:
	case FRD_HORIZCOL:
		// horizontal modes

		rect.SetRect (rec1.BottomRight().x, rec1.TopLeft().y, 
			r_clip.BottomRight().x, r_clip.BottomRight().y);
		break;
	
	case FRD_VERT:
	default:

		int x1, x2, y1, y2;

		x1 = r_clip.TopLeft().x;
		y1 = rec1.BottomRight().y;
		x2 = r_clip.BottomRight().x;
		y2 = r_clip.BottomRight().y;

		if (y1 > r_clip.BottomRight().y) y1 = r_clip.BottomRight().y;
		
		rect.SetRect (x1,y1,x2,y2);
	}

	return rect;
}

// let cmd modify the current rect
// return new modified rect
// without modification return same as get().
// values are in argv[] array starting with argc_offset
ADCRect CFrame::get_modified (int argc_offset, int argc, char *argv[]) {

	char *sxy[] = { (char *)"*", (char *)"*", (char *)"*", (char *)"*" };
	int i;
	int pos;

	pos = argc_offset;
	for (i=0; i < 4; i++) {
		if (argc > pos) sxy[i] = argv[pos];
		pos++;
	}
	return get_modified (sxy[0], sxy[1], sxy[2], sxy[3]);
}

ADCRect CFrame::get_modified (int xpos, int ypos, int width) {

	char sx1[32], sy1[32], sx2[32];
	
	snprintf (sx1, sizeof(sx1), "%d", xpos);
	snprintf (sy1, sizeof(sy1), "%d", ypos);
	snprintf (sx2, sizeof(sx2), "%d", xpos+width);

	return CFrame::get_modified (sx1, sy1, sx2, (char *)"*");
}

int add_modified (char *patt, int i1, int i2) {

	int res;
	char *pc;

	pc = patt;

	res = i1;
	if (*pc == '*') { 
		res = i1;
		pc++;
	}
	if (*pc == '%') {
		res = i2;
		pc++;
	}
	if (!*pc) return res;

	if ((*pc == '-') || (*pc == '+')) {
		res += atoi(pc);
	}
	else {
		res = atoi (pc);
	}
	return res;
}

ADCRect CFrame::get_modified (char *sx1, char *sy1, char *sx2, char *sy2) {

	ADCRect rect;
	int x1, y1, x2, y2;

	rect = get();

	x1 = add_modified (sx1, rect.TopLeft().x, rect.BottomRight().x);
	y1 = add_modified (sy1, rect.TopLeft().y, rect.BottomRight().y);
	x2 = add_modified (sx2, rect.BottomRight().x, rect.TopLeft().x);
	y2 = add_modified (sy2, rect.BottomRight().y, rect.TopLeft().y);


	rect.SetRect (x1,y1,x2,y2);

	return rect;
}

// to update header, footer and cover call
//		SetHeader()
//		SetFooter()
//		SetCover()
//		linkvar()

void CFrame::SetFooter (char *left, char *middle, char *right) {

	if (left)	footer[0] = left;
	if (middle)	footer[1] = middle;
	if (right)	footer[2] = right;
}

void CFrame::SetHeader (char *left, char *middle, char *right) {

	if (left)	header[0] = left;
	if (middle)	header[1] = middle;
	if (right)	header[2] = right;
}

void CFrame::SetCover (char *title, char *ctext) {

	if (title && *title)	coverTitle = title;
	if (ctext && *ctext)	coverText  = ctext;

	// update TCL
	Tcl_SetVar (theDoc->interp, "coverText", (char *)fs.coverText.c_str(),   TCL_GLOBAL_ONLY);
	Tcl_SetVar (theDoc->interp, "coverTitle", (char *)fs.coverTitle.c_str(), TCL_GLOBAL_ONLY);
}
