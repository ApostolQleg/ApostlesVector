#include "pch.h"
#include "text_dialog.h"
#include "Resource.h"

constexpr int kTextDialogMaxLen = 1000;

static INT_PTR CALLBACK TextDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
	{
		SetWindowLongPtrW(hDlg, DWLP_USER, lParam);
		HWND hEdit = GetDlgItem(hDlg, IDC_TEXT_EDIT);
		SendMessageW(hEdit, EM_LIMITTEXT, kTextDialogMaxLen, 0);
		SetFocus(hEdit);
		return FALSE;
	}

	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDOK:
		{
			auto* pOutText = reinterpret_cast<std::wstring*>(GetWindowLongPtrW(hDlg, DWLP_USER));
			if (pOutText)
			{
				HWND hEdit = GetDlgItem(hDlg, IDC_TEXT_EDIT);
				const int len = GetWindowTextLengthW(hEdit);
				std::wstring raw(len, L'\0');
				if (len > 0)
					GetWindowTextW(hEdit, raw.data(), len + 1);

				pOutText->clear();
				pOutText->reserve(raw.size());
				for (wchar_t ch : raw)
				{
					if (ch != L'\r')
						*pOutText += ch;
				}
			}
			EndDialog(hDlg, IDOK);
			return TRUE;
		}

		case IDCANCEL:
			EndDialog(hDlg, IDCANCEL);
			return TRUE;
		}
		break;
	}
	return FALSE;
}

bool TextDialog::Show(HWND hWndOwner, std::wstring& outText)
{
	outText.clear();
	auto hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hWndOwner, GWLP_HINSTANCE));
	const INT_PTR res = DialogBoxParamW(
		hInst,
		MAKEINTRESOURCEW(IDD_TEXT_DIALOG),
		hWndOwner,
		TextDialogProc,
		reinterpret_cast<LPARAM>(&outText));

	return (res == IDOK && !outText.empty());
}
