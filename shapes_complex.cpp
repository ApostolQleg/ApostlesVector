#include "pch.h"
#include "shapes_complex.h"

// Node

void Node::Show(HDC hdc) const
{
	DrawEllipsePrimitive(hdc, x1 - kNodeRadius, y1 - kNodeRadius,
		x1 + kNodeRadius, y1 + kNodeRadius, true);
}

// Arrow

void Arrow::Show(HDC hdc) const
{
	DrawLinePrimitive(hdc, x1, y1, x2, y2);

	const double dx = static_cast<double>(x2 - x1);
	const double dy = static_cast<double>(y2 - y1);
	const double len = std::hypot(dx, dy);
	if (len < 1.0 || !style.hasBorder) return;

	const double angle = std::atan2(dy, dx);
	const double wingLen = std::min(12.0 + style.borderWidth * 2.0, len * 0.6);
	constexpr double spread = 25.0 * kPi / 180.0;

	DrawLinePrimitive(hdc, x2, y2,
		x2 - std::lround(wingLen * std::cos(angle - spread)),
		y2 - std::lround(wingLen * std::sin(angle - spread)));
	DrawLinePrimitive(hdc, x2, y2,
		x2 - std::lround(wingLen * std::cos(angle + spread)),
		y2 - std::lround(wingLen * std::sin(angle + spread)));
}

// Edge

bool Edge::CalcClippedSegment(long& ax, long& ay, long& bx, long& by) const
{
	const double dx = static_cast<double>(x2 - x1);
	const double dy = static_cast<double>(y2 - y1);
	const double len = std::hypot(dx, dy);
	if (len <= kNodeRadius * 2.0)
		return false;

	const double ux = dx / len;
	const double uy = dy / len;
	ax = x1 + std::lround(ux * kNodeRadius);
	ay = y1 + std::lround(uy * kNodeRadius);
	bx = x2 - std::lround(ux * kNodeRadius);
	by = y2 - std::lround(uy * kNodeRadius);
	return true;
}

void Edge::Show(HDC hdc) const
{
	long ax = 0, ay = 0, bx = 0, by = 0;
	if (CalcClippedSegment(ax, ay, bx, by))
		DrawLinePrimitive(hdc, ax, ay, bx, by);

	DrawEllipsePrimitive(hdc, x1 - kNodeRadius, y1 - kNodeRadius,
		x1 + kNodeRadius, y1 + kNodeRadius, true);
	DrawEllipsePrimitive(hdc, x2 - kNodeRadius, y2 - kNodeRadius,
		x2 + kNodeRadius, y2 + kNodeRadius, true);
}

// Cube

Cube::Layout Cube::CalcLayout() const
{
	const long dx = x2 - x1;
	const long dy = y2 - y1;
	const long depth = std::min(labs(dx), labs(dy)) / 3;
	const long sx = (dx >= 0) ? depth : -depth;
	const long sy = (dy >= 0) ? depth : -depth;

	Layout g = {};
	g.front[0] = { x1, y1 };
	g.front[1] = { x2 - sx, y1 };
	g.front[2] = { x2 - sx, y2 - sy };
	g.front[3] = { x1, y2 - sy };

	g.back[0] = { x1 + sx, y1 + sy };
	g.back[1] = { x2, y1 + sy };
	g.back[2] = { x2, y2 };
	g.back[3] = { x1 + sx, y2 };

	g.sideA[0] = g.front[1]; g.sideA[1] = g.back[1];
	g.sideA[2] = g.back[2];  g.sideA[3] = g.front[2];

	g.sideB[0] = g.front[3]; g.sideB[1] = g.front[2];
	g.sideB[2] = g.back[2];  g.sideB[3] = g.back[3];
	return g;
}

