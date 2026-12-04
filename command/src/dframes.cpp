/*********************************************
 *                                           *
 * autodocLX                                 *
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * Dataframes                                *
 *                                           *
 * Intermediate code                         *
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


#include "autodoc.h"
#include "dframes.h"
#include "frame.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CDataFrames::CDataFrames()
{
	if ((m_Frames = (DFrame*)malloc(1000 * sizeof(DFrame))) == NULL)
		std::cerr << "Can't allocate memory for frames" << std::endl;

	memset(m_Frames,0,1000*sizeof(DFrame));
	m_FrameCount = 0;
	m_TotalFrames = 1000;

	if ((m_Contents = (Contents*)malloc (100 * sizeof(Contents))) == NULL)
		std::cerr << "Can't allocate memory for contents" << std::endl;

	memset(m_Contents,0,100*sizeof(Contents));
	m_ContentCount = 0;
	m_TotalContents = 100;
}

CDataFrames::~CDataFrames()
{
	int i;

	for (i=0; i < m_FrameCount; i++) {

		switch (m_Frames[i].opcode) {
		case DFOP_CBITMAP:
			// Bitmap löschen
			if (m_Frames[i].pdata != NULL) {
				//delete (CBitmap *) m_Frames[i].pdata;
				m_Frames[i].pdata = NULL;
			}
			break;
		default:
			if (m_Frames[i].pdata != NULL) {
				free (m_Frames[i].pdata);
				m_Frames[i].pdata = NULL;
			}
		}
	}
	free(m_Frames);

	for (i=0; i < m_ContentCount; i++) {
		if (m_Contents[i].pdata != NULL) {
			free (m_Contents[i].pdata);
			m_Contents[i].pdata = NULL;
		}
	}
	free(m_Contents);

//	free(m_Fonts);
}

void CDataFrames::df_dump () {

	int i;

	for (i=0; i < m_FrameCount; i++) {

		DFrame *p = &m_Frames[i];

		printf ("%-6d %-4d %2d %06ld %s\n", i, p->opcode, p->font, p->page, p->pdata?p->pdata:(char *)"(NULL)");
	}
}


// ADD a dataframe onto df stack (outside called as "gencode")
//
// opcode: (see above list)
// font: 0 = normal (!) , 1 = header
// rect: rectangle view
// pdata: depend (DFOP_FONT: fontstruct)
// size: size of opaque data Pdata
//
int CDataFrames::add(short opcode,short font,long page,ADRECT rect,char* pdata, size_t size) {

	//if (pdata) cdeb << "add_frame; opcode=" << opcode << "; pdata=" << pdata << std::endl;
	//else cdeb << "add_frame; opcode=" << opcode << "; pdata=(NULL)" << std::endl;

	// realloc memory if list is full
	if (m_FrameCount >= m_TotalFrames) {
		if ((m_Frames = (DFrame*)realloc(m_Frames, (m_TotalFrames+1000) * sizeof(DFrame))) == NULL) {
			std::cerr << "Can't reallocate memory for frames" << std::endl;
			return 0;
		}
		memset (&m_Frames[m_TotalFrames], 0, 1000*sizeof(DFrame));
		m_TotalFrames += 1000;
	}

	m_Frames[m_FrameCount].opcode = opcode;

	m_Frames[m_FrameCount].font = font;

	// check boundaries (font 2 used in HTML processing)
	// not for label, we use font member als level
	if (opcode != DFOP_LABEL) if (font < 0 || font > 2) m_Frames[m_FrameCount].font = 0;

	/***
	if (font > 0) m_Frames[m_FrameCount].font = font;
	else          m_Frames[m_FrameCount].font = m_FontCount - 1;
	****/

	m_Frames[m_FrameCount].page = page;
	m_Frames[m_FrameCount].rect = rect;

	// object pointer alredy given as data-pointer
	// no allocation needed
	//
	if (opcode == DFOP_CBITMAP) {
		m_Frames[m_FrameCount].pdata = pdata;
	}
	else if (pdata) {

		size_t memsize;

		if (size > 0) memsize = size;
		else memsize = strlen(pdata)+1;

		if ((m_Frames[m_FrameCount].pdata = (char*)malloc(memsize)) == NULL) {
			std::cerr << "Can't allocate memory for frames->pdata" << std::endl;
			return 0;
		}
		memset(m_Frames[m_FrameCount].pdata,0,memsize);
		memcpy(m_Frames[m_FrameCount].pdata,pdata,memsize);
	}


	// create contents entry for all labels
	if (opcode == DFOP_LABEL) {

		// realloc memory if list is full
		if (m_ContentCount >= m_TotalContents) {
			if ((m_Contents = (Contents*)realloc(m_Contents, (m_TotalContents+100) * sizeof(Contents))) == NULL) {
				std::cerr << "Can't reallocate memory for contents" << std::endl;
				return 0;
			}
			memset (&m_Contents[m_TotalContents], 0, 100*sizeof(Contents));
			m_TotalContents += 100;
		}

		// WATCH THIS
		m_Contents[m_ContentCount].level = font;
		// LINK TO LABEL
		m_Contents[m_ContentCount].dframeId = m_FrameCount;

		if (pdata) {

			if ((m_Contents[m_ContentCount].pdata = (char*)malloc(strlen(pdata)+1)) == NULL) {
				std::cerr << "Can't allocate memory for contents->pdata" << std::endl;
				return 0;
			}
			memcpy(m_Contents[m_ContentCount].pdata,pdata,strlen(pdata)+1);
		}
		m_ContentCount++;
	}

	m_FrameCount++;
	return m_FrameCount;
}

