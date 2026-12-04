/*
 * genlib C++ version
 *
 ***************************************************************************
 *
 * gen_getopt ==> class genopt
 *
 ***************************************************************************
 *
 * (C) BOLL Engineering AG, all rights reserved
 *
 ***************************************************************************
 *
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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "genopt.h"

/*-----------------------------------------------------------------------*/

/* private members 
 */


/*-----------------------------------------------------------------------*/

genopt::genopt (int iargc, char *atarg[]) {

	version = "1.01";
	usage = NULL;
	char *pc;

        /* save program name
         */
        if( (pc=strrchr( atarg[0], '/' )) == NULL )
            program = atarg[0];
        else
            program = pc+1;

        args = &atarg[1];
        argc = iargc - 1;
        opt_ind = 1;
}

genopt::~genopt () {}

void genopt::reset (int iargc, char *atarg[]) {

	// scan again
        args = &atarg[1];
        argc = iargc - 1;
        opt_ind = 1;
}

/*-----------------------------------------------------------------------*/

/* gen_print_usage(): print usage to stderr.
 *
 */
int genopt::print_usage (void) 
{
    const char **ppc;

    fprintf(stderr, 
        "\n%s  Version %s\n\n", program, version );
    fprintf(stderr, 
        "(c)BOLL Engineering AG, CH-5430 Wettingen\n\n" );
    fprintf(stderr,  "Usage:  %s ", program );
    if( usage && usage[0] != NULL ) fprintf(stderr, "%s\n\n", usage[0] );
    else return 0;

    for( ppc = &usage[1]; *ppc != NULL; ppc++ ) {
        fprintf(stderr, "        " );
        fprintf(stderr, "%s\n", *ppc );
    }
    fprintf(stderr, "\n" );
    return 0;
}


/*************************************************************************
 *
 * gen_getopt: get option letters from main()
 *
 *  Parameters: argc:  number of parameters (from main())
 *              argv:  argument strings (from main())
 *              usage:  permissible options
 *
 *
 *  Return:     EOF at end of scanning
 *
 *  Xternals:   extern char *XtPROGN        -> atarg[0]
 *              extern char **Xatarg        -> arguments after options
 *              extern char *Xtopt          -> option's argument
 *                     char *Xatusage[]     -> usage strings till NULL
 *                     char *Xtversion      -> programm version string
 *
 *  Notes:  -h and error messages are implicit
 *
 */
int genopt::getopt (const char *topt)
{
    char *pc;
    int iopt;
    char *targ;


    for( ;; ) {

        if( argc <= 0 || args[0][0] != '-' ) return EOF;
        if( !strcmp( args[0], "--" ) ) {
            args++;
            argc--;
            return EOF;
        }
        if (args[0][1] == 'h' && strchr (topt, 'h') == NULL) {
            print_usage();
            exit(0);
        }
        iopt = args[0][opt_ind++];
        targ = &args[0][opt_ind];

        if( (pc=strchr( (char *)topt, iopt )) == NULL ) {
            fprintf(stderr, "%s: wrong option '-%c'  (-h for help)\n",
                program, iopt );
            exit(64);
        }

        /* need another argument
         */
        if( *(pc+1) == ':' ) {
            if( *targ != '\0' ) {
                argval = targ;
                args++; argc--;
                opt_ind=1;
                return iopt;
            }
            args++; argc--;
            if( argc <= 0 ) {
                fprintf( stderr,
                    "%s: option '-%c' needs a value  (-h for help)\n",
                    program, iopt );
                exit(64);
            }
            argval = args[0];
            args++;
            argc--;
            opt_ind=1;
            return iopt;
        }
        if( *targ == '\0' ) {
            args++;
            argc--;
            opt_ind=1;
        }

        return iopt;
    }
}
