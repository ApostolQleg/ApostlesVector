#include "pch.h"
#include "toolbar_icons.h"
#include "tools.h"
#include "shape.h"

constexpr COLORREF kMaskColor = RGB(255, 0, 255);
constexpr COLORREF kDarkColor = RGB(35, 35, 35);
constexpr COLORREF kFillColor = RGB(210, 225, 240);

static void DrawShapeIcon(HDC hdc, UINT cmdId)
{
	auto shape = ToolRegistry::CreateShapeByCmdId(cmdId);
	if (!shape) return;

	switch (cmdId)
	{
	case IDM_NODE:  shape->SetCoords(24, 24, 24, 24); break;
	case IDM_EDGE:  shape->SetCoords(13, 35, 35, 13); break;
	case IDM_LINE:
	case IDM_ARROW: shape->SetCoords(9, 39, 39, 9);   break;
	case IDM_RECT:
	case IDM_ELIPS: shape->SetCoords(7, 12, 41, 36);  break;
	case IDM_CUBE:  shape->SetCoords(8, 40, 40, 8);   break;
	case IDM_CYL:   shape->SetCoords(12, 7, 36, 41);  break;
	default:        shape->SetCoords(8, 8, 40, 40);   break;
	}

	ShapeStyle style = {};
	style.borderColor = kDarkColor;
	style.fillColor = kFillColor;
	style.hasBorder = true;
	style.hasFill = true;
	style.borderWidth = 2;
	shape->SetStyle(style);

	shape->Show(hdc);
}

static void DrawTextIcon(HDC hdc, int size)
{
	HFONT hFont = CreateFontW(34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
	HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFont));
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, kDarkColor);
	RECT rc = { 0, 0, size, size };
	DrawTextW(hdc, L"Text", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, hOldFont);
	DeleteObject(hFont);
}

static HBITMAP CreateIconBitmap(HDC screenDC, const ToolDescriptor& tool, int size)
{
	HDC memDC = CreateCompatibleDC(screenDC);
	HBITMAP hBmp = CreateCompatibleBitmap(screenDC, size, size);
	HBITMAP hOldBmp = static_cast<HBITMAP>(SelectObject(memDC, hBmp));

	HBRUSH hMaskBrush = CreateSolidBrush(kMaskColor);
	RECT bg = { 0, 0, size, size };
	FillRect(memDC, &bg, hMaskBrush);
	DeleteObject(hMaskBrush);

	if (tool.cmdId == IDM_TEXT)
		DrawTextIcon(memDC, size);
	else
		DrawShapeIcon(memDC, tool.cmdId);

	SelectObject(memDC, hOldBmp);
	DeleteDC(memDC);
	return hBmp;
}

HIMAGELIST ToolbarIcons::CreateImageList(int iconSize)
{
	const auto tools = ToolRegistry::GetAll();
	HIMAGELIST hList = ImageList_Create(
		iconSize, iconSize, ILC_COLOR32 | ILC_MASK, static_cast<int>(tools.size()), 0);
	if (!hList) return nullptr;

	HDC screenDC = GetDC(nullptr);
	for (const auto& tool : tools)
	{
		HBITMAP hBmp = CreateIconBitmap(screenDC, tool, iconSize);
		ImageList_AddMasked(hList, hBmp, kMaskColor);
		DeleteObject(hBmp);
	}
	ReleaseDC(nullptr, screenDC);
	return hList;
}
