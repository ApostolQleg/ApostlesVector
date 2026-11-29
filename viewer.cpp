#include "pch.h"
#include "viewer.h"

void Viewer::AddShape(std::unique_ptr<Shape> shape)
{
	if (shape)
		shapes.push_back(std::move(shape));
}

void Viewer::Clear()
{
	shapes.clear();
	previewShape = nullptr;
}

Shape* Viewer::GetShape(int index) const
{
	if (index >= 0 && index < static_cast<int>(shapes.size()))
		return shapes[index].get();
	return nullptr;
}

void Viewer::InvalidateCanvas(HWND hWnd) const
{
	if (!hWnd) return;
	RECT rc = {};
	GetClientRect(hWnd, &rc);
	rc.top = topOffset;
	if (rc.bottom > rc.top)
		InvalidateRect(hWnd, &rc, FALSE);
}

void Viewer::UpdateScrollBars(HWND hWnd)
{
	if (!hWnd) return;
	RECT rc = {};
	GetClientRect(hWnd, &rc);

	const int clientW = std::max<int>(0, rc.right - rc.left);
	const int clientH = std::max<int>(0, (rc.bottom - rc.top) - topOffset);

	scrollX = std::clamp(scrollX, 0, std::max(0, kSceneWidth - clientW));
	scrollY = std::clamp(scrollY, 0, std::max(0, kSceneHeight - clientH));

	SCROLLINFO si = {};
	si.cbSize = sizeof(SCROLLINFO);
	si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;

	si.nMin = 0; si.nMax = kSceneWidth - 1;
	si.nPage = static_cast<UINT>(clientW); si.nPos = scrollX;
	SetScrollInfo(hWnd, SB_HORZ, &si, TRUE);

	si.nMin = 0; si.nMax = kSceneHeight - 1;
	si.nPage = static_cast<UINT>(clientH); si.nPos = scrollY;
	SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
}

void Viewer::HandleScroll(HWND hWnd, int barType, WPARAM wParam, int& scrollPos, int pageSize, int maxSize)
{
	SCROLLINFO si = {};
	si.cbSize = sizeof(SCROLLINFO);
	si.fMask = SIF_ALL;
	GetScrollInfo(hWnd, barType, &si);

	int newPos = scrollPos;
	constexpr int lineStep = 20;
	const int pageStep = std::max(lineStep, pageSize - lineStep);

	switch (LOWORD(wParam))
	{
	case SB_TOP:        newPos = 0; break;
	case SB_BOTTOM:     newPos = maxSize; break;
	case SB_LINEUP:     newPos -= lineStep; break;
	case SB_LINEDOWN:   newPos += lineStep; break;
	case SB_PAGEUP:     newPos -= pageStep; break;
	case SB_PAGEDOWN:   newPos += pageStep; break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION:
		newPos = si.nTrackPos;
		break;
	default:
		return;
	}

	newPos = std::clamp(newPos, 0, std::max(0, maxSize - pageSize));
	if (newPos != scrollPos)
	{
		scrollPos = newPos;
		si.fMask = SIF_POS;
		si.nPos = scrollPos;
		SetScrollInfo(hWnd, barType, &si, TRUE);
		InvalidateCanvas(hWnd);
	}
}

void Viewer::OnHScroll(HWND hWnd, WPARAM wParam)
{
	RECT rc = {};
	GetClientRect(hWnd, &rc);
	HandleScroll(hWnd, SB_HORZ, wParam, scrollX, rc.right - rc.left, kSceneWidth);
}

void Viewer::OnVScroll(HWND hWnd, WPARAM wParam)
{
	RECT rc = {};
	GetClientRect(hWnd, &rc);
	const int clientH = std::max<int>(0, (rc.bottom - rc.top) - topOffset);
	HandleScroll(hWnd, SB_VERT, wParam, scrollY, clientH, kSceneHeight);
}

void Viewer::OnMouseWheel(HWND hWnd, WPARAM wParam)
{
	const int step = -(GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA) * 40;
	if (step == 0) return;

	RECT rc = {};
	GetClientRect(hWnd, &rc);

	if (LOWORD(wParam) & MK_SHIFT)
	{
		const int maxPos = std::max<int>(0, kSceneWidth - (rc.right - rc.left));
		const int newPos = std::clamp(scrollX + step, 0, maxPos);
		if (newPos != scrollX)
		{
			scrollX = newPos;
			SetScrollPos(hWnd, SB_HORZ, scrollX, TRUE);
			InvalidateCanvas(hWnd);
		}
	}
	else
	{
		const int clientH = std::max<int>(0, (rc.bottom - rc.top) - topOffset);
		const int maxPos = std::max(0, kSceneHeight - clientH);
		const int newPos = std::clamp(scrollY + step, 0, maxPos);
		if (newPos != scrollY)
		{
			scrollY = newPos;
			SetScrollPos(hWnd, SB_VERT, scrollY, TRUE);
			InvalidateCanvas(hWnd);
		}
	}
}

void Viewer::ScreenToScene(long clientX, long clientY, long& sceneX, long& sceneY, bool clampToScene) const
{
	sceneX = clientX + scrollX;
	sceneY = (clientY - topOffset) + scrollY;
	if (clampToScene)
	{
		sceneX = std::clamp<long>(sceneX, 0, kSceneWidth);
		sceneY = std::clamp<long>(sceneY, 0, kSceneHeight);
	}
}

void Viewer::SceneToClient(long sceneX, long sceneY, long& clientX, long& clientY) const
{
	clientX = sceneX - scrollX;
	clientY = sceneY + topOffset - scrollY;
}

void Viewer::Render(HWND hWnd) const
{
	PAINTSTRUCT ps = {};
	HDC hdc = BeginPaint(hWnd, &ps);

	RECT rc = {};
	GetClientRect(hWnd, &rc);
	const int width = rc.right - rc.left;
	const int height = rc.bottom - rc.top;

	if (width > 0 && height > topOffset)
	{
		HDC memDC = CreateCompatibleDC(hdc);
		HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
		HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

		HBRUSH hOuterBrush = CreateSolidBrush(RGB(235, 235, 235));
		FillRect(memDC, &rc, hOuterBrush);
		DeleteObject(hOuterBrush);

		IntersectClipRect(memDC, 0, topOffset, rc.right, rc.bottom);
		SetViewportOrgEx(memDC, -scrollX, topOffset - scrollY, nullptr);

		HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(180, 180, 180));
		HPEN hOldPen = static_cast<HPEN>(SelectObject(memDC, hBorderPen));
		HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(memDC, GetStockObject(WHITE_BRUSH)));
		Rectangle(memDC, 0, 0, kSceneWidth, kSceneHeight);
		SelectObject(memDC, hOldBrush);
		SelectObject(memDC, hOldPen);
		DeleteObject(hBorderPen);

		for (const auto& shape : shapes)
		{
			if (shape) shape->Show(memDC);
		}

		if (previewShape)
			previewShape->Show(memDC);

		SetViewportOrgEx(memDC, 0, 0, nullptr);
		SelectClipRgn(memDC, nullptr);
		BitBlt(hdc, 0, topOffset, width, height - topOffset, memDC, 0, topOffset, SRCCOPY);

		SelectObject(memDC, oldBmp);
		DeleteObject(memBmp);
		DeleteDC(memDC);
	}

	EndPaint(hWnd, &ps);
}
