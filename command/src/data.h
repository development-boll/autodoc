/*********************************************
 *                                           *
 * autodocCMD                                * 
 *                                           *
 * autodoc                          		 *
 *                                           *
 * data container, XML, Treebuffer           *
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


#ifndef __DATA
#define __DATA

#include "tcl.h"
#include "autodoc.h"
#include "media.h"
#include "dframes.h"
#include "pdfgen.h"


// taken from DataFrames 
// it makes no sense to generate data frame in our
// setup
#define DFOP_TEXT               0x01
#define DFOP_TEXTRIGHT  		0x11    // right adjusted text
#define DFOP_BITMAP             0x02   // from filename
#define DFOP_LINE               0x03
#define DFOP_BOX                0x04
#define DFOP_CBITMAP    		0x05   // from CBitmap object
#define DFOP_FONT       		0x06
#define DFOP_LABEL              0x07
#define DFOP_PBREAK             0x08   
#define DFOP_WRITE              0x09
#define DFOP_WRITELN    		0x0a

#define TRUE 1
#define FALSE 0
#define XT_PREALLOC 16      /* pre-allocation size */
#define VALUE_SIZE 80000	// avoid crashes of the windows version (WatchGuard)
#define MAXROUTER 1000
#define MAXINTERFACES 200

// wgcc: CData object handles internal Treebuffer (TRB), and list for both data formats. 

// config input buffer size
const int MAX_LINE = 200000;   // add 0

// this conflicts to many other objects, see flink as an example
//namespace adxml {

typedef struct Sxt_node {
    char *name;                     /* name of node, hashed by cpstring() */
	char *auxdata;					/* auxiliary data in tag <tag aux=auxv> */

	char *value;                    /* leave node if not null */

    /* child block */
    int size;                       /* # of children */
    int alloc;                      /* # of allocated children */
    struct Sxt_node **p;            /* memory block to children */
} xt_node;


/* ------------------------------------------------------------ */


class CData
{
public:
	CData(Tcl_Interp *pip, PDFgen *pdf);
	~CData(void);

	CMedia media;	// types we know

	PDFgen *pdf;	// pdf creator

	Fonts font;

	std::string document_creator;

	// interpreter engine

	Tcl_Interp *interp;

    // generated p-code
    CDataFrames* dfs;	// new dfs was m_pDataFrames 

public:
	// Settings
	std::string Version;

protected:
	int line;
	int nodes;
	char acline[MAX_LINE];

protected:
		
	/* alloc.c */
#define NELEMS(a) ((int)(sizeof (a)/sizeof ((a)[0])))
#define roundup(x,n) (((x)+((n)-1))&(~((n)-1)))

	struct block {
	        struct block *next;
       	 	char *limit;
        	char *avail;
	};
	union align {
        	long l;
        	char *p;
        	double d;
        	int (*f)(void);
	};
	union header {
        	struct block b;
        	union align a;
	};
	struct block first, *arena;
	struct block *freeblocks;

	void *allocate(unsigned long n);
	void deallocate(void);
	char *cpstring(const char *str);

	enum {pre_tag, tag, tag_aux, pre_data, data, end_tag, comment, close_comment} state;
	char name[1024];
	int name_len;

public:
	void SetOpt (char *, char *);

	void xml_concat (xt_node *parent, xt_node *child);	
	void xml_add_node (std::iostream &, xt_node *parent, char *node_name, char *aux, int sm);
	void xml_export_node (FILE *, xt_node *pn, int level);

 	char *xml_enum (xt_node *pn, int &pos, int argc, char *argv[]);
	char *xml_list (xt_node *pn, int &pos, int argc, char *argv[]);
	char *xml_list3 (xt_node *pn, int &pos, int argc, char *argv[]);
	xt_node *xml_list4 (xt_node *pn, int &pos, int argc, char *argv[]);
	char *xml_value (xt_node *pn, int argc, char *argv[]);
	char *xml_name (xt_node *pn, int argc, char *argv[]);
	int xml_getitem (xt_node *pn, int &rec, char **name, char **value);

public:
	xt_node *root;
	xt_node *tmpl;    // templates

	xt_node *xml_locate (xt_node *pn, int argc, ...);
	xt_node *xml_locate (int argc, char *argv[]);
	xt_node *xml_locate (xt_node *pn, int argc, char *argv[]);
	xt_node *xml_locate (xt_node *pn, int lev, int argc, char *argv[]);

	xt_node *xml_create (int argc, char *argv[]);
	xt_node *xml_create (xt_node *pn, int argc, char *argv[]);
	xt_node *xml_create (xt_node *pn, int lev, int argc, char *argv[]);
	xt_node *xml_add    (xt_node *pn, char *name, char *value);

	xt_node *xml_copy (xt_node *src, xt_node *dst);

	char *xml_setval (xt_node *pn, int argc, char *argv[]);

	void gencode (short opcode, short parameter, long page, ADRECT rect, char *data, size_t size);

	int ReadFile    			(int, std::string);
	int ReadStream    			(int, std::iostream &);
	int ReadFGConfigFile    	(std::string);
	int ReadFGConfigStream    	(std::iostream &);
	int ReadSonicConfigFile    	(std::string);
	int ReadSonicConfigStream   (std::iostream &);
	int ReadXMLFile	     		(std::string);
	int ReadXMLStream	   		(std::iostream &);
	int WriteXMLFile     		(std::string);
	int ReadXMLTemplate  		(std::string);

	std::string libpath (std::string);
	std::string picpath (const char *);

	// debug tree buffer
	void dump (int lev, void *vn);

protected:
	std::string ad_lib;  // path of adlib (default /usr/local/adlib)

	int trb_add_line (std::iostream &, xt_node *pn);
	char* fgetb64s(char*, size_t, std::iostream &);
};

//} // END OF NAMESPACE: adxml

// get from static into class
// looks strange but was heavily used in win version
extern CData *theDoc;

#endif // __DATA
