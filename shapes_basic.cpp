#include "pch.h"
#include "shapes_basic.h"

void Line::Show(HDC hdc) const
{
	DrawLinePrimitive(hdc, x1, y1, x2, y2);
}

void Rect::Show(HDC hdc) const
{
	long l = 0, t = 0, r = 0, b = 0;
	NormalizeCoords(l, t, r, b);
	DrawRectPrimitive(hdc, l, t, r, b, true);
}

void Elips::Show(HDC hdc) const
{
	long l = 0, t = 0, r = 0, b = 0;
	NormalizeCoords(l, t, r, b);
	DrawEllipsePrimitive(hdc, l, t, r, b, true);
}
