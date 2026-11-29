#include "pch.h"
#include "shape.h"

void Shape::SetCoords(long startX, long startY, long endX, long endY)
{
	x1 = startX;
	y1 = startY;
	x2 = endX;
	y2 = endY;
}

void Shape::SetStyle(const ShapeStyle& newStyle)
{
	style = newStyle;
	if (style.borderWidth <= 0)
		style.borderWidth = 1;
}

void Shape::NormalizeCoords(long& l, long& t, long& r, long& b) const
{
	l = std::min(x1, x2);
	r = std::max(x1, x2);
	t = std::min(y1, y2);
	b = std::max(y1, y2);
}

HPEN Shape::CreateBorderPen() const
{
	if (!style.hasBorder)
		return static_cast<HPEN>(GetStockObject(NULL_PEN));
	return CreatePen(PS_SOLID, style.borderWidth, style.borderColor);
}

HBRUSH Shape::CreateFillBrush(bool& ownsBrush) const
{
	ownsBrush = false;
	if (!style.hasFill)
		return static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
	ownsBrush = true;
	return CreateSolidBrush(style.fillColor);
}

void Shape::DrawLinePrimitive(HDC hdc, long ax, long ay, long bx, long by) const
{
	if (!style.hasBorder) return;
	HPEN hPen = CreateBorderPen();
	HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
	MoveToEx(hdc, ax, ay, nullptr);
	LineTo(hdc, bx, by);
	SelectObject(hdc, hOldPen);
	DeleteObject(hPen);
}

void Shape::DrawRectPrimitive(HDC hdc, long ax, long ay, long bx, long by, bool allowFill) const
{
	bool ownsBrush = false;
	HPEN hPen = CreateBorderPen();
	HBRUSH hBrush = allowFill ? CreateFillBrush(ownsBrush)
		: static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));

	HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
	HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hBrush));

	Rectangle(hdc, ax, ay, bx, by);

	SelectObject(hdc, hOldBrush);
	SelectObject(hdc, hOldPen);
	if (ownsBrush) DeleteObject(hBrush);
	if (style.hasBorder) DeleteObject(hPen);
}

void Shape::DrawEllipsePrimitive(HDC hdc, long ax, long ay, long bx, long by, bool allowFill) const
{
	bool ownsBrush = false;
	HPEN hPen = CreateBorderPen();
	HBRUSH hBrush = allowFill ? CreateFillBrush(ownsBrush)
		: static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));

	HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
	HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hBrush));

	Ellipse(hdc, ax, ay, bx, by);

	SelectObject(hdc, hOldBrush);
	SelectObject(hdc, hOldPen);
	if (ownsBrush) DeleteObject(hBrush);
	if (style.hasBorder) DeleteObject(hPen);
}

void Shape::Serialize(FILE* fout) const
{
	if (!fout) return;
	fwprintf(fout, L"%s %ld %ld %ld %ld %lu %lu %d %d %d\n",
		GetTypeName(), x1, y1, x2, y2,
		static_cast<unsigned long>(style.borderColor),
		static_cast<unsigned long>(style.fillColor),
		style.hasBorder ? 1 : 0, style.hasFill ? 1 : 0,
		style.borderWidth);
}

bool Shape::Deserialize(const WCHAR* params)
{
	if (!params) return false;
	unsigned long bCol = 0, fCol = 0;
	int borderFlag = 1, filled = 0, width = 1;

	const int parsed = swscanf_s(params, L"%ld %ld %ld %ld %lu %lu %d %d %d",
		&x1, &y1, &x2, &y2, &bCol, &fCol, &borderFlag, &filled, &width);

	if (parsed < 9)
		return false;

	style.borderColor = static_cast<COLORREF>(bCol);
	style.fillColor = static_cast<COLORREF>(fCol);
	style.hasBorder = (borderFlag != 0);
	style.hasFill = (filled != 0);
	style.borderWidth = (width > 0) ? width : 1;
	return true;
}