void CDataFrames::setPos (long pos) {
	m_pos = pos;
}

long CDataFrames::getPos() {
	return m_pos;
}

void CDataFrames::setPrintPos (long pos) {
	m_printpos = pos;
}

long CDataFrames::getPrintPos() {
	return m_printpos;
}

// ATTENTION: printing and non printing OnDraw call this
// function at the same time, so we need two positions
DFrame *CDataFrames::get (long pos, int isPrinting) {

	// take current
	if (isPrinting) {
		if (pos < 0) pos = m_printpos++;
		else         m_printpos = pos + 1;
		if (pos < 0 || pos >= m_FrameCount) return NULL;
	} else {
		if (pos < 0) pos = m_pos++;
		else         m_pos = pos + 1;
		if (pos < 0 || pos >= m_FrameCount) return NULL;
	}
	return &m_Frames[pos];
}

void CDataFrames::setContPos (long pos) {
	m_contPos = pos;
}

Contents *CDataFrames::getCont (long pos) {

	// take current
	if (pos < 0) pos = m_contPos++;
	else         m_contPos = pos + 1;

	if (pos < 0 || pos >= m_ContentCount) return NULL;

	return &m_Contents[pos];
}

#if 0
long CDataFrames::getTotalPages (void) {


	return fs.maxpage;

	/*
	int last_index;

	last_index = m_FrameCount -1;

	if (m_Frames == NULL || last_index < 0) return 0;  // no frames

	// return page of last frame
	// what is the last page ?? starting at 0 we add one.
	return m_Frames[last_index].page+1;*/
}
#endif



long CDataFrames::nextIndex () {

	return m_FrameCount;
}

int CDataFrames::getIndexes (long page, long &frame1, long &frame2) {

	long l;

	frame1 = frame2 = -1L;

	for (l=0; l < m_FrameCount; l++) {

		if (page == m_Frames[l].page) {

			if (frame1 == -1L) frame1 = l;
			frame2 = l;
		}
	}

	if (frame1 == -1L) return 0;

	// found
	return 1;

}

