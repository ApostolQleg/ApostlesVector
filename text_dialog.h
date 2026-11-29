#pragma once

class TextDialog
{
public:
	static bool Show(HWND hWndOwner, std::wstring& outText);
};
