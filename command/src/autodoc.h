/*********************************************
 *                                           *
 * autodocCmd                                * 
 *                                           *
 * autodoc command line tool                 *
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



#ifndef __AUTODOC
#define __AUTODOC

extern int __DEBUG;
#define cdeb __DEBUG && std::cerr

#define stricmp(s1,s2) strcasecmp(s1,s2)
#define strnicmp(s1,s2,i) strncasecmp(s1,s2,i)

//#include <cstddef>
#include <sys/types.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>

#include "../tcl/tcl.h"

#include <string.h>
//using std::string;

#include <sstream>
#include <iostream>
#include <fstream>
#include <list>

// ? using namespace std;

#include "crect.h" 

// Output Format (used by ctcl to produce correct output)
#define OUT_HTML     0
#define OUT_WORDML   1
#define OUT_PDF      2
#define OUT_GDI      1000


// define exit values
//
#define EXIT_OK                     0           // processing done no errors or warnings
#define EXIT_OK_WITH_WARNINGS       1           // processing done with warnings
#define EXIT_OK_WITH_ERRORS         2           // processing done with errors
#define EXIT_MEMORY                 4           // out of memory
#define EXIT_FILE                   5           // cannot open input file
#define EXIT_CONFIG                 8           // error in config file
#define EXIT_NO_ADLIB               9           // adlib not found, check AUTODOC env var
#define EXIT_NOT_WG                20           // cannot read/process input-file for Watchguard
#define EXIT_NOT_FORTI             21           // cannot read/process input-file for Fortinet
#define EXIT_NOT_SONIC             22           // cannot read/process input-file for Sonicwall
#define EXIT_NOT_PAN               23           // cannot read/process input-file for Paloalto Networks
#define EXIT_NOT_XML               24           // cannot read/process input-file for Generic XML
#define EXIT_FILETYPE              29           // no valid filetype found


#endif // __AUTODOC
