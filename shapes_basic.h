#pragma once
#include "shape.h"

class Line : public Shape
{
public:
	void Show(HDC hdc) const override;
	std::unique_ptr<Shape> Clone() const override { return std::make_unique<Line>(*this); }
	const WCHAR* GetTypeName() const override { return L"Line"; }
};

class Rect : public Shape
{
public:
	void Show(HDC hdc) const override;
	std::unique_ptr<Shape> Clone() const override { return std::make_unique<Rect>(*this); }
	const WCHAR* GetTypeName() const override { return L"Rectangle"; }
};

class Elips : public Shape
{
public:
	void Show(HDC hdc) const override;
	std::unique_ptr<Shape> Clone() const override { return std::make_unique<Elips>(*this); }
	const WCHAR* GetTypeName() const override { return L"Ellipse"; }
};
