
#include <stdlib.h>
#include <locale.h>
#include <stdio.h>

#include "pdfgen.h"
#include "../fpdf/pdf.h"
#include "autodoc.h"

#include <iostream>
using std::cout;
using std::cerr;
using std::endl;

int __DEBUG = 1;


 int main (void)  {

	//int res;


	ADCRect c1, c2;

	c1.left = 10;
	c1.right = 100;
	c1.top = 10;
	c1.bottom = 100;

	c2.left = 5;
	c2.right = 120;
	c2.top = 5;
	c2.bottom = 110;

 	cdeb << "c1: " << c1 << endl;	
 	cdeb << "c2: " << c2 << endl;	

	c1 |= c2;

 	cdeb << "combine: " << c1 << endl;	

	return 0;


	cerr << "Starting..." << endl;	
	PDFgen *fpdf = new PDFgen();

	fpdf->SetCompression(0);

	cerr << "Object generated." << endl;
	fpdf->AddPage();
	cerr << "new page created." << endl;
	fpdf->SetFont ("Arial", "B", 16);
	cerr << "font set." << endl;
	int i;
	for (i=0; i < 300; i++) {

		fpdf->Cell (40, 10, "Hello World", "1", 1);
	}
	fpdf->Cell (0, 100, "Hello World this is a long text to test what happens if we reach the end of the possible part that can be printed on  a page without tuoching the ned of that line that might happen to come.");
	cerr << "cell created." << endl;
	fpdf->Output("ww.pdf", 'F');

    return 0;

}
