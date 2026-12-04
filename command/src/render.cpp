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


#include "render.h"


// dump_dframes (): dump out all data-frames

void dump_dframes (CDataFrames *df) {

	std::cerr << "DUMP Data-Frames" << std::endl;

	int i;

	printf ("%-6s %-4s %2s %-6s %s\n", "cnt", "code", "fo", "page", "data");

	for (i=0; i < df->m_FrameCount; i++) {

		DFrame *p = &df->m_Frames[i];

		ADCRect cr = p->rect;

		printf ("%-6d %-4d %2d %06ld %s\n", i, p->opcode, p->font, p->page, p->pdata?p->pdata:(char *)"(NULL)");
	}
}


// pdf_coding (): generate PDF code from dfs output
//
void pdf_coding (CDataFrames *df, PDFgen *pdf, char *outfile) {

	cdeb << "PDF_CODING:" << outfile << ", FRAMES#=" << df->m_FrameCount << std::endl;

	pdf->SetMargins (0,0,0); // done by autodoc itself
	pdf->AddPage ();
	pdf->SetAutoPageBreak (false, 0);
       	pdf->SetFont ("Arial", "B", 50);

	int i;
	Fonts *f;

	pdf->Bookmark ((char *)"Document", 0, 0);  // PDF needs 0...n


	for (i=0; i < df->m_FrameCount; i++) {

		DFrame *p = &df->m_Frames[i];

		ADCRect cr = p->rect;
		//cdeb << "Frame " << i << "=  " << p->opcode << ": " <<  std::endl;

		switch (p->opcode) {
		case DFOP_FONT:
			f = (Fonts *)p->pdata;
			//cdeb << "Font Selection: " << f->name << ", Size=" << f->height << std::endl;
			if (f->weight) pdf->SetFont (f->name, "B", f->height);
			else           pdf->SetFont (f->name, "", f->height);
			break;
		case DFOP_TEXT:
			//cdeb << "Text: '" << (char *)p->pdata << "'" << std::endl;
			pdf->em_drawtext ((char *)p->pdata, cr, 0);
			break;
		case DFOP_TEXTRIGHT:
			//cdeb << "TexR: '" << (char *)p->pdata << "'" << std::endl;
			pdf->em_drawtext ((char *)p->pdata, cr, DT_RALIGN);
			break;
       	case DFOP_WRITE:	// unformatted simple text
			//cdeb << "WRIT: '" << (char *)p->pdata << "'" << std::endl;
			std::cerr << p->pdata;
            break;
        case DFOP_WRITELN:
			//cdeb << "WRLN: '" << (char *)p->pdata << "'" << std::endl;
			std::cerr << p->pdata << std::endl;
            break;
		case DFOP_BITMAP:
			//cdeb << "BITM: " << std::endl;
			pdf->DrawImage ((const char *)p->pdata, cr);
			break;
		case DFOP_CBITMAP:
			break;
		case DFOP_LINE:
			//cdeb << "LINE: " << std::endl;
			pdf->DrawBox (cr, true);
			break;
		case DFOP_BOX:
			//cdeb << "BOX : " << std::endl;
			pdf->DrawBox (cr, false);
			break;
		case DFOP_LABEL:   // tb 210925
			//cdeb << "BOOKMARK" << std::endl;
			// this is a label from outlines processing (Inhaltsverzeichnis)
			// dframes.add will also dd a Contents record which is used by gentoc()
			// we dont need that we have all needed informations here
			// dframes.add used the => font parameter to store the level
			//if (start_bookmarks) pdf->Bookmark ((char *)"Contents", 0);
			//fprintf (stderr, "==> %s: %d\n", p->pdata, cr.top);
			pdf->Bookmark (p->pdata, p->font-1, cr.top);  // PDF needs 0...n
			break;
		case DFOP_PBREAK:
			//cdeb << "BREAK: " << std::endl;
			pdf->AddPage();
			break;
		case DFOP_TOC:
			//cdeb << "TOC : '" << std::endl;

			pdf->Bookmark ((char *)"Table of Contents", 0, cr.top);

			ADCRect rect, cr;
			rect.left = 300;
			rect.top  = 400;
			rect.right = 1800;
			rect.bottom = 2000;

			pdf->SetFont ("Arial", "", 60);
			cr = rect;
			int l1 = pdf->AddLink ();
			pdf->em_drawtext ((char *)"Table of Contents", cr, 0);
			rect.top += 120;

			int x1, x2, y, y4;
			int i2, size;
			for (i2=0; i2 < df->m_ContentCount; i2++) {

				Contents *p = &df->m_Contents[i2];

				if (p->level == 1) rect.top += 30;
				size = 60 - 5 * p->level;
				pdf->SetFont ("Arial", "", size);
				char buf[200];
				int page = df->m_Frames[p->dframeId].page;
				snprintf(buf, sizeof(buf), "%d", page);
				cr = rect;
//				cr.left += (20*p->level);
				pdf->em_drawtext ((char *)p->pdata, cr, 0);
				x1 = cr.right;
				cr = rect;
//				cr.left += (20*p->level);
				pdf->em_drawtext ((char *)buf, cr, DT_RALIGN);
				x2 = cr.left;
				y = cr.bottom - cr.top;
				y4 = y/2;
				cr = rect;
				cr.top += y4;
				cr.bottom = cr.top;
				cr.left = x1;
				cr.right = x2;
				pdf->SetDash (0.2, 1.5);
			//	pdf->DrawBox (cr, true);
				pdf->DrawLine (cr);
				rect.top += 65; // (int)(1.4 * (100-y));
				//rect.bottom += 200;
				if (rect.top > 2600) {
					rect.left = 300;
					rect.top  = 400;
					rect.right = 1800;
					rect.bottom = 2000;
					pdf->AddPage();
					pdf->SetFont ("Arial", "", 60);
					cr = rect;
					pdf->em_drawtext ((char *)"Table of Contents", cr, 0);
					rect.top += 120;
				}
			}
			pdf->SetLink (l1);
			pdf->AddPage();
			break;
		}

		//printf ("%-6d %-4d %2d %06ld %s\n", i, p->opcode, p->font, p->page, p->pdata?p->pdata:(char *)"(NULL)");
	}

	pdf->Output (outfile, 'F');
}

