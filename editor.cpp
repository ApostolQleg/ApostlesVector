#include "pch.h"
#include "editor.h"
#include "tools.h"
#include "shape_text.h"

void Editor::GetSceneMousePos(LPARAM lParam, long& sx, long& sy) const
{
	const int cx = static_cast<int>(static_cast<short>(LOWORD(lParam)));
	const int cy = static_cast<int>(static_cast<short>(HIWORD(lParam)));
	viewer.ScreenToScene(cx, cy, sx, sy, true);
}

void Editor::SelectTool(UINT cmdId, HWND hWnd)
{
	currentToolId = cmdId;
	drawingShape.reset();
	viewer.SetPreviewShape(nullptr);
	isDrawing = false;

	toolbar.SetActiveTool(cmdId);
	viewer.InvalidateCanvas(hWnd);
}

void Editor::FinishTextEdit(HWND hWnd, bool commit)
{
	TextEditResult result = textEditor.End(hWnd, commit);
	if (result.committed)
	{
		auto newText = std::make_unique<Text>();
		newText->SetCoords(result.sceneRect.left, result.sceneRect.top,
			result.sceneRect.right, result.sceneRect.bottom);
		newText->SetStyle(activeStyle);
		newText->SetText(result.text);

		viewer.AddShape(std::move(newText));
		files.MarkDirty(hWnd);
	}
	viewer.InvalidateCanvas(hWnd);
}

void Editor::ChooseBorderColor(HWND hWnd)
{
	CHOOSECOLORW cc = {};
	cc.lStructSize = sizeof(CHOOSECOLORW);
	cc.hwndOwner = hWnd;
	cc.lpCustColors = customColors;
	cc.rgbResult = activeStyle.borderColor;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;

	if (ChooseColorW(&cc))
	{
		activeStyle.borderColor = cc.rgbResult;
		activeStyle.hasBorder = true;
		if (drawingShape)
			drawingShape->SetStyle(activeStyle);
	}
}

void Editor::ChooseFillColor(HWND hWnd)
{
	CHOOSECOLORW cc = {};
	cc.lStructSize = sizeof(CHOOSECOLORW);
	cc.hwndOwner = hWnd;
	cc.lpCustColors = customColors;
	cc.rgbResult = activeStyle.fillColor;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;

	if (ChooseColorW(&cc))
	{
		activeStyle.fillColor = cc.rgbResult;
		activeStyle.hasFill = true;
		if (drawingShape)
			drawingShape->SetStyle(activeStyle);
	}
}

void Editor::ToggleNoBorder()
{
	activeStyle.hasBorder = !activeStyle.hasBorder;
	if (drawingShape)
		drawingShape->SetStyle(activeStyle);
}

void Editor::ToggleNoFill()
{
	activeStyle.hasFill = !activeStyle.hasFill;
	if (drawingShape)
		drawingShape->SetStyle(activeStyle);
}

void Editor::SetBorderWidth(int width)
{
	activeStyle.borderWidth = width;
	activeStyle.hasBorder = true;
	if (drawingShape)
		drawingShape->SetStyle(activeStyle);
}

void Editor::OpenFile(HWND hWnd, const std::wstring& filePath)
{
	files.OpenFromPath(hWnd, filePath, viewer);
}

void Editor::OnCreate(HWND hWnd)
{
	auto hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hWnd, GWLP_HINSTANCE));
	toolbar.Create(hWnd, hInst);
	viewer.SetTopOffset(toolbar.GetHeight());
	viewer.UpdateScrollBars(hWnd);
	files.UpdateWindowTitle(hWnd);
	SelectTool(IDM_LINE, hWnd);
}

void Editor::OnSize(HWND hWnd)
{
	FinishTextEdit(hWnd, true);
	toolbar.OnSize(hWnd);
	viewer.SetTopOffset(toolbar.GetHeight());
	viewer.UpdateScrollBars(hWnd);
	viewer.InvalidateCanvas(hWnd);
}

LRESULT Editor::OnNotify(LPARAM lParam) const
{
	return toolbar.OnNotify(lParam);
}

void Editor::OnHScroll(HWND hWnd, WPARAM wParam)
{
	FinishTextEdit(hWnd, true);
	viewer.OnHScroll(hWnd, wParam);
}

void Editor::OnVScroll(HWND hWnd, WPARAM wParam)
{
	FinishTextEdit(hWnd, true);
	viewer.OnVScroll(hWnd, wParam);
}

void Editor::OnMouseWheel(HWND hWnd, WPARAM wParam)
{
	FinishTextEdit(hWnd, true);
	viewer.OnMouseWheel(hWnd, wParam);
}

