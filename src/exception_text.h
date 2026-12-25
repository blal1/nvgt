/* exception_text.h - the text of an exception, without paths of the computer that built NVGT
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
#include <Poco/Exception.h>

// Poco's assertions end with the source file that contains them, such as: in file "C:\\build\\Poco\\Path.cpp", line 12. Removes that, but not a filename that is part of the message for another reason.
inline std::string without_source_location(std::string text) {
	static const std::string begin = " in file \"", end = "\", line ";
	for (size_t start = text.find(begin); start != std::string::npos; start = text.find(begin, start)) {
		const size_t path = start + begin.size(), path_end = text.find('"', path);
		if (path_end == std::string::npos) break;
		const size_t dot = text.rfind('.', path_end);
		const std::string extension = dot == std::string::npos || dot < path ? "" : text.substr(dot + 1, path_end - dot - 1);
		size_t last = path_end + end.size();
		if (text.compare(path_end, end.size(), end) != 0 || extension != "cpp" && extension != "h" && extension != "c" && extension != "cc" && extension != "hpp" && extension != "inl") {
			start = path_end;
			continue;
		}
		while (last < text.size() && text[last] >= '0' && text[last] <= '9') last++;
		text.erase(start, last - start);
	}
	return text;
}
inline std::string exception_text(const Poco::Exception& e) { return without_source_location(e.displayText()); }
