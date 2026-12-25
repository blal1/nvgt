/* InputBox.h - text input and text display dialogs for Windows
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

#pragma once

#include <windows.h>
#include <string>

enum class InputBoxResult { accepted, canceled, failed };
// In the names of the buttons, an ampersand precedes the shortcut.
// Lets the user edit text, which is only changed if they accept the dialog.
InputBoxResult InputBox(const std::wstring& caption, const std::wstring& prompt, std::wstring& text, const std::wstring& ok_button, const std::wstring& cancel_button, HWND owner = nullptr);
// Shows text in a read only field, returns false if the dialog couldn't be shown.
bool InfoBox(const std::wstring& caption, const std::wstring& prompt, const std::wstring& text, const std::wstring& close_button, HWND owner = nullptr);
