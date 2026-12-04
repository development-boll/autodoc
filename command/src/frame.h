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


#ifndef __FRAME
#define __FRAME

#include <time.h>
#include "autodoc.h"
#include "data.h"
#include "pdfgen.h"

extern const int PageWidth;  // now in mm/A4 2490
extern const int PageHeight;  // now in mm/A4 3510
extern       int PageSeparator;
extern       int PageDisplayHeight;
extern       int PageDisplayWidth;
extern const int RectOffset;

#include "tcl.h"

// frame placement directions for "frame next"

#define FRD_VERT		0	// vertical
#define FRD_HORIZ		1	// horizontal
#define FRD_VERTREL		2	// vertical relativ (no reset to left edge)
#define	FRD_HORIZCOL	3	// horizontal column adjusted (tables)


class CFrame  
{
public:
	CFrame();
	virtual ~CFrame();

public:
	int maxpage;
	int page;	
	char *date_buf;
	char *time_buf;	

	int style_tabul;
	int debug;
	int framdir;   // frame direction
	int dumpsteps;

protected:
	ADCRect FrameStack[500];
	int clippos;  // this one is used for clippings (y-only)
	int fixpos;	  // this one is kept ob stack
	int varpos;	  // this one is temporary

	ADCRect hf_rect; // footer header bounding box

public:
	int m_iPrintHF;		// 0 not print, 3 print both (1,2 could be for separate handling)
	std::string footer[3];  // left, middle, right
	std::string header[3];  // left, middle, right

	std::string coverText;
	std::string coverTitle;
	int hidepasswords;
	int detailreport;

public:
	int thisPage (PDFgen *pDC);
	void add (ADCRect cr);	
	void replace (ADCRect cr);
	void del (void);
	void push (void);
	void pop (void);
	void reset (void);
	void clean (void);
	ADCRect get (void);
	ADCRect get_modified (int, int, char *argv[]);
	ADCRect get_modified (char *, char *, char *, char *);
	ADCRect get_modified (int, int, int);
	ADCRect get_fix (void);
	ADCRect get_clip (void);
	void mk_union (void);
	void set_clip (void);
	ADCRect get_next (ADCRect);
	void linkvar (Tcl_Interp *);
	void setpage (PDFgen *pDC, Tcl_Interp *, ADCRect &);
	void newpage (PDFgen *pDC, Tcl_Interp *interp);
	void PrintHeader (PDFgen *pDC, Tcl_Interp *interp);
	void PrintFooter (PDFgen *pDC, Tcl_Interp *interp);
	void SetFooter (char *, char *, char *);
	void SetHeader (char *, char *, char *);
	void SetCover (char *, char *);
	int set_framedir (int dir);
	void set_hfrect (void);
	void cond_break (PDFgen *pDC, Tcl_Interp *, int);
	char *dump(const char *str="");

/*
	// justify stuff
	UINT GetCharDesignWidths (HDC hdc, UINT uFirst, UINT uLast, int * piWidths);
	void GetScaledWidths (HDC hdc, double * pdWidths);
	double GetTextExtentFloat (double * pdWidths, PTSTR psText, int iCount);
	void Justify (HDC hdc, PTSTR pText, ADRECT * prc, int iAlign);
*/
};

// static again 
extern CFrame fs;

#endif //__FRAME