void Editor::OnLBDown(HWND hWnd, LPARAM lParam)
{
	if (textEditor.IsActive())
	{
		FinishTextEdit(hWnd, true);
		return;
	}

	const int cy = static_cast<int>(static_cast<short>(HIWORD(lParam)));
	if (cy < viewer.GetTopOffset()) return;

	long sx = 0, sy = 0;
	GetSceneMousePos(lParam, sx, sy);

	drawingShape = ToolRegistry::CreateShapeByCmdId(currentToolId);
	if (!drawingShape) return;

	startX = sx;
	startY = sy;
	drawingShape->SetCoords(sx, sy, sx, sy);
	drawingShape->SetStyle(activeStyle);
	viewer.SetPreviewShape(drawingShape.get());

	isDrawing = true;
	SetCapture(hWnd);
	viewer.InvalidateCanvas(hWnd);
}

void Editor::OnMouseMove(HWND hWnd, LPARAM lParam)
{
	if (!isDrawing || !drawingShape) return;

	long sx = 0, sy = 0;
	GetSceneMousePos(lParam, sx, sy);
	drawingShape->SetCoords(startX, startY, sx, sy);
	viewer.InvalidateCanvas(hWnd);
}

void Editor::OnLBUp(HWND hWnd, LPARAM lParam)
{
	if (!isDrawing) return;

	isDrawing = false;
	ReleaseCapture();
	viewer.SetPreviewShape(nullptr);

	long sx = 0, sy = 0;
	GetSceneMousePos(lParam, sx, sy);

	if (drawingShape)
	{
		drawingShape->SetCoords(startX, startY, sx, sy);

		if (currentToolId == IDM_TEXT)
		{
			drawingShape.reset();
			textEditor.Begin(hWnd, viewer,
				std::min(startX, sx), std::min(startY, sy),
				std::max(startX, sx), std::max(startY, sy), activeStyle.borderWidth);
			viewer.InvalidateCanvas(hWnd);
			return;
		}

		if (currentToolId != IDM_NODE && labs(sx - startX) < 3 && labs(sy - startY) < 3)
		{
			drawingShape.reset();
			viewer.InvalidateCanvas(hWnd);
			return;
		}

		viewer.AddShape(std::move(drawingShape));
		files.MarkDirty(hWnd);
	}

	viewer.InvalidateCanvas(hWnd);
}

void Editor::OnPaint(HWND hWnd) const
{
	viewer.Render(hWnd);
}

void Editor::OnInitMenuPopup(HWND hWnd) const
{
	HMENU hMenu = GetMenu(hWnd);
	if (!hMenu) return;

	for (const auto& tool : ToolRegistry::GetAll())
	{
		CheckMenuItem(hMenu, tool.cmdId,
			MF_BYCOMMAND | ((tool.cmdId == currentToolId) ? MF_CHECKED : MF_UNCHECKED));
	}

	CheckMenuItem(hMenu, IDM_NO_BORDER, MF_BYCOMMAND | (!activeStyle.hasBorder ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hMenu, IDM_NO_COLOR, MF_BYCOMMAND | (!activeStyle.hasFill ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hMenu, IDM_WIDTH_1, MF_BYCOMMAND | ((activeStyle.borderWidth == 1 && activeStyle.hasBorder) ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hMenu, IDM_WIDTH_3, MF_BYCOMMAND | ((activeStyle.borderWidth == 3 && activeStyle.hasBorder) ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hMenu, IDM_WIDTH_5, MF_BYCOMMAND | ((activeStyle.borderWidth == 5 && activeStyle.hasBorder) ? MF_CHECKED : MF_UNCHECKED));
}

bool Editor::OnCommand(HWND hWnd, WPARAM wParam)
{
	const UINT wmId = LOWORD(wParam);
	if (wmId == kInplaceEditCtrlId)
	{
		if (HIWORD(wParam) == EN_KILLFOCUS)
			FinishTextEdit(hWnd, true);
		return true;
	}
	if (wmId == kCmdTextCommit) { FinishTextEdit(hWnd, true); return true; }
	if (wmId == kCmdTextCancel) { FinishTextEdit(hWnd, false); return true; }

	FinishTextEdit(hWnd, true);

	if (ToolRegistry::IsToolId(wmId))
	{
		SelectTool(wmId, hWnd);
		return true;
	}

	switch (wmId)
	{
	case IDM_NEW:          files.New(hWnd, viewer); return true;
	case IDM_OPEN:         files.Open(hWnd, viewer); return true;
	case IDM_SAVE:         files.Save(hWnd, viewer); return true;
	case IDM_SAVE_AS:      files.SaveAs(hWnd, viewer); return true;

	case IDM_BORDER_COLOR: ChooseBorderColor(hWnd); return true;
	case IDM_COLOR:        ChooseFillColor(hWnd); return true;
	case IDM_NO_BORDER:    ToggleNoBorder(); return true;
	case IDM_NO_COLOR:     ToggleNoFill(); return true;
	case IDM_WIDTH_1:      SetBorderWidth(1); return true;
	case IDM_WIDTH_3:      SetBorderWidth(3); return true;
	case IDM_WIDTH_5:      SetBorderWidth(5); return true;
	}

	return false;
}

bool Editor::OnClose(HWND hWnd)
{
	FinishTextEdit(hWnd, true);
	return files.ConfirmDiscardChanges(hWnd, viewer);
}
