/* script_permissions.cpp - limits what the code of a script module can use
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

// The access masks of Angelscript only offer 32 bits and can't tell plugins apart. Angelscript also doesn't look at them when bytecode is loaded, which script_permissions_check_mask does instead. So once the code of a limited module is compiled and before any of it can run, all of its instructions are examined. As these name every function and variable of the engine they use, it doesn't matter by which way the script got there.

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <angelscript.h>
#include <Poco/Exception.h>
#include <Poco/String.h>
#include "nvgt.h"
#include "nvgt_plugin.h"
#include "script_permissions.h"

static const uintptr_t SCRIPT_MODULE_PERMISSIONS_USERDATA = 0x4e565356;
static const uintptr_t SCRIPT_MODULE_MASK_USERDATA = 0x4e565358; // Not null if a script has chosen the access mask.
static const uint32_t unsafe_subsystems = NVGT_SUBSYSTEM_SCRIPTING | NVGT_SUBSYSTEM_DLLCALL | NVGT_SUBSYSTEM_RAW_MEMORY; // With any of these, a script could get around every limit.
static const char* const unsafe_functions[] = {"memory_allocate", "memory_allocate_units", "memory_reallocate", "memory_free"}; // The same, though their access mask says otherwise.

struct script_permission {
	enum rule_type { everything, group, plugin, symbol, import };
	rule_type type;
	bool deny;
	std::string name;
};
struct script_permissions {
	std::vector<std::string> text;
	std::vector<script_permission> rules;
};
// What is known about something that is registered with the engine.
struct script_symbol {
	std::vector<std::string> names; // Any of these can be used in a rule.
	std::string group, plugin;
	asDWORD mask = 0xffffffff; // GetGlobalPropertyByIndex writes to it.
	uint32_t compiler_mask = 0xffffffff; // What the compiler looks at, which is only the function itself for a method.
	bool unsafe = false;
};

static std::vector<bool> g_functions_before_plugin;
static std::unordered_set<asITypeInfo*> g_types_before_plugin;
static uint32_t g_properties_before_plugin = 0;
static std::unordered_map<int, std::string> g_plugin_functions;
static std::unordered_map<asITypeInfo*, std::string> g_plugin_types;
static std::unordered_map<uint32_t, std::string> g_plugin_properties;
static std::unordered_set<std::string> g_plugin_names;

void script_permissions_plugin_begin() {
	g_functions_before_plugin.clear();
	for (int i = 0; i <= g_script_engine->GetLastFunctionId(); i++) g_functions_before_plugin.push_back(g_script_engine->GetFunctionById(i));
	g_types_before_plugin.clear();
	for (uint32_t i = 0; i < g_script_engine->GetObjectTypeCount(); i++) g_types_before_plugin.insert(g_script_engine->GetObjectTypeByIndex(i));
	g_properties_before_plugin = g_script_engine->GetGlobalPropertyCount();
}
void script_permissions_plugin_end(const std::string& name) {
	g_plugin_names.insert(name);
	for (int i = 0; i <= g_script_engine->GetLastFunctionId(); i++) {
		if ((i >= g_functions_before_plugin.size() || !g_functions_before_plugin[i]) && g_script_engine->GetFunctionById(i)) g_plugin_functions[i] = name;
	}
	for (uint32_t i = 0; i < g_script_engine->GetObjectTypeCount(); i++) {
		asITypeInfo* type = g_script_engine->GetObjectTypeByIndex(i);
		if (!g_types_before_plugin.contains(type)) g_plugin_types[type] = name;
	}
	for (uint32_t i = g_properties_before_plugin; i < g_script_engine->GetGlobalPropertyCount(); i++) g_plugin_properties[i] = name;
}

template <class K> static std::string find_plugin(const std::unordered_map<K, std::string>& plugins, K key) {
	auto it = plugins.find(key);
	return it == plugins.end() ? "" : it->second;
}
// The names of groups must be unique in Angelscript, so a group that is registered in several parts has a colon and another name after its own.
static std::string group_name(const char* group, uint32_t mask) {
	std::string result = group ? std::string(group).substr(0, std::string(group).find(':')) : "";
	// Some harmless groups also contain a few things that aren't, which their access mask reveals.
	if (mask == NVGT_SUBSYSTEM_TERMINAL) return "terminal";
	if (mask == NVGT_SUBSYSTEM_FS && result == "datastreams") return "filesystem";
	if (mask == NVGT_SUBSYSTEM_OS && (result == "data" || result == "misc")) return "system";
	return result;
}
static std::string qualified_name(const char* name_space, const std::string& name) { return name_space && *name_space ? std::string(name_space) + "::" + name : name; }
static bool is_script_type(asITypeInfo* type) { return type->GetFlags() & asOBJ_SCRIPT_OBJECT; }
// Instances of templates such as array<int> don't have the attributes that were registered for array<T>.
static asITypeInfo* get_registered_type(asITypeInfo* type) {
	if (!(type->GetFlags() & asOBJ_TEMPLATE)) return type;
	for (uint32_t i = 0; i < g_script_engine->GetObjectTypeCount(); i++) {
		asITypeInfo* registered = g_script_engine->GetObjectTypeByIndex(i);
		if ((registered->GetFlags() & asOBJ_TEMPLATE) && !strcmp(registered->GetName(), type->GetName()) && !strcmp(registered->GetNamespace(), type->GetNamespace())) return registered;
	}
	return type;
}
static script_symbol describe_type(asITypeInfo* type) {
	type = get_registered_type(type);
	script_symbol result;
	result.names.push_back(qualified_name(type->GetNamespace(), type->GetName()));
	result.group = group_name(type->GetConfigGroup(), type->GetAccessMask());
	result.plugin = find_plugin(g_plugin_types, type);
	result.mask = result.compiler_mask = type->GetAccessMask();
	result.unsafe = result.mask != 0xffffffff && (result.mask & unsafe_subsystems);
	return result;
}
static asITypeInfo* get_function_type(asIScriptFunction* func) {
	if (func->GetObjectType()) return func->GetObjectType();
	return *func->GetName() == '$' ? g_script_engine->GetTypeInfoById(func->GetReturnTypeId()) : nullptr; // This is a factory.
}
static script_symbol describe_function(asIScriptFunction* func) {
	script_symbol result;
	asITypeInfo* type = get_function_type(func);
	std::string name = func->GetName(), property;
	if (func->IsProperty() && (name.starts_with("get_") || name.starts_with("set_"))) property = name.substr(4);
	if (type) {
		result = describe_type(type);
		asITypeInfo* registered = get_registered_type(type);
		for (uint32_t i = 0; registered != type && i < registered->GetMethodCount(); i++) {
			asIScriptFunction* method = registered->GetMethodByIndex(i);
			if (name != method->GetName() || func->GetParamCount() != method->GetParamCount()) continue;
			func = method;
			break;
		}
		std::string type_name = result.names[0], plugin = find_plugin(g_plugin_functions, func->GetId());
		if (plugin != result.plugin) {
			result = script_symbol(); // The plugin adds this to a type that isn't its own, which the permission for the type doesn't cover.
			result.plugin = plugin;
		}
		if (name[0] != '$') {
			result.names.push_back(type_name + "::" + name);
			if (!property.empty()) result.names.push_back(type_name + "::" + property);
		}
	} else {
		result.names.push_back(qualified_name(func->GetNamespace(), name));
		if (!property.empty()) result.names.push_back(qualified_name(func->GetNamespace(), property));
		result.group = group_name(func->GetConfigGroup(), func->GetAccessMask());
		result.plugin = find_plugin(g_plugin_functions, func->GetId());
		for (const char* unsafe : unsafe_functions) result.unsafe |= name == unsafe;
	}
	if (!type || name[0] != '$') result.compiler_mask = func->GetAccessMask();
	if (func->GetAccessMask() != 0xffffffff) {
		result.mask &= func->GetAccessMask();
		result.unsafe |= (func->GetAccessMask() & unsafe_subsystems) != 0;
	}
	return result;
}
static script_symbol describe_property(uint32_t index, void** address = nullptr) {
	script_symbol result;
	const char* name;
	const char* name_space;
	const char* group;
	g_script_engine->GetGlobalPropertyByIndex(index, &name, &name_space, nullptr, nullptr, &group, address, &result.mask);
	result.compiler_mask = result.mask;
	result.names.push_back(qualified_name(name_space, name));
	result.group = group_name(group, result.mask);
	result.plugin = find_plugin(g_plugin_properties, index);
	result.unsafe = result.mask != 0xffffffff && (result.mask & unsafe_subsystems);
	return result;
}
template <class T> static void for_each_symbol(T callback) {
	for (uint32_t i = 0; i < g_script_engine->GetGlobalFunctionCount(); i++) callback(describe_function(g_script_engine->GetGlobalFunctionByIndex(i)));
	for (uint32_t i = 0; i < g_script_engine->GetGlobalPropertyCount(); i++) callback(describe_property(i));
	for (uint32_t i = 0; i < g_script_engine->GetObjectTypeCount(); i++) {
		asITypeInfo* type = g_script_engine->GetObjectTypeByIndex(i);
		callback(describe_type(type));
		for (uint32_t m = 0; m < type->GetMethodCount(); m++) callback(describe_function(type->GetMethodByIndex(m)));
	}
}
static bool rule_matches(const script_permission& rule, const script_symbol& symbol) {
	switch (rule.type) {
		case script_permission::everything: return symbol.plugin.empty();
		case script_permission::group: return symbol.plugin.empty() && !symbol.group.empty() && symbol.group == rule.name;
		case script_permission::plugin: return symbol.plugin == rule.name;
		case script_permission::symbol: return std::find(symbol.names.begin(), symbol.names.end(), rule.name) != symbol.names.end();
		default: return false;
	}
}

static script_permissions* get_permissions(asIScriptModule* mod) { return mod ? (script_permissions*)mod->GetUserData(SCRIPT_MODULE_PERMISSIONS_USERDATA) : nullptr; }
static void cleanup_permissions(asIScriptModule* mod) { delete get_permissions(mod); }
bool script_permissions_limited(asIScriptModule* mod) { return get_permissions(mod); }
void script_permissions_clear(asIScriptModule* mod) { delete (script_permissions*)mod->SetUserData(nullptr, SCRIPT_MODULE_PERMISSIONS_USERDATA); }
std::vector<std::string> script_permissions_get(asIScriptModule* mod) { return get_permissions(mod) ? get_permissions(mod)->text : std::vector<std::string>(); }
void script_permissions_copy(asIScriptModule* from, asIScriptModule* to) {
	script_permissions_clear(to);
	to->SetUserData(from->GetUserData(SCRIPT_MODULE_MASK_USERDATA), SCRIPT_MODULE_MASK_USERDATA);
	if (get_permissions(from)) to->SetUserData(new script_permissions(*get_permissions(from)), SCRIPT_MODULE_PERMISSIONS_USERDATA);
}
void script_permissions_set(asIScriptModule* mod, const std::vector<std::string>& rules) {
	script_permissions result;
	std::vector<bool> known;
	for (const std::string& text : rules) {
		script_permission rule;
		std::string name = Poco::trim(text);
		rule.deny = name.starts_with("-");
		if (rule.deny) name.erase(0, 1);
		rule.type = script_permission::symbol;
		if (name == "*") rule.type = script_permission::everything;
		else if (name.starts_with("group:")) rule.type = script_permission::group;
		else if (name.starts_with("plugin:")) rule.type = script_permission::plugin;
		else if (name.starts_with("import:")) rule.type = script_permission::import;
		if (rule.type == script_permission::group || rule.type == script_permission::plugin || rule.type == script_permission::import) name.erase(0, name.find(':') + 1);
		rule.name = name;
		if (name.empty()) throw Poco::InvalidArgumentException("empty permission", text);
		result.text.push_back(text);
		result.rules.push_back(rule);
		known.push_back(rule.type == script_permission::everything || rule.type == script_permission::import || rule.type == script_permission::plugin && g_plugin_names.contains(name));
	}
	// A mistake in a rule must not go unnoticed, as what it should take away would remain allowed.
	std::vector<bool> usable = known;
	for_each_symbol([&](const script_symbol& symbol) {
		for (size_t i = 0; i < result.rules.size(); i++) {
			if (known[i] && usable[i] || !rule_matches(result.rules[i], symbol)) continue;
			known[i] = true;
			if (!symbol.unsafe || result.rules[i].deny) usable[i] = true;
		}
	});
	for (size_t i = 0; i < result.rules.size(); i++) {
		if (!known[i]) throw Poco::InvalidArgumentException("unknown permission", rules[i]);
		if (!usable[i]) throw Poco::InvalidArgumentException("this can't be allowed, as a script could then get around all limits", rules[i]);
	}
	delete (script_permissions*)mod->SetUserData(new script_permissions(result), SCRIPT_MODULE_PERMISSIONS_USERDATA);
}

// Whether a function creates an object from another one of the same type, which the compiler does by itself with whatever a function returns.
static bool is_copy_constructor(asIScriptFunction* func) {
	int type_id;
	asITypeInfo* type = get_function_type(func);
	if (!type || *func->GetName() != '$' || func->GetParam(func->GetParamCount() - 1, &type_id) < 0) return false;
	const uint32_t count = func->GetParamCount();
	return (count == 1 || count == 2 && type->GetFlags() & asOBJ_TEMPLATE) && (type_id & ~(asTYPEID_OBJHANDLE | asTYPEID_HANDLETOCONST)) == type->GetTypeId(); // The first parameter of a template is the type itself.
}
// Whether a method converts an object to another type, which the compiler uses without looking at the mask of the method.
static bool is_conversion(asIScriptFunction* func) {
	const std::string_view name = func->GetName();
	return func->GetObjectType() && (name == "opConv" || name == "opImplConv" || name == "opCast" || name == "opImplCast");
}

class script_code_inspector {
	asIScriptModule* mod;
	const script_permissions* permissions; // Null if only the access mask counts, the result is then the same as if the compiler had checked the code.
	uint32_t mask;
	std::unordered_map<void*, uint32_t> properties;
	std::unordered_map<asIScriptFunction*, std::string> functions; // The name of a function if it is refused, or nothing.
	std::unordered_map<asITypeInfo*, std::string> types;
	std::unordered_set<void*> seen;
	std::vector<asIScriptFunction*> pending; // Used instead of recursion.
	std::unordered_set<std::string> reported;
	int error_count;

	bool allows(const script_symbol& symbol) {
		if (!permissions) return symbol.compiler_mask & mask;
		if (symbol.unsafe || !(symbol.mask & mask)) return false;
		bool result = false;
		for (const script_permission& rule : permissions->rules) {
			if (!rule_matches(rule, symbol)) continue;
			if (rule.deny) return false;
			result = true;
		}
		return result;
	}
	// Returns the name of what is refused in a type or the ones it is made of, or nothing.
	std::string check_type(asITypeInfo* type) {
		if (!type || (type->GetFlags() & (asOBJ_SCRIPT_OBJECT | asOBJ_FUNCDEF | asOBJ_ENUM)) || !(type->GetFlags() & (asOBJ_REF | asOBJ_VALUE)) || (type->GetFlags() & asOBJ_TEMPLATE_SUBTYPE) || *type->GetName() == '$') return "";
		auto known = types.find(type);
		if (known != types.end()) return known->second;
		script_symbol symbol = describe_type(type);
		std::string result = allows(symbol) ? "" : symbol.names[0];
		for (uint32_t i = 0; result.empty() && i < type->GetSubTypeCount(); i++) result = check_type(type->GetSubType(i));
		return types[type] = result;
	}
	std::string check_function(asIScriptFunction* func) {
		if (!strcmp(func->GetName(), "$dlgte")) return ""; // Creates a delegate, whose function is checked on its own.
		if (!permissions && (is_copy_constructor(func) || is_conversion(func))) return "";
		asITypeInfo* type = get_function_type(func);
		if (type && *type->GetName() == '$') return ""; // Belongs to all classes of scripts.
		auto known = functions.find(func);
		if (known != functions.end()) return known->second;
		script_symbol symbol = describe_function(func);
		std::string result = allows(symbol) ? "" : symbol.names.back();
		for (uint32_t i = 0; type && result.empty() && permissions && i < type->GetSubTypeCount(); i++) result = check_type(type->GetSubType(i)); // The compiler lets a script use an object that it got from a function, even if it couldn't name its type.
		for (uint32_t i = 0; result.empty() && i < func->GetSubTypeCount(); i++) result = check_type(func->GetSubType(i));
		return functions[func] = result;
	}
	std::string check_variable(void* address) {
		auto it = properties.find(address);
		if (it == properties.end()) it = properties.find(*(void**)address); // A variable that holds an object is used through a pointer to it.
		if (it == properties.end()) return ""; // It belongs to a script or is the text of a string.
		script_symbol symbol = describe_property(it->second);
		return allows(symbol) ? "" : symbol.names[0];
	}
	void report(asIScriptFunction* func, const asDWORD* position, const std::string& name) {
		const char* section = "";
		const char* declared_in = nullptr;
		int row = 0, col = 0;
		func->GetDeclaredAt(&declared_in, &row, &col);
		if (declared_in) section = declared_in;
		for (int i = 0; i < func->GetLineEntryCount(); i++) {
			int line_row, line_col;
			const char* line_section = nullptr;
			const asDWORD* code;
			if (func->GetLineEntry(i, &line_row, &line_col, &line_section, &code) < 0 || code > position) continue;
			row = line_row;
			col = line_col;
			if (line_section) section = line_section;
		}
		error_count++;
		if (!reported.insert(std::string(section) + ":" + std::to_string(row) + ":" + name).second) return;
		std::string message = "'" + name + "' isn't allowed in module '" + mod->GetName() + "'";
		if (func->GetModule() != mod) message += std::string(", but the shared code in ") + func->GetDeclaration(true, true) + " uses it";
		g_script_engine->WriteMessage(section, row, col, asMSGTYPE_ERROR, message.c_str());
	}
	void add_type(asITypeInfo* type) {
		for (; type && is_script_type(type) && seen.insert(type).second; type = type->GetBaseType()) {
			if (!type->GetSize()) return; // The methods of an interface have no code, and an object that implements it was given to the script on purpose.
			for (uint32_t i = 0; i < type->GetMethodCount(); i++) add_function(type->GetMethodByIndex(i, false));
			for (uint32_t i = 0; i < type->GetFactoryCount(); i++) add_function(type->GetFactoryByIndex(i));
			for (uint32_t i = 0; i < type->GetBehaviourCount(); i++) {
				asEBehaviours behaviour;
				add_function(type->GetBehaviourByIndex(i, &behaviour));
			}
		}
	}
	void add_function(asIScriptFunction* func) {
		if (!func || !seen.insert(func).second) return;
		if (!permissions && func->GetModule() != mod) return; // The compiler doesn't look into shared code of other modules either.
		if (func->GetFuncType() == asFUNC_SCRIPT) pending.push_back(func);
		add_type(func->GetObjectType()); // Which method runs in the end depends on the object.
	}
	void inspect(asIScriptFunction* func) {
		uint32_t length = 0;
		const asDWORD* code = func->GetByteCode(&length);
		for (const asDWORD* i = code; i && i < code + length; i += asBCTypeSize[asBCInfo[*(const uint8_t*)i].type]) {
			std::string refused;
			asIScriptFunction* used = nullptr;
			switch (*(const uint8_t*)i) {
				case asBC_CALL:
				case asBC_CALLINTF:
				case asBC_CALLSYS:
				case asBC_Thiscall1:
					used = g_script_engine->GetFunctionById(asBC_INTARG(i));
					break;
				case asBC_FuncPtr: used = (asIScriptFunction*)asBC_PTRARG(i); break;
				case asBC_ALLOC:
					if (asBC_INTARG(i + AS_PTR_SIZE)) used = g_script_engine->GetFunctionById(asBC_INTARG(i + AS_PTR_SIZE));
					if (permissions || !used || !is_copy_constructor(used)) refused = check_type((asITypeInfo*)asBC_PTRARG(i));
					break;
				case asBC_OBJTYPE: refused = check_type((asITypeInfo*)asBC_PTRARG(i)); break;
				case asBC_ADDSi:
				case asBC_LoadThisR: if (permissions) refused = check_type(g_script_engine->GetTypeInfoById(asBC_INTARG(i))); break;
				case asBC_LoadRObjR:
				case asBC_LoadVObjR: if (permissions) refused = check_type(g_script_engine->GetTypeInfoById(asBC_INTARG(i + 1))); break;
				case asBC_PGA:
				case asBC_PshGPtr:
				case asBC_LDG:
				case asBC_PshG4:
				case asBC_LdGRdR4:
				case asBC_CpyGtoV4:
				case asBC_CpyVtoG4:
				case asBC_SetG4:
					if (asBC_PTRARG(i)) refused = check_variable((void*)asBC_PTRARG(i));
					break;
			}
			if (used && refused.empty() && used->GetFuncType() == asFUNC_SYSTEM) refused = check_function(used);
			else if (used && refused.empty() && *used->GetName() == '$' && get_function_type(used) && !is_script_type(get_function_type(used))) refused = check_type(get_function_type(used)); // Angelscript generates these for the constructors of templates.
			else if (used) add_function(used);
			if (!refused.empty()) report(func, i, refused);
		}
	}
public:
	script_code_inspector(asIScriptModule* mod) : mod(mod), permissions(get_permissions(mod)), error_count(0) {
		mask = mod->SetAccessMask(0);
		mod->SetAccessMask(mask);
		for (uint32_t i = 0; i < g_script_engine->GetGlobalPropertyCount(); i++) {
			void* address = nullptr;
			g_script_engine->GetGlobalPropertyByIndex(i, nullptr, nullptr, nullptr, nullptr, nullptr, &address);
			properties.emplace(address, i);
		}
	}
	bool run(const std::vector<asIScriptFunction*>& code, bool all_types) {
		for (asIScriptFunction* func : code) add_function(func);
		if (all_types) {
			for (uint32_t i = 0; i < mod->GetFunctionCount(); i++) add_function(mod->GetFunctionByIndex(i)); // Shared functions can belong to another module.
			for (uint32_t i = 0; i < mod->GetObjectTypeCount(); i++) add_type(mod->GetObjectTypeByIndex(i));
		}
		while (!pending.empty()) {
			asIScriptFunction* func = pending.back();
			pending.pop_back();
			inspect(func);
		}
		return !error_count;
	}
};
std::vector<asIScriptFunction*> script_module_get_code(asIScriptModule* mod) {
	std::vector<asIScriptFunction*> result;
	for (int i = 1; i <= g_script_engine->GetLastFunctionId(); i++) {
		asIScriptFunction* func = g_script_engine->GetFunctionById(i);
		if (func && func->GetFuncType() == asFUNC_SCRIPT && func->GetModule() == mod) result.push_back(func);
	}
	return result;
}
bool script_permissions_check(asIScriptModule* mod) { return !script_permissions_limited(mod) || script_code_inspector(mod).run(script_module_get_code(mod), true); }
bool script_permissions_check(asIScriptModule* mod, const std::vector<asIScriptFunction*>& functions) { return !script_permissions_limited(mod) || script_code_inspector(mod).run(functions, false); }
void script_permissions_enforce_mask(asIScriptModule* mod) { mod->SetUserData((void*)1, SCRIPT_MODULE_MASK_USERDATA); }
bool script_permissions_check_mask(asIScriptModule* mod) { return script_permissions_limited(mod) || !mod->GetUserData(SCRIPT_MODULE_MASK_USERDATA) || script_code_inspector(mod).run(script_module_get_code(mod), false); }
int script_permissions_bind_imports(asIScriptModule* mod) {
	const script_permissions* permissions = get_permissions(mod);
	bool complete = true;
	for (uint32_t i = 0; i < mod->GetImportedFunctionCount(); i++) {
		asIScriptModule* source = g_script_engine->GetModule(mod->GetImportedFunctionSourceModule(i), asGM_ONLY_IF_EXISTS);
		asIScriptFunction* func = source ? source->GetFunctionByDecl(mod->GetImportedFunctionDeclaration(i)) : nullptr;
		bool allowed = func && !permissions, denied = false;
		for (size_t r = 0; func && permissions && r < permissions->rules.size(); r++) {
			const script_permission& rule = permissions->rules[r];
			if (rule.type == script_permission::import && (rule.name == "*" || rule.name == qualified_name(func->GetNamespace(), func->GetName()))) (rule.deny ? denied : allowed) = true;
		}
		if (!allowed || denied || script_module_bind_import(mod, i, func) < 0) complete = false;
	}
	return complete ? asSUCCESS : asCANT_BIND_ALL_FUNCTIONS;
}
void RegisterScriptPermissions(asIScriptEngine* engine) { engine->SetModuleUserDataCleanupCallback(cleanup_permissions, SCRIPT_MODULE_PERMISSIONS_USERDATA); }