void Cube::Show(HDC hdc) const
{
	const Layout g = CalcLayout();

	if (style.hasFill)
	{
		bool ownsBrush = false;
		HPEN hPen = CreateBorderPen();
		HBRUSH hBrush = CreateFillBrush(ownsBrush);
		HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
		HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hBrush));

		Polygon(hdc, g.sideA, 4);
		Polygon(hdc, g.sideB, 4);
		Polygon(hdc, g.front, 4);

		SelectObject(hdc, hOldBrush);
		SelectObject(hdc, hOldPen);
		if (ownsBrush) DeleteObject(hBrush);
		if (style.hasBorder) DeleteObject(hPen);
		return;
	}

	if (!style.hasBorder) return;

	for (int i = 0; i < 4; ++i)
	{
		const int next = (i + 1) % 4;
		DrawLinePrimitive(hdc, g.back[i].x, g.back[i].y, g.back[next].x, g.back[next].y);
		DrawLinePrimitive(hdc, g.front[i].x, g.front[i].y, g.back[i].x, g.back[i].y);
		DrawLinePrimitive(hdc, g.front[i].x, g.front[i].y, g.front[next].x, g.front[next].y);
	}
}

// Cyl

Cyl::Layout Cyl::CalcLayout() const
{
	Layout g = {};
	g.left = std::min(x1, x2);
	g.right = std::max(x1, x2);
	g.invertedY = (y2 < y1);

	const long absH = labs(y2 - y1);
	long ry = std::min(absH / 4, absH / 2);
	if (ry == 0 && absH > 0) ry = 1;

	if (!g.invertedY)
	{
		g.cap1Top = y1;      g.cap1Bottom = y1 + ry;
		g.cap2Top = y2 - ry; g.cap2Bottom = y2;
	}
	else
	{
		g.cap1Top = y1 - ry; g.cap1Bottom = y1;
		g.cap2Top = y2;      g.cap2Bottom = y2 + ry;
	}

	const long c1Y = (g.cap1Top + g.cap1Bottom) / 2;
	const long c2Y = (g.cap2Top + g.cap2Bottom) / 2;
	g.bodyTop = std::min(c1Y, c2Y);
	g.bodyBottom = std::max(c1Y, c2Y);
	return g;
}

void Cyl::Show(HDC hdc) const
{
	const Layout g = CalcLayout();

	if (style.hasFill)
	{
		HPEN hFillPen = CreatePen(PS_SOLID, 1, style.fillColor);
		HBRUSH hFillBrush = CreateSolidBrush(style.fillColor);
		HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hFillPen));
		HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hFillBrush));

		Ellipse(hdc, g.left, g.cap2Top, g.right, g.cap2Bottom);
		Rectangle(hdc, g.left, g.bodyTop, g.right, g.bodyBottom + 1);
		Ellipse(hdc, g.left, g.cap1Top, g.right, g.cap1Bottom);

		SelectObject(hdc, hOldBrush);
		SelectObject(hdc, hOldPen);
		DeleteObject(hFillBrush);
		DeleteObject(hFillPen);
	}

	if (!style.hasBorder) return;

	const long rightEdge = (g.right > g.left) ? (g.right - 1) : g.right;

	if (style.hasFill)
	{
		HPEN hPen = CreateBorderPen();
		HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
		const long cap2MidY = (g.cap2Top + g.cap2Bottom) / 2;
		if (!g.invertedY)
			Arc(hdc, g.left, g.cap2Top, g.right, g.cap2Bottom, g.left, cap2MidY, g.right, cap2MidY);
		else
			Arc(hdc, g.left, g.cap2Top, g.right, g.cap2Bottom, g.right, cap2MidY, g.left, cap2MidY);
		SelectObject(hdc, hOldPen);
		DeleteObject(hPen);
	}
	else
	{
		DrawEllipsePrimitive(hdc, g.left, g.cap2Top, g.right, g.cap2Bottom, false);
	}

	DrawLinePrimitive(hdc, g.left, g.bodyTop, g.left, g.bodyBottom);
	DrawLinePrimitive(hdc, rightEdge, g.bodyTop, rightEdge, g.bodyBottom);
	DrawEllipsePrimitive(hdc, g.left, g.cap1Top, g.right, g.cap1Bottom, false);
}
