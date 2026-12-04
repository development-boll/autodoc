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

#ifndef __DFRAMES
#define __DFRAMES

//#include "frame.h"
#include "autodoc.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define DFOP_TEXT		0x01	
#define DFOP_TEXTRIGHT	0x11	// right adjusted text
#define DFOP_BITMAP		0x02   // from filename
#define DFOP_LINE		0x03
#define DFOP_BOX		0x04
#define DFOP_CBITMAP    0x05   // from CBitmap object
#define DFOP_FONT       0x06
#define DFOP_LABEL		0x07
#define DFOP_PBREAK		0x08   // unused
#define DFOP_WRITE		0x09
#define DFOP_WRITELN	0x0a
#define DFOP_TOC	0x0b

// internal structure for GDI display of data 
typedef struct SDFrame {
	short opcode;		// Operation Code
	short font;			// font index into external table
	long  page;			// Page in Document
	ADRECT  rect;			// relative rectangle occupied by struct
	char *pdata;        // Pointer to data, text or image 
} DFrame;

// contents data
typedef struct SContents {
	int level;			// level of title
	char *pdata;		// title ("introduction")
	long dframeId;		// link to data frame
} Contents;

// already defined on windows
#ifdef FW_NORMAL
#undef FW_NORMAL
#endif

#ifdef FW_BOLD
#undef FW_BOLD
#endif

#define FW_NORMAL 0
#define FW_BOLD   1

// fonts data
typedef struct SFonts {
	char name[256];
	int height;
	int weight;
} Fonts;


class CDataFrames  
{
public:
	CDataFrames();
	virtual ~CDataFrames();

	int add(short,short,long,ADRECT,char*,size_t=0);
	void setPos(long=0L);
	long getPos();
	void setPrintPos(long=0L);
	long getPrintPos();
	DFrame *get (long=-1L,int=0); 
//	long getTotalPages (void);  // return last page generated 

	// Contents list manipulation
	void setContPos (long=0L);
	Contents *getCont (long=-1L);

	//Fonts *getFont (short);
	void mvPages (long, long, long);
	int Section (long, int);
	long nextIndex(void);

 	void df_dump();	

	DFrame* m_Frames;
	long m_FrameCount;
	long m_TotalFrames;
	long m_pos;
	long m_printpos;

	// contents
	Contents *m_Contents;
	long m_ContentCount;
protected:
	long m_TotalContents;
	long m_contPos;

	int getIndexes (long page, long &, long &);
};

#endif
