/* as_predefined.cpp - AngelScript as.predefined generator for IDE / VS Code code completion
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

#include "as_predefined.h"

#if !defined(NVGT_STUB)
#include <fstream>
#include <ostream>
#include <string>
#include <string_view>
#include <Poco/File.h>
#include <Poco/Path.h>
#include "version.h"

namespace {
void print_enum_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetEnumCount(); i++) {
		const asITypeInfo* e = engine->GetEnumByIndex(i);
		if (!e) continue;
		const std::string_view ns = e->GetNamespace() ? e->GetNamespace() : "";
		if (!ns.empty()) stream << "namespace " << ns << " {\n";
		stream << "enum " << e->GetName() << " {\n";
		const uint32_t count = e->GetEnumValueCount();
		for (uint32_t j = 0; j < count; j++) {
			asINT64 val = 0;
			const char* name = e->GetEnumValueByIndex(j, &val);
			if (!name) continue;
			stream << "\t" << name << " = " << val;
			if (j + 1 < count) stream << ",";
			stream << "\n";
		}
		stream << "}\n";
		if (!ns.empty()) stream << "}\n";
	}
}

void print_typedef_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetTypedefCount(); i++) {
		const asITypeInfo* type = engine->GetTypedefByIndex(i);
		if (!type) continue;
		const char* decl = engine->GetTypeDeclaration(type->GetUnderlyingTypeId(), true);
		if (!decl || !*decl) continue;
		const std::string_view ns = type->GetNamespace() ? type->GetNamespace() : "";
		if (!ns.empty()) stream << "namespace " << ns << " { ";
		stream << "typedef " << decl << " " << type->GetName() << ";";
		if (!ns.empty()) stream << " }";
		stream << "\n";
	}
}

void print_funcdef_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetFuncdefCount(); i++) {
		const asITypeInfo* fd = engine->GetFuncdefByIndex(i);
		if (!fd) continue;
		const asIScriptFunction* sig = fd->GetFuncdefSignature();
		if (!sig || fd->GetParentType()) continue; // Those within a class are written with it.
		const std::string_view ns = fd->GetNamespace() ? fd->GetNamespace() : "";
		if (!ns.empty()) stream << "namespace " << ns << " { ";
		stream << "funcdef " << sig->GetDeclaration(false, false, true) << ";";
		if (!ns.empty()) stream << " }";
		stream << "\n";
	}
}

std::string extract_param_list(const asIScriptFunction* f, bool is_template) {
	const char* decl = f->GetDeclaration(false, false, true);
	if (!decl) return "()";
	std::string_view sv(decl);
	size_t lp = sv.find('(');
	if (lp == std::string_view::npos) return "()";
	sv.remove_prefix(lp);
	if (is_template) { // The first parameter of constructors of templates is the type, which scripts don't pass.
		const size_t end = sv.find_first_of(",)");
		if (end == std::string_view::npos) return "()";
		sv.remove_prefix(sv[end] == ',' ? end + 1 : end);
		while (!sv.empty() && sv.front() == ' ') sv.remove_prefix(1);
		return "(" + std::string(sv);
	}
	return std::string(sv);
}

void print_class_type_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetObjectTypeCount(); i++) {
		const asITypeInfo* t = engine->GetObjectTypeByIndex(i);
		if (!t) continue;
		const std::string_view ns = t->GetNamespace() ? t->GetNamespace() : "";
		if (!ns.empty()) stream << "namespace " << ns << " {\n";

		stream << "class " << t->GetName();
		const uint32_t sub_count = t->GetSubTypeCount();
		if (sub_count > 0) {
			stream << "<";
			for (uint32_t sub = 0; sub < sub_count; sub++) {
				if (sub > 0) stream << ", ";
				const asITypeInfo* st = t->GetSubType(sub);
				stream << (st ? st->GetName() : "T");
			}
			stream << ">";
		}
		if (const asITypeInfo* base = t->GetBaseType()) {
			stream << " : " << base->GetName();
		}
		stream << " {\n";

		for (uint32_t j = 0; j < t->GetFactoryCount(); j++) {
			const asIScriptFunction* f = t->GetFactoryByIndex(j);
			if (!f) continue;
			stream << "\t" << t->GetName() << extract_param_list(f, sub_count > 0) << ";\n";
		}
		for (uint32_t j = 0; j < t->GetBehaviourCount(); j++) {
			asEBehaviours beh;
			const asIScriptFunction* f = t->GetBehaviourByIndex(j, &beh);
			if (!f) continue;
			if (beh == asBEHAVE_CONSTRUCT) {
				stream << "\t" << t->GetName() << extract_param_list(f, sub_count > 0) << ";\n";
			} else if (beh == asBEHAVE_DESTRUCT) {
				stream << "\t~" << t->GetName() << "();\n";
			}
		}
		for (uint32_t j = 0; j < t->GetMethodCount(); j++) {
			const asIScriptFunction* m = t->GetMethodByIndex(j);
			if (!m) continue;
			stream << "\t" << m->GetDeclaration(false, false, true) << (m->IsProperty() ? " property" : "") << ";\n";
		}
		for (uint32_t j = 0; j < t->GetPropertyCount(); j++) {
			const char* decl = t->GetPropertyDeclaration(j, true);
			if (!decl) continue;
			stream << "\t" << decl << ";\n";
		}
		for (uint32_t j = 0; j < t->GetChildFuncdefCount(); j++) {
			const asITypeInfo* cfd = t->GetChildFuncdef(j);
			if (!cfd || !cfd->GetFuncdefSignature()) continue;
			stream << "\tfuncdef " << cfd->GetFuncdefSignature()->GetDeclaration(false, false, true) << ";\n";
		}
		stream << "}\n";
		if (!ns.empty()) stream << "}\n";
	}
}

void print_global_function_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetGlobalFunctionCount(); i++) {
		const asIScriptFunction* f = engine->GetGlobalFunctionByIndex(i);
		if (!f) continue;
		const std::string_view ns = f->GetNamespace() ? f->GetNamespace() : "";
		if (!ns.empty()) stream << "namespace " << ns << " { ";
		stream << f->GetDeclaration(false, false, true) << (f->IsProperty() ? " property" : "") << ";";
		if (!ns.empty()) stream << " }";
		stream << "\n";
	}
}

void print_global_property_list(const asIScriptEngine* engine, std::ostream& stream) {
	for (uint32_t i = 0; i < engine->GetGlobalPropertyCount(); i++) {
		const char* name = nullptr;
		const char* ns0 = nullptr;
		int type = 0;
		bool is_const = false;
		if (engine->GetGlobalPropertyByIndex(i, &name, &ns0, &type, &is_const, nullptr, nullptr, nullptr) < 0 || !name) continue;
		const char* t = engine->GetTypeDeclaration(type, true);
		if (!t || !*t) continue;
		const std::string_view ns = ns0 ? ns0 : "";
		if (!ns.empty()) stream << "namespace " << ns << " { ";
		if (is_const) stream << "const ";
		stream << t << " " << name << ";";
		if (!ns.empty()) stream << " }";
		stream << "\n";
	}
}
} // namespace

bool GenerateScriptPredefined(const asIScriptEngine* engine, const std::string& path) {
	if (!engine || path.empty()) return false;
	std::string out_path = path;
	try {
		Poco::File f(out_path);
		if (f.exists() && f.isDirectory()) {
			out_path = Poco::Path(out_path).makeDirectory().setFileName("as.predefined").toString();
		}
	} catch (...) {}
	std::ofstream stream(out_path, std::ios::binary | std::ios::trunc);
	if (!stream.is_open()) return false;
	stream << "// Generated by NVGT " << NVGT_VERSION << " for AngelScript IDE / VS Code code completion (as.predefined)\n\n";
	print_enum_list(engine, stream);
	stream << "\n";
	print_typedef_list(engine, stream);
	stream << "\n";
	print_funcdef_list(engine, stream);
	stream << "\n";
	print_class_type_list(engine, stream);
	stream << "\n";
	print_global_function_list(engine, stream);
	stream << "\n";
	print_global_property_list(engine, stream);
	stream.flush();
	return stream.good();
}
#endif