// mv dataframes !pagewise!.
// move range from RangeStart-RangeEnd to NewPos and fixup the
// code.
//
// In autodoc LX the page number does not really matter, what we need
// is to re-arragne the entries.
//
void CDataFrames::mvPages (long RangeStart, long RangeEnd, long NewPos) {

	long from1, from2, end1, end2, new1, new2;
	int i1, i2, i3;
//	DFrame *framep;


	// create new frame.buffer

	DFrame *new_frames = (DFrame *)malloc (m_TotalFrames*sizeof(DFrame));
	if (new_frames == NULL) {
		std::cerr << "Panic in mvpages, cannot allocate memory for " << m_TotalFrames << " new frames" << std::endl;
		return;
	}
	memset (new_frames, 0, m_TotalFrames*sizeof(DFrame));   // clear all values

	int idx_old, idx_new, idx_rag;

	// get index values for selected pages
	i1 = getIndexes (RangeStart, from1, from2);
	i2 = getIndexes (RangeEnd, end1, end2);
	i3 = getIndexes (NewPos, new1, new2);

	// THIS WORKS ONLY FOR MOVING A RANGE OF PAGES UPWARDS
	// MOVING DOWNWARDS IS NOT YET IMPLEMENTED

	// pages valid?
	if (i1 == 0 || i2 == 0 || i3 == 0) return;

	// part 1 - copy all frames before new page insert
	//
	for (idx_new = 0, idx_old=0; idx_new < new1; idx_new++) new_frames[idx_new] = m_Frames[idx_old++];

	// part 2 - add all frames to insert

	for (idx_rag = from1; idx_rag <= end2; idx_rag++) new_frames[idx_new++] = m_Frames[idx_rag];

	// part 3 - rest of data

	for (; idx_new < m_FrameCount; idx_new++) new_frames[idx_new] = m_Frames[idx_old++];

	// re-number all pages (for beeing compliant with another call)
	int page;
	for (idx_new=0, page=0; idx_new < m_FrameCount; idx_new++) {

		if (new_frames[idx_new].opcode == DFOP_PBREAK) page++;
		new_frames[idx_new].page = page;
	}

	// now swap data
	DFrame *tmp = m_Frames;
	m_Frames = new_frames;
	free (tmp);

	return;


#if 0
	// allocate temp buffer for moving range
	int frames = end2 - from1 + 1;
	int pages  = RangeEnd - RangeStart + 1;

	if (frames <= 0) return; // what ever happened

	// fixup page counter
	long l;
	long page;

	for (l=0L; l < m_FrameCount; l++) {

		page = m_Frames[l].page;

		if (from1 > new1) {
			// move up
			if (l > end2) break;
			if (l < new1) continue;
			if (l < from1) {
				m_Frames[l].page += pages;
			}
			else {
				m_Frames[l].page -= (RangeStart-NewPos);
			}
		}
		else {
			// move down
			if (page > (NewPos+pages-1)) break;
			if (page < RangeStart) continue;
			if (l <= end2) {
				m_Frames[l].page += (NewPos-RangeStart);
			}
			else {
				m_Frames[l].page -= pages;
			}
		}
	}
#endif

#if 0  /* cronological */ // gefährlich, does not work

	if ((framep = (DFrame*)malloc(frames * sizeof(DFrame))) == NULL) {
		AfxMessageBox("Can't reallocate memory for frames");
		return;
	}
	memset (framep, 0, frames*sizeof(DFrame));

	// copy moving range to temp buffer
	memmove (framep, &m_Frames[from1], frames*sizeof (DFrame));

	// move arounding frames too
	if (from1 > new1) {
		// source below destination
		memmove (&m_Frames[new1+frames], &m_Frames[new1], (from1-new1)*sizeof(DFrame));
	}
	else {
		// destination below source
		memmove (&m_Frames[from1], &m_Frames[from1+frames], (new1-from1)*sizeof(DFrame));
	}

	// copy back from temp space
	memmove (&m_Frames[new1], framep, frames*sizeof(DFrame));
	free (framep); framep = NULL;
#endif

}

int CDataFrames::Section (long spos, int kill_always) {

	// check that everything between spos
	// and current stack end is on the
	// same page.
	// I.e. not on two different pages.

	long thispos = m_FrameCount - 1;

	// sanity checks
	if (spos < 0) spos = 0;
	if (thispos < 0) thispos = 0;

	if (m_FrameCount <= 0) return 0;

	if (spos > thispos) return 0; // hulla hey we're going backwards!

	int page1, page2;
	if (spos > 0) page1 = m_Frames[spos-1].page;
	else		  page1 = m_Frames[spos].page;
	page2 = m_Frames[thispos].page;

	/*
	if (page1 == 7) {
		page1 = 7;
	}
	if (m_Frames[spos+1].pdata  && !strncmp ("4. Virtual Private Networking", m_Frames[spos+1].pdata, 1)) {
		int zz;
		zz = 9;
	}

	*/

	// we do it only if page2 == (page1+1)
	if ((kill_always == 0) && (page2 != (page1+1))) return 0;

	/************* YES WE DO IT ***********************/

	// now since we have decided, that we should
	// chnage the page, simply remove anything
	// since start of the section and let the
	// tcl code re-do everthing since then.

	// remove all labels created in this section
	// that will be abandoned.

	int i;

	for (i=m_ContentCount-1; i >= 0; i--) {

		if (m_Contents[i].dframeId >= spos) {

			// free unused space
			if (m_Contents[i].pdata != NULL) {
				free (m_Contents[i].pdata);
				m_Contents[i].pdata = NULL;
			}
			// truncate list as soon as we refer
			// into abandoned aera.
			m_ContentCount = i;
		}
	}

	// free unused space
	for (i=spos; i < m_FrameCount; i++) {
		switch (m_Frames[i].opcode) {
		case DFOP_CBITMAP:
			// Bitmap löschen
			if (m_Frames[i].pdata != NULL) {
				//delete (CBitmap *) m_Frames[i].pdata;
				m_Frames[i].pdata = NULL;
			}
			break;
		default:
			if (m_Frames[i].pdata != NULL) {
				free (m_Frames[i].pdata);
				m_Frames[i].pdata = NULL;
			}
		}
	}

	// simply reset to old position
	m_FrameCount = spos;

	// we go back on page because we deleted the
	// frames on that page anyway.

	if (fs.page) fs.page--;

	// the next step is to insert a page break.
	// we leave that to the interpreter for
	// three reasons: 1. we dont need interp and
	// pDC here, 2. could imagine a tcl function
	// doing something here, 3. its simpler.

	return 1;  // yes we did it!

}
