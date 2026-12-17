/* win_shell_ext.h - Windows 11 modern context menu (IExplorerCommand) shell extension header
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

#include <guiddef.h>

// {7E3F6B4A-9D1C-4E58-B2A7-3C8F9D4E1A01}
static const CLSID CLSID_NVGTContextMenu = {
	0x7e3f6b4a, 0x9d1c, 0x4e58, { 0xb2, 0xa7, 0x3c, 0x8f, 0x9d, 0x4e, 0x1a, 0x01 }
};

#define NVGT_SHELL_CLSID_STR L"{7E3F6B4A-9D1C-4E58-B2A7-3C8F9D4E1A01}"
