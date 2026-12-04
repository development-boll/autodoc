/*
 * gen_getopt: options scanning for main()
 *
 *********************************************************************
 *
 * (c)BOLL Engineering AG
 *
 *********************************************************************
 *
 * 19970312 tb     initial coding
 * 20090801 tb     C++ version
 */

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

 
#ifndef __GENOPT
#define __GENOPT

class genopt {

public:

	genopt (int argc, char **argv);
	~genopt (void);

	char *program;
	char **args;
	char *argval;
	int  argc;
	const char **usage;
	const char *version;

	void reset (int argc, char **argv);
	int getopt (const char *);
	int print_usage (void);

protected:

	int opt_ind;
};

#endif /* __GEN_GETOPT */

/************************************************************************/