// text_coding (): generate text (html, xml etc.) code from dfs output
//
void text_coding (CDataFrames *df, char *outfile) {

	int i;
	std::ofstream out;

	out.open (outfile);
	if (!out.is_open()) {
		std::cerr << "cannot open " << outfile << " for writing, abort." << std::endl;
		exit (1);
	}

	for (i=0; i < df->m_FrameCount; i++) {

		DFrame *p = &df->m_Frames[i];

		ADCRect cr = p->rect;

		switch (p->opcode) {
		case DFOP_FONT:
			break;
		case DFOP_TEXT:
			// this is raw text, need help from driver
			break;
		case DFOP_TEXTRIGHT:
			break;
		case DFOP_BITMAP:
			break;
		case DFOP_CBITMAP:
			break;
		case DFOP_LINE:
			break;
		case DFOP_BOX:
			break;
		case DFOP_LABEL:
			break;
		case DFOP_PBREAK:
			break;
        case DFOP_WRITE:
		case DFOP_WRITELN:

			// font=0 => text, 1 => toc, 2 => cover
			char *pc;

			// für cover in <div id='cover'> schreiben
			if (p->font == 2) {

				out.write ("<script>document.getElementById('cover').innerHTML += '", 55);
				//out.write (p->pdata, strlen(p->pdata));
				// escape single quotes
				for (pc = p->pdata; *pc; pc++) {
					if (*pc == '\'') out.write ("\\", 1);
					out.write (pc, 1);
				}	
				out.write ("'</script>\n", 11);

			}

			// für toc (Table of contents) in <div id='toc'> schreiben
			if (p->font == 1) {
				out.write ("<script>document.getElementById('toc').innerHTML += '", 53);

				// escape single quotes
				for (pc = p->pdata; *pc; pc++) {
					if (*pc == '\'') out.write ("\\", 1);
					out.write (pc, 1);
				}	
				out.write ("'</script>\n", 11);
			}

			if (p->font) break;	// only data for font==0 is taken
			/*no output if no license */
			out.write (p->pdata, strlen(p->pdata));
            if (p->opcode == DFOP_WRITELN) out.write ("\n", 1);
			break;
		case DFOP_TOC:
/****
			ADCRect rect, cr;
			rect.left = 400;
			rect.top  = 400;
			rect.right = 1700;
			rect.bottom = 1900;

			//pdf->SetFont ("Arial", "", 14);
			cr = rect;
			pdf->em_drawtext ((char *)"Table of Contents", cr, 0);
			rect.top += 90;

			for (i=0; i < df->m_ContentCount; i++) {

				Contents *p = &df->m_Contents[i];

				int size;
		//		size = 10; // -p->level; //  + 4 * p->font;  // level
			//	pdf->SetFont ("Arial", "", size);
				char buf[200];
				int page = df->m_Frames[p->dframeId].page;
				snprintf(buf, sizeof(buf),"%d", page);
				cr = rect;
				cr.left += (10*p->level);
				pdf->em_drawtext ((char *)p->pdata, cr, 0);
				cr = rect;
				cr.left += (10*p->level);
				pdf->em_drawtext ((char *)buf, cr, DT_RALIGN);
				cr = rect;
				cr.top += 50;
				cr.bottom = cr.top + 2;
				pdf->DrawBox (cr, true);
				rect.top += 50;
				//rect.bottom += 200;
				if (rect.top > 2600) {
					rect.left = 400;
					rect.top  = 400;
					rect.right = 1700;
					rect.bottom = 1900;
					pdf->AddPage();
					//pdf->SetFont ("Arial", "", 14);
					cr = rect;
					pdf->em_drawtext ((char *)"Table of Contents", cr, 0);
					rect.top += 90;
				}
			}
			pdf->AddPage();
**/
			break;
		}

		//printf ("%-6d %-4d %2d %06ld %s\n", i, p->opcode, p->font, p->page, p->pdata?p->pdata:(char *)"(NULL)");
	}
	out.close ();
}
