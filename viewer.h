#pragma once

#include "shape.h"

constexpr int kSceneWidth = 2000;
constexpr int kSceneHeight = 2000;

class Viewer
{
private:
	std::vector<std::unique_ptr<Shape>> shapes;
	const Shape* previewShape = nullptr;

	int scrollX = 0;
	int scrollY = 0;
	int topOffset = 0;

	void HandleScroll(HWND hWnd, int barType, WPARAM wParam, int& scrollPos, int pageSize, int maxSize);

public:
	Viewer() = default;
	~Viewer() = default;

	Viewer(const Viewer&) = delete;
	Viewer& operator=(const Viewer&) = delete;

	void SetTopOffset(int offset) { topOffset = offset; }
	int GetTopOffset() const { return topOffset; }

	void SetPreviewShape(const Shape* shape) { previewShape = shape; }

	void AddShape(std::unique_ptr<Shape> shape);
	void Clear();

	int GetCount() const { return static_cast<int>(shapes.size()); }
	Shape* GetShape(int index) const;

	void UpdateScrollBars(HWND hWnd);
	void OnHScroll(HWND hWnd, WPARAM wParam);
	void OnVScroll(HWND hWnd, WPARAM wParam);
	void OnMouseWheel(HWND hWnd, WPARAM wParam);

	void ScreenToScene(long clientX, long clientY, long& sceneX, long& sceneY, bool clampToScene = true) const;
	void SceneToClient(long sceneX, long sceneY, long& clientX, long& clientY) const;
	void InvalidateCanvas(HWND hWnd) const;

	void Render(HWND hWnd) const;
};
