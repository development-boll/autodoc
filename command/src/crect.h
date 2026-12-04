/*********************************************
 *                                           *
 * autodocLX                                 * 
 *                                           *
 * autodoc for linux                         *
 *                                           *
 * MSDN CRect, minimal implemenation         *
 *                                           *
 *                                           *
 *                                           *
 *                                           *
 * (c) BOLL Engineering AG (www.boll.ch)     *
 *     all rights reserved                   *
 *                                           *
 *                                           *
 * 20210914: We need to rename our           *
 * (tb)      structures to be able           *
 *           to port this software           *
 *           back to windows to avoid        *
 *           name conflicts                  *
 *                                           *
 *                                           *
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


#ifndef __CRECT
#define __CRECT

// from winapi:
typedef struct _ADRECT {
  long left;
  long top;
  long right;
  long bottom;
} ADRECT, *PADRECT;

class ADCPoint {

public:
	int x, y;

	ADCPoint () {}
	ADCPoint (int arg_x, int arg_y) {x=arg_x; y=arg_y;}
};

class ADCRect {

public:

	int left, top, right, bottom;
	ADCPoint point;
	ADRECT rect;

	ADCPoint& TopLeft () { point.x=left; point.y=top; return point;}
	ADCPoint& BottomRight() {point.x=right; point.y=bottom; return point;}

	int Height () { return (abs (bottom-top)); }
	int Width () { return (abs (right-left)); }

	bool InflateRect (int dx, int dy) {
		left -= dx;
		right += dx;
		top -= dx;
		bottom += dx;

		return true;
	}

	ADCPoint CenterPoint () {
		ADCPoint cp;
		if (left < right) cp.x = left + Width()/2;
		else              cp.x = right + Width()/2;
		if (top < bottom) cp.y = top + Height()/2;
		else              cp.y = bottom + Height()/2;
	
		return cp;
	}

	ADCRect () {
		left = 0;
		top = 0;
		right = 0;
		bottom = 0;
	}

	ADCRect (int arg_l, int arg_t, int arg_r, int arg_b) {

		left = arg_l;
		top = arg_t;
		right = arg_r;
		bottom = arg_b;
	}

	ADCRect (const ADRECT &srcRect) {
	
		left = srcRect.left;
		top = srcRect.top;
		right = srcRect.right;
		bottom = srcRect.bottom;
	}

	operator ADRECT() {

		rect.left = left;
		rect.top = top;
		rect.right = right;
		rect.bottom = bottom;

		return rect;
	}

	int operator != (const ADCRect &arg_r) {

		if (left != arg_r.left) return 1;
		if (top != arg_r.top) return 2;
		if (right != arg_r.right) return 3;
		if (bottom != arg_r.bottom) return 4;
		return 0;
	} 

	int operator = (const ADCRect &arg_r) {

		left = arg_r.left;
		top = arg_r.top;
		right = arg_r.right;
		bottom = arg_r.bottom;
		return 0;
	} 

	int operator = (const ADCRect *arg_r) {

		left = arg_r->left;
		top = arg_r->top;
		right = arg_r->right;
		bottom = arg_r->bottom;
		return 0;
	} 
	
	int operator == (const int arg) {

		if (left == arg && top == arg && right == arg && bottom == arg) return 1;
		return 0;
	} 

        ADCRect operator |= (const ADCRect &arg_r) {

		if (arg_r.left < left) left = arg_r.left;
		if (arg_r.top < top) top = arg_r.top;
		if (arg_r.right > right) right = arg_r.right;
		if (arg_r.bottom > bottom) bottom = arg_r.bottom;

                //left = (left < arg_r.left)? left : arg_r.left;
                //top = (top < arg_r.top)? top : arg_r.top;
                //right = (right > arg_r.right)? right : arg_r.right;
                //bottom = (bottom > arg_r.bottom)? bottom : arg_r.bottom;
		rect.left = left;
		rect.top = top;
		rect.right = right;
		rect.bottom = bottom;
                return rect;
        }

        ADCRect operator += (const int arg) {

		left += arg;
		right += arg;

		rect.left = left;
		rect.top = top;
		rect.right = right;
		rect.bottom = bottom;

                return rect;
	}
/*
	//implicit conversion
    	operator char*() const { 
		std::stringstream ss;
		ss << "CR: " << left << "/" << top << "   <==>   " << right << "/" << bottom;
		return (char *)ss.str().c_str(); 
	}
*/ 	
        //ADCRect operator << (const CRect &arg_r) {

	void SetRect (int arg_l, int arg_t, int arg_r, int arg_b) {

		left = arg_l;
		top = arg_t;
		right = arg_r;
		bottom = arg_b;
	}

};

#endif //__CRECT
