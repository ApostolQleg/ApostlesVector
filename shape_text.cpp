#include "pch.h"
#include "shape_text.h"

void Text::Show(HDC hdc) const
{
	long l = 0, t = 0, r = 0, b = 0;
	NormalizeCoords(l, t, r, b);

	if (text.empty())
	{
		// Попередній перегляд рамки під час розтягування текстового блоку мишею
		HPEN hPen = CreatePen(PS_DASH, 1, RGB(0, 120, 215));
		HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
		HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(NULL_BRUSH)));
		Rectangle(hdc, l, t, r, b);
		SelectObject(hdc, hOldBrush);
		SelectObject(hdc, hOldPen);
		DeleteObject(hPen);
		return;
	}

	const int fontHeight = 16 + style.borderWidth * 4;
	HFONT hFont = CreateFontW(
		fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

	HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFont));
	const COLORREF prevText = SetTextColor(hdc, style.hasBorder ? style.borderColor : RGB(0, 0, 0));
	const int prevBkMode = SetBkMode(hdc, style.hasFill ? OPAQUE : TRANSPARENT);
	const COLORREF prevBkColor = style.hasFill ? SetBkColor(hdc, style.fillColor) : 0;

	RECT rc = { l, t, r, b };
	UINT fmt = DT_LEFT | DT_TOP | DT_NOCLIP;
	if (r - l >= 10) fmt |= DT_WORDBREAK;
	DrawTextW(hdc, text.c_str(), -1, &rc, fmt);

	if (style.hasFill) SetBkColor(hdc, prevBkColor);
	SetBkMode(hdc, prevBkMode);
	SetTextColor(hdc, prevText);
	SelectObject(hdc, hOldFont);
	DeleteObject(hFont);
}

void Text::Serialize(FILE* fout) const
{
	if (!fout) return;

	std::wstring escaped;
	escaped.reserve(text.size());
	for (wchar_t ch : text)
	{
		if (ch == L'\\') escaped += L"\\\\";
		else if (ch == L'\n') escaped += L"\\n";
		else if (ch != L'\r') escaped += ch;
	}

	fwprintf(fout, L"%s %ld %ld %ld %ld %lu %lu %d %d %d %s\n",
		GetTypeName(), x1, y1, x2, y2,
		static_cast<unsigned long>(style.borderColor),
		static_cast<unsigned long>(style.fillColor),
		style.hasBorder ? 1 : 0, style.hasFill ? 1 : 0,
		style.borderWidth, escaped.c_str());
}

bool Text::Deserialize(const WCHAR* params)
{
	if (!params) return false;
	unsigned long bCol = 0, fCol = 0;
	int borderFlag = 1, filled = 0, width = 1;
	int offset = 0;

	if (swscanf_s(params, L"%ld %ld %ld %ld %lu %lu %d %d %d%n",
		&x1, &y1, &x2, &y2, &bCol, &fCol, &borderFlag, &filled, &width, &offset) < 9)
	{
		return false;
	}

	style.borderColor = static_cast<COLORREF>(bCol);
	style.fillColor = static_cast<COLORREF>(fCol);
	style.hasBorder = (borderFlag != 0);
	style.hasFill = (filled != 0);
	style.borderWidth = (width > 0) ? width : 1;

	const WCHAR* p = params + offset;
	if (*p == L' ') ++p;

	text.clear();
	while (*p && *p != L'\r' && *p != L'\n')
	{
		if (*p == L'\\')
		{
			++p;
			if (*p == L'\\') { text += L'\\'; ++p; }
			else if (*p == L'n') { text += L'\n'; ++p; }
			else if (*p) { text += *p; ++p; }
		}
		else
		{
			text += *p;
			++p;
		}
	}
	return true;
}
