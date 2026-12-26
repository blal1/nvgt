/* message_box.h - the parts of message boxes that don't depend on a system
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

#pragma once
#include <string>
#include <utility>
#include <vector>

struct message_box_button {
	std::string text; // An ampersand precedes the shortcut, && is an ampersand.
	int id;
	bool is_default, is_cancel;
};

std::string message_box_button_text(const std::string& label, char marker); // Converts the name of a button to the syntax of the system, where marker precedes the shortcut and is written twice to show it. If marker is 0, the shortcut is only removed.
std::string message_box_button_shortcut(const std::string& label); // Returns the character that is the shortcut, or an empty string.
void message_box_add_shortcuts(std::vector<message_box_button>& buttons); // Gives the buttons that have no shortcut the first letter of their name, if no other button uses it.
int message_box_cancel_result(const std::vector<message_box_button>& buttons); // The result of a dialog that was closed without pressing a button.
std::string message_box_translate_button(const std::string& name, const std::vector<std::string>& locales); // Translates OK, Cancel, Yes, No or Close to the first known language of the list, whose items look like en or en-US.

// The commands of zenity and kdialog. Those that return arguments return none if the program can't show such a message box, and those that read a result return false if the program failed.
extern const std::vector<std::pair<std::string, std::string>> g_zenity_environment;
std::vector<std::string> zenity_message_box_command(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags, const std::string& icon_option);
bool zenity_message_box_result(int exit_code, std::string output, const std::vector<message_box_button>& buttons, int& result);
std::vector<std::string> kdialog_message_box_command(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags);
bool kdialog_message_box_result(int exit_code, const std::string& output, const std::vector<message_box_button>& buttons, int& result);
std::string escape_dialog_label(const std::string& text, bool escape_underscores);
std::string escape_qt_text(const std::string& text); // For kdialog, before the above.
