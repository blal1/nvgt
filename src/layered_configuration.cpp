/* layered_configuration.cpp - settings from files in several formats, defaults and command line arguments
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

// This has the features of Poco::Util::LayeredConfiguration but not its code. Poco's classes for the formats can't be used with files from anywhere: properties files can include any other file, values are expanded with those of other keys, and each format has other rules for arrays, for errors and for saving. Poco's parsers for json and xml are used.
#include <cmath>
#include <cstring>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#include <Poco/Ascii.h>
#include <Poco/Exception.h>
#include <Poco/FileStream.h>
#include <Poco/Format.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>
#include <Poco/JSONString.h>
#include <Poco/NumberFormatter.h>
#include <Poco/NumberParser.h>
#include <Poco/SAX/Attributes.h>
#include <Poco/SAX/DefaultHandler.h>
#include <Poco/SAX/SAXException.h>
#include <Poco/SAX/SAXParser.h>
#include <Poco/StreamCopier.h>
#include <Poco/String.h>
#include <angelscript.h>
#include <scriptarray.h>
#include "last_error.h"
#include "layered_configuration.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h"
using namespace Poco;

static const size_t max_key_length = 1000; // This also limits how deeply the sections of a file can be nested, and what a small file can grow to in memory.
static const unsigned int max_array_index = 65535; // As one key such as list[4000000000] would otherwise fill the memory when saving.

struct configuration_value {
	std::string text;
	bool literal = false; // A number or a boolean, which json writes without quotes.
};
typedef std::map<std::string, configuration_value> configuration_values;
enum configuration_layer {
	CONFIGURATION_DEFAULTS,
	CONFIGURATION_SETTINGS,
	CONFIGURATION_OVERRIDES,
	CONFIGURATION_LAYER_COUNT
};

static void check_key(const std::string& key) {
	if (key.empty()) throw InvalidArgumentException("the key of a setting is empty");
	if (key.size() > max_key_length) throw InvalidArgumentException("the key of a setting is too long or nested too deeply", key.substr(0, 50) + "...");
}
static void store(configuration_values& values, const std::string& key, const std::string& text, bool literal = false) {
	check_key(key);
	values[key] = {text, literal};
}
// Calls func with each key that is in a section or array but not the key of that name itself, until func returns false. It may erase the key that it gets.
template <class F> static void for_each_below(configuration_values& values, const std::string& section, F&& func) {
	for (const char* separator : {".", "["}) {
		const std::string prefix = section.empty() ? "" : section + separator;
		for (auto it = values.lower_bound(prefix); it != values.end() && it->first.compare(0, prefix.size(), prefix) == 0;) {
			auto current = it++;
			if (!func(current)) return;
		}
		if (section.empty()) return;
	}
}

static std::vector<std::string> split_lines(const std::string& data) {
	std::vector<std::string> lines(1);
	for (size_t i = 0; i < data.size(); i++) {
		if (data[i] == '\r' || data[i] == '\n') {
			if (data[i] == '\r' && i + 1 < data.size() && data[i + 1] == '\n') i++;
			lines.emplace_back();
		} else lines.back() += data[i];
	}
	return lines;
}
static void parse_ini(const std::string& data, configuration_values& values) {
	std::string section;
	const std::vector<std::string> lines = split_lines(data);
	for (size_t n = 0; n < lines.size(); n++) {
		const std::string line = trim(lines[n]);
		if (line.empty() || line[0] == ';' || line[0] == '#') continue;
		if (line[0] == '[') {
			size_t end = line.find(']');
			while (end != std::string::npos) { // The name of a section can contain an index such as [player[0]], and a comment can follow.
				const std::string rest = trim(line.substr(end + 1));
				if (rest.empty() || rest[0] == ';' || rest[0] == '#') break;
				end = line.find(']', end + 1);
			}
			if (end == std::string::npos) throw SyntaxException(format("line %z of the ini data is not a valid section", n + 1));
			section = trim(line.substr(1, end - 1));
			continue;
		}
		const size_t equals = line.find('=');
		const std::string key = trim(line.substr(0, equals));
		if (equals == std::string::npos || key.empty()) throw SyntaxException(format("line %z of the ini data has no key and value", n + 1));
		std::string value = trim(line.substr(equals + 1));
		if (value.size() > 1 && value.front() == '"' && value.back() == '"') value = value.substr(1, value.size() - 2);
		store(values, section.empty() ? key : section + "." + key, value);
	}
}
static void parse_properties(const std::string& data, configuration_values& values) {
	const std::vector<std::string> lines = split_lines(data);
	for (size_t n = 0; n < lines.size(); n++) {
		std::string line = trimLeft(lines[n]);
		if (line.empty() || line[0] == '#' || line[0] == '!') continue;
		std::string text[2]; // Key and value.
		size_t kept = 0; // How much of the text can't be trimmed because of an escaped character.
		int part = 0;
		for (size_t i = 0; i < line.size(); i++) {
			char c = line[i];
			if (c == '\\') {
				if (++i >= line.size()) { // The value continues on the next line.
					if (++n >= lines.size()) break;
					line = trimLeft(lines[n]);
					i = size_t(-1);
					continue;
				}
				switch (line[i]) {
					case 't': c = '\t'; break;
					case 'r': c = '\r'; break;
					case 'n': c = '\n'; break;
					case 'f': c = '\f'; break;
					default: c = line[i];
				}
				text[part] += c;
				kept = text[part].size();
			} else if (part == 0 && (c == '=' || c == ':')) {
				part = 1;
				kept = 0;
				text[0] = trim(text[0]);
			} else if (!text[part].empty() || !Ascii::isSpace(c)) text[part] += c;
		}
		while (text[part].size() > kept && Ascii::isSpace(text[part].back())) text[part].pop_back();
		store(values, text[0], text[1]);
	}
}

static void flatten_json(const Dynamic::Var& value, const std::string& key, configuration_values& values) {
	if (key.size() > max_key_length) check_key(key);
	if (value.isEmpty()) return; // A null is the same as no value.
	if (value.type() == typeid(JSON::Object::Ptr)) {
		const JSON::Object::Ptr& object = value.extract<JSON::Object::Ptr>();
		for (const auto& member : *object) flatten_json(member.second, key.empty() ? member.first : key + "." + member.first, values);
	} else if (value.type() == typeid(JSON::Array::Ptr)) {
		const JSON::Array::Ptr& array = value.extract<JSON::Array::Ptr>();
		for (unsigned int i = 0; i < array->size(); i++) flatten_json(array->get(i), key + "[" + NumberFormatter::format(i) + "]", values);
	} else store(values, key, value.convert<std::string>(), !value.isString());
}
static void parse_json(const std::string& data, configuration_values& values) {
	JSON::Parser parser;
	parser.setDepth(max_json_depth);
	const Dynamic::Var result = parser.parse(data);
	if (result.type() != typeid(JSON::Object::Ptr)) throw SyntaxException("the json data of a configuration must be an object");
	flatten_json(result, "", values);
}

// Turns elements and attributes into keys. Problems are remembered until the end because an exception can't pass through expat.
class configuration_xml_handler : public XML::DefaultHandler {
	struct element {
		std::string key, text;
		std::map<std::string, unsigned int> names; // Of the children, to number those that have the same.
		bool has_children = false;
	};
	std::vector<element> stack;
	configuration_values& values;
	void add(const std::string& key, const std::string& text) {
		if (key.empty() || key.size() > max_key_length) failed = true;
		else values[key] = {text, false};
	}
	// An element is only known to be the first of several once the second one begins.
	void number_first(const std::string& key) {
		configuration_values moved;
		auto move = [&](configuration_values::iterator it) {
			auto node = values.extract(it);
			node.key().insert(key.size(), "[0]");
			if (node.key().size() > max_key_length) failed = true;
			moved.insert(std::move(node));
			return true;
		};
		auto it = values.find(key);
		if (it != values.end()) move(it);
		for_each_below(values, key, move);
		values.merge(moved);
	}
public:
	bool failed = false;
	configuration_xml_handler(configuration_values& values) : values(values) {}
	void startElement(const XML::XMLString& uri, const XML::XMLString& local_name, const XML::XMLString& qname, const XML::Attributes& attributes) override {
		if (failed) return;
		element e;
		if (!stack.empty()) { // The name of the root doesn't matter.
			element& parent = stack.back();
			const std::string& name = qname.empty() ? local_name : qname;
			e.key = parent.key.empty() ? name : parent.key + "." + name;
			const unsigned int index = parent.names[name]++;
			if (index == 1) number_first(e.key);
			if (index > 0) e.key += "[" + NumberFormatter::format(index) + "]";
			parent.has_children = true;
			if (e.key.size() > max_key_length) {
				failed = true;
				return;
			}
		}
		for (int i = 0; i < attributes.getLength(); i++) {
			const std::string& name = attributes.getQName(i).empty() ? attributes.getLocalName(i) : attributes.getQName(i);
			add(e.key.empty() ? name : e.key + "." + name, attributes.getValue(i));
			e.has_children = true;
		}
		stack.push_back(std::move(e));
	}
	void endElement(const XML::XMLString& uri, const XML::XMLString& local_name, const XML::XMLString& qname) override {
		if (failed || stack.empty()) return;
		const element& e = stack.back();
		if (stack.size() > 1) {
			const std::string text = e.has_children ? trim(e.text) : e.text;
			if (!e.has_children || !text.empty()) add(e.key, text);
		}
		stack.pop_back();
	}
	void characters(const XML::XMLChar ch[], int start, int length) override {
		if (!failed && !stack.empty()) stack.back().text.append(ch + start, length);
	}
};
static void parse_xml(const std::string& data, configuration_values& values) {
	configuration_xml_handler handler(values);
	XML::SAXParser parser;
	parser.setFeature(XML::XMLReader::FEATURE_NAMESPACES, false);
	parser.setFeature(XML::XMLReader::FEATURE_EXTERNAL_GENERAL_ENTITIES, false); // So that a file can't read others.
	parser.setFeature(XML::XMLReader::FEATURE_EXTERNAL_PARAMETER_ENTITIES, false);
	parser.setContentHandler(&handler);
	parser.parseString(data);
	if (handler.failed) throw SyntaxException("the xml data has too long or too deeply nested names");
}

static void refuse_key(const std::string& key, const std::string& format_name) { throw InvalidArgumentException("a setting can't be saved as " + format_name, key); }
static std::string write_ini(const configuration_values& values) {
	std::map<std::string, std::string> sections; // The one without a name comes first, as it must.
	for (const auto& [key, value] : values) {
		const size_t dot = key.rfind('.');
		const std::string section = dot == std::string::npos ? "" : key.substr(0, dot), name = dot == std::string::npos ? key : key.substr(dot + 1);
		if (name.empty() || strchr(";#[", name[0]) || name.find('=') != std::string::npos || trim(name) != name || trim(section) != section || (dot != std::string::npos && section.empty()) || key.find_first_of("\r\n") != std::string::npos || value.text.find_first_of("\r\n") != std::string::npos) refuse_key(key, "ini");
		for (size_t end = section.find(']'); end != std::string::npos; end = section.find(']', end + 1)) { // Where reading would find the end of the name too early.
			const std::string rest = trim(section.substr(end + 1));
			if (!rest.empty() && strchr(";#", rest[0])) refuse_key(key, "ini");
		}
		const bool quote = trim(value.text) != value.text || (value.text.size() > 1 && value.text.front() == '"' && value.text.back() == '"');
		sections[section] += name + " = " + (quote ? "\"" + value.text + "\"" : value.text) + "\n";
	}
	std::string result;
	for (const auto& [section, text] : sections) {
		if (!section.empty()) result += (result.empty() ? "[" : "\n[") + section + "]\n";
		result += text;
	}
	return result;
}
static std::string write_properties(const configuration_values& values) {
	std::string result;
	for (const auto& [key, value] : values) {
		if (key[0] == '#' || key[0] == '!' || key.find_first_of("=:\\\r\n") != std::string::npos || trim(key) != key) refuse_key(key, "properties");
		result += key + " = ";
		for (size_t i = 0; i < value.text.size(); i++) {
			const char c = value.text[i];
			switch (c) {
				case '\t': result += "\\t"; break;
				case '\r': result += "\\r"; break;
				case '\n': result += "\\n"; break;
				case '\f': result += "\\f"; break;
				case '\\': result += "\\\\"; break;
				default:
					if (Ascii::isSpace(c) && (i == 0 || i + 1 == value.text.size())) result += '\\';
					result += c;
			}
		}
		result += "\n";
	}
	return result;
}

// Settings as a tree, for the formats that are written as one.
struct configuration_node {
	const configuration_value* value = nullptr;
	std::map<std::string, configuration_node> members;
	std::map<unsigned int, configuration_node> elements;
};
static configuration_node build_tree(const configuration_values& values, const std::string& format_name) {
	configuration_node root;
	for (const auto& [key, value] : values) {
		configuration_node* node = &root;
		size_t start = 0;
		while (true) {
			const size_t dot = key.find('.', start);
			std::string name = key.substr(start, dot == std::string::npos ? dot : dot - start);
			std::vector<unsigned int> indexes;
			while (name.size() > 2 && name.back() == ']') {
				const size_t bracket = name.rfind('[');
				unsigned int index;
				if (bracket == std::string::npos || name.size() - bracket > 7 || name.find_first_not_of("0123456789", bracket + 1) != name.size() - 1 || !NumberParser::tryParseUnsigned(name.substr(bracket + 1, name.size() - bracket - 2), index) || index > max_array_index) refuse_key(key, format_name);
				indexes.insert(indexes.begin(), index);
				name.resize(bracket);
			}
			node = &node->members[name];
			for (unsigned int index : indexes) node = &node->elements[index];
			if (dot == std::string::npos) break;
			start = dot + 1;
		}
		node->value = &value;
	}
	return root;
}
static void write_json_node(const configuration_node& node, const std::string& key, size_t indent, std::string& result) {
	if ((node.value != nullptr) + !node.members.empty() + !node.elements.empty() > 1) refuse_key(key, "json, because it is also a section or an array");
	const std::string line = "\n" + std::string(indent + 1, '\t');
	if (node.value) result += node.value->literal ? node.value->text : toJSON(node.value->text);
	else if (!node.elements.empty()) {
		unsigned int next = 0;
		result += "[";
		for (const auto& [index, element] : node.elements) {
			for (; next <= index; next++) {
				result += (next ? "," : "") + line;
				if (next < index) result += "null";
			}
			write_json_node(element, key + "[" + NumberFormatter::format(index) + "]", indent + 1, result);
		}
		result += "\n" + std::string(indent, '\t') + "]";
	} else {
		bool first = true;
		result += "{";
		for (const auto& [name, member] : node.members) {
			result += (first ? "" : ",") + line + toJSON(name) + ": ";
			write_json_node(member, key.empty() ? name : key + "." + name, indent + 1, result);
			first = false;
		}
		result += (first ? "" : "\n" + std::string(indent, '\t')) + "}";
	}
}
static void write_xml_node(const configuration_node& node, const std::string& name, const std::string& key, size_t indent, std::string& result) {
	bool valid = !name.empty() && !Ascii::isDigit(name[0]) && name[0] != '-';
	for (char c : name) valid = valid && (Ascii::isAlphaNumeric(c) || c == '_' || c == '-' || (unsigned char)c >= 0x80);
	if (!valid) refuse_key(key, "xml");
	const std::string margin(indent, '\t');
	if (!node.elements.empty()) {
		if (node.value || !node.members.empty()) refuse_key(key, "xml, because it is also an array");
		unsigned int next = 0;
		for (const auto& [index, element] : node.elements) {
			if (index != next++ || !element.elements.empty()) refuse_key(key, "xml, because of the indexes of the array");
			write_xml_node(element, name, key, indent, result);
		}
		return;
	}
	result += margin + "<" + name + ">";
	if (node.value) {
		for (char c : node.value->text) {
			switch (c) {
				case '&': result += "&amp;"; break;
				case '<': result += "&lt;"; break;
				case '>': result += "&gt;"; break;
				case '\r': result += "&#13;"; break;
				default:
					if ((unsigned char)c < 0x20 && c != '\t' && c != '\n') refuse_key(key, "xml, because of a control character");
					result += c;
			}
		}
	}
	if (!node.members.empty()) {
		result += "\n";
		for (const auto& [member_name, member] : node.members) write_xml_node(member, member_name, key + "." + member_name, indent + 1, result);
		result += margin;
	}
	result += "</" + name + ">\n";
}

static std::string resolve_format(const std::string& format_name, const std::string& filename) {
	std::string result = toLower(format_name);
	if (result.empty()) {
		const size_t dot = filename.find_last_of("./\\");
		if (dot != std::string::npos && filename[dot] == '.') result = toLower(filename.substr(dot + 1));
	}
	if (result != "ini" && result != "properties" && result != "json" && result != "xml") throw InvalidArgumentException("the format of a configuration must be ini, properties, json or xml", result);
	return result;
}
static configuration_values parse_configuration(const std::string& data, const std::string& format_name) {
	configuration_values values;
	const std::string text = data.compare(0, 3, "\xef\xbb\xbf") == 0 ? data.substr(3) : data;
	if (format_name == "ini") parse_ini(text, values);
	else if (format_name == "properties") parse_properties(text, values);
	else if (format_name == "json") parse_json(text, values);
	else parse_xml(text, values);
	return values;
}

class layered_configuration : public RefCountedObject {
	mutable std::mutex mutex;
	mutable configuration_values layers[CONFIGURATION_LAYER_COUNT];
	static void check_layer(int layer) {
		if (layer < 0 || layer >= CONFIGURATION_LAYER_COUNT) throw InvalidArgumentException("no such layer of a configuration");
	}
	static bool remove_from(configuration_values& values, const std::string& key) {
		const size_t before = values.size();
		values.erase(key);
		for_each_below(values, key, [&](configuration_values::iterator it) {
			values.erase(it);
			return true;
		});
		return values.size() != before;
	}
	bool find(const std::string& key, std::string& text) const {
		std::lock_guard<std::mutex> l(mutex);
		for (int i = CONFIGURATION_LAYER_COUNT - 1; i >= 0; i--) {
			auto it = layers[i].find(key);
			if (it == layers[i].end()) continue;
			text = it->second.text;
			return true;
		}
		return false;
	}
	void set_value(const std::string& key, const std::string& text, bool literal, int layer) {
		check_layer(layer);
		std::lock_guard<std::mutex> l(mutex);
		store(layers[layer], key, text, literal);
		if (layer == CONFIGURATION_SETTINGS) layers[CONFIGURATION_OVERRIDES].erase(key); // Otherwise the change would have no effect until the next start.
	}
	static bool parse_double(const std::string& text, double& value) { return text.find(',') == std::string::npos && NumberParser::tryParseFloat(trim(text), value) && std::isfinite(value); } // Poco would skip commas.
public:
	void load_string(const std::string& data, const std::string& format_name, int layer) {
		check_layer(layer);
		configuration_values values = parse_configuration(data, resolve_format(format_name, ""));
		std::lock_guard<std::mutex> l(mutex);
		for (auto& [key, value] : values) layers[layer][key] = std::move(value);
	}
	bool load(const std::string& filename, const std::string& format_name, int layer) {
		check_layer(layer);
		const std::string actual_format = resolve_format(format_name, filename);
		std::string data;
		try {
			FileInputStream file(filename);
			if (file.good()) StreamCopier::copyToString(file, data);
			if (file.bad() || data.empty() && file.fail() && !file.eof()) {
				set_last_error(LAST_ERROR_READ, filename + ": the file can't be read");
				return false;
			}
		} catch (FileException& e) {
			set_last_error(e, filename);
			return false;
		}
		load_string(data, actual_format, layer);
		return true;
	}
	CScriptArray* load_arguments(const CScriptArray& arguments) {
		std::vector<std::string> others;
		bool options = true;
		std::lock_guard<std::mutex> l(mutex);
		for (uint32_t i = 0; i < arguments.GetSize(); i++) {
			const std::string& argument = *(const std::string*)arguments.At(i);
			if (options && argument == "--") {
				options = false;
				continue;
			}
			const size_t equals = argument.find('=');
			const std::string key = argument.compare(0, 2, "--") == 0 ? argument.substr(2, equals == std::string::npos ? equals : equals - 2) : "";
			if (!options || key.empty()) others.push_back(argument);
			else if (equals == std::string::npos) store(layers[CONFIGURATION_OVERRIDES], key, "true", true);
			else store(layers[CONFIGURATION_OVERRIDES], key, argument.substr(equals + 1));
		}
		return vector_to_scriptarray(others, "string");
	}
	std::string to_string(const std::string& format_name) const {
		const std::string actual_format = resolve_format(format_name, "");
		std::lock_guard<std::mutex> l(mutex);
		const configuration_values& values = layers[CONFIGURATION_SETTINGS];
		if (actual_format == "ini") return write_ini(values);
		if (actual_format == "properties") return write_properties(values);
		const configuration_node root = build_tree(values, actual_format);
		std::string result;
		if (actual_format == "json") {
			write_json_node(root, "", 0, result);
			return result + "\n";
		}
		write_xml_node(root, "config", "config", 0, result);
		return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" + result;
	}
	bool save(const std::string& filename, const std::string& format_name) const {
		const std::string data = to_string(resolve_format(format_name, filename));
		// Everything is written to another file first, so that the settings aren't lost if the disk is full or the computer turns off.
		const std::string temporary = filename + ".tmp";
		try {
			const std::filesystem::path target((const char8_t*)filename.c_str()), source((const char8_t*)temporary.c_str());
			std::error_code error;
			{
				FileOutputStream file(temporary);
				if (!file.good()) {
					set_last_error(LAST_ERROR_WRITE, temporary + ": the file can't be written");
					return false;
				}
				const auto status = std::filesystem::status(target, error);
				if (!error && std::filesystem::exists(status)) std::filesystem::permissions(source, status.permissions(), error); // A private file stays private.
				file.write(data.data(), data.size());
				file.close();
				error.clear();
				if (!file.good()) error = std::make_error_code(std::errc::io_error);
			}
			if (!error) std::filesystem::rename(source, target, error);
			if (!error) return true;
			if (error.category() == std::system_category()) set_last_system_error(error.value(), filename, "", LAST_ERROR_WRITE);
			else set_last_error(LAST_ERROR_WRITE, filename + ": the file can't be written");
			std::filesystem::remove(source, error);
		} catch (IOException& e) {
			set_last_error(e, temporary);
		} catch (std::filesystem::filesystem_error& e) {
			set_last_error(e, filename);
		}
		return false;
	}
	bool exists(const std::string& key) const {
		std::string text;
		return find(key, text);
	}
	bool section_exists(const std::string& section) const {
		bool found = false;
		std::lock_guard<std::mutex> l(mutex);
		for (configuration_values& values : layers) for_each_below(values, section, [&](configuration_values::iterator) {
			found = true;
			return false;
		});
		return found;
	}
	CScriptArray* keys(const std::string& section, bool recursive) const {
		std::set<std::string> names;
		{
			std::lock_guard<std::mutex> l(mutex);
			for (configuration_values& values : layers) for_each_below(values, section, [&](configuration_values::iterator it) {
				size_t start = section.size();
				if (start && it->first[start] == '.') start++; // An index remains part of the name.
				names.insert(recursive ? it->first.substr(start) : it->first.substr(start, it->first.find_first_of(".[", start + 1) - start));
				return true;
			});
		}
		return vector_to_scriptarray(std::vector<std::string>(names.begin(), names.end()), "string");
	}
	bool remove(const std::string& key) {
		check_key(key);
		std::lock_guard<std::mutex> l(mutex);
		const bool overridden = remove_from(layers[CONFIGURATION_OVERRIDES], key);
		return remove_from(layers[CONFIGURATION_SETTINGS], key) || overridden;
	}
	void clear() {
		std::lock_guard<std::mutex> l(mutex);
		for (configuration_values& values : layers) values.clear();
	}
	void clear_layer(int layer) {
		check_layer(layer);
		std::lock_guard<std::mutex> l(mutex);
		layers[layer].clear();
	}
	void set_string(const std::string& key, const std::string& value, int layer) { set_value(key, value, false, layer); }
	void set_int(const std::string& key, int64_t value, int layer) { set_value(key, NumberFormatter::format(int64_t(value)), true, layer); }
	void set_double(const std::string& key, double value, int layer) { set_value(key, NumberFormatter::format(value), std::isfinite(value), layer); }
	void set_bool(const std::string& key, bool value, int layer) { set_value(key, value ? "true" : "false", true, layer); }
	std::string get_string(const std::string& key, const std::string& default_value) const {
		std::string text;
		return find(key, text) ? text : default_value;
	}
	int64_t get_int(const std::string& key, int64_t default_value) const {
		std::string text;
		if (!find(key, text)) return default_value;
		trimInPlace(text);
		int64_t value;
		uint64_t hex;
		if (text.compare(0, 2, "0x") == 0 || text.compare(0, 2, "0X") == 0) return NumberParser::tryParseHex64(text, hex) ? int64_t(hex) : default_value;
		if (text.find(',') == std::string::npos && NumberParser::tryParse64(text, value)) return value;
		double number;
		return parse_double(text, number) && std::abs(number) < 9e18 ? int64_t(number) : default_value;
	}
	double get_double(const std::string& key, double default_value) const {
		std::string text;
		double value;
		return find(key, text) && parse_double(text, value) ? value : default_value;
	}
	bool get_bool(const std::string& key, bool default_value) const {
		std::string text;
		if (!find(key, text)) return default_value;
		trimInPlace(text);
		for (const char* word : {"true", "yes", "on", "enabled"}) if (icompare(text, word) == 0) return true;
		for (const char* word : {"false", "no", "off", "disabled"}) if (icompare(text, word) == 0) return false;
		double number;
		return parse_double(text, number) ? number != 0 : default_value;
	}
};
static layered_configuration* layered_configuration_factory() { return new layered_configuration(); }

void RegisterLayeredConfiguration(asIScriptEngine* engine) {
	engine->RegisterEnum("configuration_layer");
	engine->RegisterEnumValue("configuration_layer", "CONFIGURATION_DEFAULTS", CONFIGURATION_DEFAULTS);
	engine->RegisterEnumValue("configuration_layer", "CONFIGURATION_SETTINGS", CONFIGURATION_SETTINGS);
	engine->RegisterEnumValue("configuration_layer", "CONFIGURATION_OVERRIDES", CONFIGURATION_OVERRIDES);
	const char* type = "layered_configuration";
	engine->RegisterObjectType(type, 0, asOBJ_REF);
	engine->RegisterObjectBehaviour(type, asBEHAVE_FACTORY, "layered_configuration@ f()", asFUNCTION(layered_configuration_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type, asBEHAVE_ADDREF, "void f()", asMETHODPR(layered_configuration, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(type, asBEHAVE_RELEASE, "void f()", asMETHODPR(layered_configuration, release, () const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void load_string(const string&in data, const string&in format, configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, load_string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "string[]@ load_arguments(const string[]&in arguments)", asMETHOD(layered_configuration, load_arguments), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "string to_string(const string&in format) const", asMETHOD(layered_configuration, to_string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "bool exists(const string&in key) const", asMETHOD(layered_configuration, exists), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "bool section_exists(const string&in section) const", asMETHOD(layered_configuration, section_exists), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "string[]@ keys(const string&in section = \"\", bool recursive = false) const", asMETHOD(layered_configuration, keys), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "bool remove(const string&in key)", asMETHOD(layered_configuration, remove), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void clear()", asMETHOD(layered_configuration, clear), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void clear(configuration_layer layer)", asMETHOD(layered_configuration, clear_layer), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void set(const string&in key, const string&in value, configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, set_string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void set(const string&in key, int64 value, configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, set_int), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void set(const string&in key, double value, configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, set_double), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "void set(const string&in key, bool value, configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, set_bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "string get_string(const string&in key, const string&in default_value = \"\") const", asMETHOD(layered_configuration, get_string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "int64 get_int(const string&in key, int64 default_value = 0) const", asMETHOD(layered_configuration, get_int), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "double get_double(const string&in key, double default_value = 0) const", asMETHOD(layered_configuration, get_double), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "bool get_bool(const string&in key, bool default_value = false) const", asMETHOD(layered_configuration, get_bool), asCALL_THISCALL);
	// Scripts without access to files can use everything else.
	const uint32_t mask = engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_FS);
	engine->RegisterObjectMethod(type, "bool load(const string&in filename, const string&in format = \"\", configuration_layer layer = CONFIGURATION_SETTINGS)", asMETHOD(layered_configuration, load), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "bool save(const string&in filename, const string&in format = \"\") const", asMETHOD(layered_configuration, save), asCALL_THISCALL);
	engine->SetDefaultAccessMask(mask);
}
