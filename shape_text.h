#pragma once
#include "shape.h"

class Text : public Shape
{
private:
	std::wstring text;

public:
	void SetText(const std::wstring& value) { text = value; }
	const std::wstring& GetText() const { return text; }

	void Show(HDC hdc) const override;
	std::unique_ptr<Shape> Clone() const override { return std::make_unique<Text>(*this); }
	const WCHAR* GetTypeName() const override { return L"Text"; }

	void Serialize(FILE* fout) const override;
	bool Deserialize(const WCHAR* params) override;
};
