/* InputBox.cpp - text input and text display dialogs for Windows
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2026 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

#ifndef UNICODE
#define UNICODE
#endif
#include "InputBox.h"
#include <algorithm>

namespace {
const int id_text = 100;

struct dialog_data {
	const std::wstring& caption;
	const std::wstring& prompt;
	std::wstring& text;
	bool read_only;
	const std::wstring& ok_button; // Not used if read_only is true.
	const std::wstring& cancel_button;
	HFONT font = nullptr;
};

HWND add_control(HWND dialog, const dialog_data& data, const wchar_t* type, const wchar_t* text, DWORD style, DWORD ex_style, int id, int x, int y, int width, int height) {
	HWND control = CreateWindowExW(ex_style, type, text, style | WS_CHILD | WS_VISIBLE, x, y, width, height, dialog, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
	if (control && data.font) SendMessageW(control, WM_SETFONT, (WPARAM)data.font, FALSE);
	return control;
}

// The controls are created in the order in which the tab key goes through them. Screen readers take the label that precedes a text field as its name.
bool create_controls(HWND dialog, dialog_data& data) {
	NONCLIENTMETRICSW metrics = {};
	metrics.cbSize = sizeof(metrics);
	if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0)) data.font = CreateFontIndirectW(&metrics.lfMessageFont);
	RECT area = {0, 0, 640, 480}, label = {};
	MONITORINFO monitor = {};
	monitor.cbSize = sizeof(monitor);
	if (GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &monitor)) area = monitor.rcWork;
	int dpi = 96;
	if (HDC dc = GetDC(dialog)) {
		dpi = GetDeviceCaps(dc, LOGPIXELSY);
		label.right = std::min<int>(MulDiv(480, dpi, 96), (area.right - area.left) * 3 / 4);
		HGDIOBJ previous = data.font ? SelectObject(dc, data.font) : nullptr;
		DrawTextW(dc, data.prompt.c_str(), -1, &label, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS);
		if (previous) SelectObject(dc, previous);
		ReleaseDC(dialog, dc);
	}
	auto scale = [dpi](int size) { return MulDiv(size, dpi, 96); };
	const int margin = scale(12), button_width = scale(88), button_height = scale(28);
	const int width = std::min<int>(scale(480), (area.right - area.left) * 3 / 4);
	const int label_height = std::min<int>(label.bottom, (area.bottom - area.top) / 3), text_height = data.read_only ? scale(200) : scale(26);
	int y = margin;
	if (!add_control(dialog, data, L"static", data.prompt.c_str(), SS_LEFT | SS_NOPREFIX, 0, -1, margin, y, width, label_height)) return false;
	y += label_height + scale(6);
	DWORD style = WS_TABSTOP | (data.read_only ? ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL : ES_AUTOHSCROLL);
	HWND text = add_control(dialog, data, L"edit", L"", style, WS_EX_CLIENTEDGE, id_text, margin, y, width, text_height);
	if (!text) return false;
	SendMessageW(text, EM_SETLIMITTEXT, 0, 0); // No limit, instead of 32767 characters.
	SetWindowTextW(text, data.text.c_str());
	y += text_height + margin;
	int x = margin + width - button_width;
	if (!add_control(dialog, data, L"button", data.cancel_button.c_str(), WS_TABSTOP | (data.read_only ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), 0, IDCANCEL, x, y, button_width, button_height)) return false;
	if (!data.read_only) {
		HWND ok = add_control(dialog, data, L"button", data.ok_button.c_str(), WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDOK, x - button_width - scale(8), y, button_width, button_height);
		if (!ok) return false;
		SetWindowPos(ok, text, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); // OK is before cancel.
	}
	SendMessageW(dialog, DM_SETDEFID, data.read_only ? IDCANCEL : IDOK, 0);
	RECT frame = {0, 0, width + margin * 2, y + button_height + margin};
	AdjustWindowRectEx(&frame, (DWORD)GetWindowLongPtrW(dialog, GWL_STYLE), FALSE, (DWORD)GetWindowLongPtrW(dialog, GWL_EXSTYLE));
	const int frame_width = frame.right - frame.left, frame_height = frame.bottom - frame.top;
	SetWindowPos(dialog, nullptr, (area.left + area.right - frame_width) / 2, std::max<int>(area.top, (area.top + area.bottom - frame_height) / 2), frame_width, frame_height, SWP_NOZORDER | SWP_NOACTIVATE);
	SetWindowTextW(dialog, data.caption.c_str());
	SetForegroundWindow(dialog);
	SetFocus(text);
	if (data.read_only) SendMessageW(text, EM_SETSEL, 0, 0);
	else SendMessageW(text, EM_SETSEL, 0, -1);
	return true;
}

INT_PTR CALLBACK dialog_proc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam) {
	dialog_data* data = (dialog_data*)GetWindowLongPtrW(dialog, DWLP_USER);
	switch (message) {
		case WM_INITDIALOG:
			SetWindowLongPtrW(dialog, DWLP_USER, lparam);
			if (!create_controls(dialog, *(dialog_data*)lparam)) EndDialog(dialog, -1);
			return FALSE; // The focus is already set.
		case WM_COMMAND:
			if (LOWORD(wparam) == IDOK && !data->read_only) {
				HWND text = GetDlgItem(dialog, id_text);
				std::wstring value(GetWindowTextLengthW(text) + 1, L'\0');
				value.resize(GetWindowTextW(text, value.data(), (int)value.size()));
				data->text = std::move(value);
				EndDialog(dialog, IDOK);
				return TRUE;
			} else if (LOWORD(wparam) == IDCANCEL || LOWORD(wparam) == IDOK) {
				EndDialog(dialog, IDCANCEL);
				return TRUE;
			}
			break;
	}
	return FALSE;
}

INT_PTR show(dialog_data& data, HWND owner) {
	struct {
		DLGTEMPLATE dialog;
		WORD menu, type, title;
	} description = {};
	description.dialog.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME;
	INT_PTR result = DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &description.dialog, owner, dialog_proc, (LPARAM)&data);
	if (data.font) DeleteObject(data.font);
	return result;
}
}

InputBoxResult InputBox(const std::wstring& caption, const std::wstring& prompt, std::wstring& text, const std::wstring& ok_button, const std::wstring& cancel_button, HWND owner) {
	dialog_data data = {caption, prompt, text, false, ok_button, cancel_button};
	INT_PTR result = show(data, owner);
	return result == IDOK ? InputBoxResult::accepted : result == IDCANCEL ? InputBoxResult::canceled : InputBoxResult::failed;
}

bool InfoBox(const std::wstring& caption, const std::wstring& prompt, const std::wstring& text, const std::wstring& close_button, HWND owner) {
	std::wstring lines; // The control only breaks lines at \r\n.
	lines.reserve(text.size());
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) lines += L'\r';
		lines += text[i];
	}
	dialog_data data = {caption, prompt, lines, true, close_button, close_button};
	return show(data, owner) == IDCANCEL;
}
