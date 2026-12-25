/* last_error.h - the reason why the last function failed, for get_last_error() and get_last_error_text()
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
#include <exception>
#include <stdexcept>
#include <string>
#include "nvgt_plugin.h" // last_error_code

struct last_error {
	int code = LAST_ERROR_NONE;
	std::string text;
};

/*
 * Every thread has its own last error. The rules, which are also those that scripts are told:
 * - A function that fails without throwing calls one of the functions below. An exception that reaches the script is recorded by TranslateException, so don't record it before throwing.
 * - A function that succeeds changes nothing.
 * - An answer isn't a failure, such as false from file_exists or an empty string at the end of a file.
 * - Using an object that isn't open or loaded isn't recorded, as that would replace the reason why it couldn't be opened.
 * These allocate memory, so don't call them from the audio thread.
*/
int get_system_error(); // GetLastError() on Windows, errno elsewhere.
void clear_system_error();
void set_last_error(int code, const std::string& text);
void set_last_error(const last_error& error);
// Uses the type of the exception, and the message of the system if a subject such as a filename is given and the exception carries a system error.
void set_last_error(const std::exception& e, const std::string& subject = "");
// Takes a value of GetLastError() or WSAGetLastError() on Windows and of errno elsewhere. If it is 0, fallback becomes the reason.
void set_last_system_error(int system_error, const std::string& subject, const std::string& fallback = "", int fallback_code = LAST_ERROR_UNKNOWN);
// For a function of SDL that has just failed. Call clear_system_error() before that function, as SDL itself only gives a text.
void set_last_sdl_error(const std::string& subject, int fallback_code = LAST_ERROR_UNKNOWN);
// Calls a function of SDL that returns false or null on failure, and records the reason of a failure.
template <class T> auto check_sdl(const std::string& subject, T call) {
	clear_system_error();
	auto result = call();
	if (!result) set_last_sdl_error(subject);
	return result;
}
last_error describe_exception(const std::exception& e, const std::string& subject = "");
last_error peek_last_error();
void clear_last_error(); // For a thread that begins to run something else.
unsigned int last_error_count(); // How many errors this thread has recorded, to know whether something that was called did.
int get_sdl_system_error(); // The system error behind SDL_GetError(), or 0 if there is none.

// For failures that throw and deserve a code of their own.
class error_code_exception : public std::runtime_error {
public:
	const int code;
	error_code_exception(int code, const std::string& text) : std::runtime_error(text), code(code) {}
};

void RegisterLastError(asIScriptEngine* engine);
