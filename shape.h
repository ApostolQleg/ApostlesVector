#pragma once

constexpr double kPi = 3.14159265358979323846;
constexpr long kNodeRadius = 12;

struct ShapeStyle
{
	COLORREF borderColor = RGB(0, 0, 0);
	COLORREF fillColor = RGB(255, 255, 255);
	bool hasBorder = true;
	bool hasFill = false;
	int borderWidth = 1;
};

class Shape
{
protected:
	long x1 = 0, y1 = 0;
	long x2 = 0, y2 = 0;
	ShapeStyle style = {};

	HPEN CreateBorderPen() const;
	HBRUSH CreateFillBrush(bool& ownsBrush) const;
	void NormalizeCoords(long& l, long& t, long& r, long& b) const;

	void DrawLinePrimitive(HDC hdc, long ax, long ay, long bx, long by) const;
	void DrawRectPrimitive(HDC hdc, long ax, long ay, long bx, long by, bool allowFill) const;
	void DrawEllipsePrimitive(HDC hdc, long ax, long ay, long bx, long by, bool allowFill) const;

public:
	virtual ~Shape() = default;

	void SetCoords(long startX, long startY, long endX, long endY);
	void SetStyle(const ShapeStyle& newStyle);
	const ShapeStyle& GetStyle() const { return style; }

	long GetX1() const { return x1; }
	long GetY1() const { return y1; }
	long GetX2() const { return x2; }
	long GetY2() const { return y2; }

	virtual void Show(HDC hdc) const = 0;
	virtual std::unique_ptr<Shape> Clone() const = 0;
	virtual const WCHAR* GetTypeName() const = 0;

	virtual void Serialize(FILE* fout) const;
	virtual bool Deserialize(const WCHAR* params);
};
