#pragma once

#include "Resource.h"
#include "shape.h"
#include "toolbar.h"
#include "viewer.h"
#include "files.h"
#include "text_editor.h"

class Editor
{
private:
	Toolbar toolbar;
	Viewer viewer;
	Files files;
	InplaceTextEditor textEditor;

	UINT currentToolId = IDM_LINE;
	std::unique_ptr<Shape> drawingShape;
	bool isDrawing = false;
	long startX = 0, startY = 0;

	ShapeStyle activeStyle = {};
	COLORREF customColors[16] = {};

	void GetSceneMousePos(LPARAM lParam, long& sx, long& sy) const;
	void SelectTool(UINT cmdId, HWND hWnd);
	void FinishTextEdit(HWND hWnd, bool commit);

	void ChooseBorderColor(HWND hWnd);
	void ChooseFillColor(HWND hWnd);
	void ToggleNoBorder();
	void ToggleNoFill();
	void SetBorderWidth(int width);

public:
	Editor() = default;
	~Editor() = default;

	Editor(const Editor&) = delete;
	Editor& operator=(const Editor&) = delete;

	bool IsTextEditing() const { return textEditor.IsActive(); }
	void OpenFile(HWND hWnd, const std::wstring& filePath);

	void OnCreate(HWND hWnd);
	void OnSize(HWND hWnd);
	LRESULT OnNotify(LPARAM lParam) const;

	void OnHScroll(HWND hWnd, WPARAM wParam);
	void OnVScroll(HWND hWnd, WPARAM wParam);
	void OnMouseWheel(HWND hWnd, WPARAM wParam);

	void OnLBDown(HWND hWnd, LPARAM lParam);
	void OnMouseMove(HWND hWnd, LPARAM lParam);
	void OnLBUp(HWND hWnd, LPARAM lParam);

	void OnPaint(HWND hWnd) const;
	void OnInitMenuPopup(HWND hWnd) const;
	bool OnCommand(HWND hWnd, WPARAM wParam);
	bool OnClose(HWND hWnd);
};
