/* script_reflection.cpp - code for inspecting and changing classes and objects of scripts at run time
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

#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <obfuscate.h>
#include <Poco/Exception.h>
#include <scriptany.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
#include <scriptgrid.h>
#include <scripthandle.h>
#include <weakref.h>
#include "nvgt.h"
#include "script_reflection.h"
#include "scriptstuff.h"

static bool is_script_class(asITypeInfo* type) { return type && (type->GetFlags() & asOBJ_SCRIPT_OBJECT) && type->GetSize() > 0; }
static bool is_primitive(int type_id) { return type_id != asTYPEID_VOID && !(type_id & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE)); }

template <class T> static bool store_number(void* dst, int dst_type, T value) {
	switch (dst_type) {
		case asTYPEID_BOOL: *(bool*)dst = value != 0; return true;
		case asTYPEID_FLOAT: *(float*)dst = float(value); return true;
		case asTYPEID_DOUBLE: *(double*)dst = double(value); return true;
		case asTYPEID_UINT64: *(asQWORD*)dst = value < 0 ? asQWORD(asINT64(value)) : asQWORD(value); return true;
	}
	switch (g_script_engine->GetSizeOfPrimitiveType(dst_type)) { // Enums can have any of these sizes too.
		case 1: *(int8_t*)dst = int8_t(asINT64(value)); return true;
		case 2: *(int16_t*)dst = int16_t(asINT64(value)); return true;
		case 4: *(int32_t*)dst = int32_t(asINT64(value)); return true;
		case 8: *(asINT64*)dst = asINT64(value); return true;
	}
	return false;
}
static bool convert_number(void* dst, int dst_type, const void* src, int src_type) {
	switch (src_type) {
		case asTYPEID_BOOL: return store_number(dst, dst_type, asINT64(*(const bool*)src));
		case asTYPEID_UINT8: return store_number(dst, dst_type, asINT64(*(const uint8_t*)src));
		case asTYPEID_UINT16: return store_number(dst, dst_type, asINT64(*(const uint16_t*)src));
		case asTYPEID_UINT32: return store_number(dst, dst_type, asINT64(*(const uint32_t*)src));
		case asTYPEID_UINT64: return store_number(dst, dst_type, *(const asQWORD*)src);
		case asTYPEID_FLOAT: return store_number(dst, dst_type, *(const float*)src);
		case asTYPEID_DOUBLE: return store_number(dst, dst_type, *(const double*)src);
	}
	switch (g_script_engine->GetSizeOfPrimitiveType(src_type)) {
		case 1: return store_number(dst, dst_type, asINT64(*(const int8_t*)src));
		case 2: return store_number(dst, dst_type, asINT64(*(const int16_t*)src));
		case 4: return store_number(dst, dst_type, asINT64(*(const int32_t*)src));
		case 8: return store_number(dst, dst_type, *(const asINT64*)src);
	}
	return false;
}
// The class that an object really has, which can derive from the one that is known about it.
static asITypeInfo* get_actual_type(void* object, asITypeInfo* type) { return object && type && (type->GetFlags() & asOBJ_SCRIPT_OBJECT) ? ((asIScriptObject*)object)->GetObjectType() : type; }

bool script_store_value(void* target, int target_type, void* value, int type_id) {
	if (is_primitive(target_type)) return is_primitive(type_id) && convert_number(target, target_type, value, type_id);
	if (is_primitive(type_id)) return false;
	void* source = !type_id ? nullptr : type_id & asTYPEID_OBJHANDLE ? *(void**)value : value;
	asITypeInfo* type = g_script_engine->GetTypeInfoById(target_type);
	asITypeInfo* value_type = g_script_engine->GetTypeInfoById(type_id);
	if (target_type & asTYPEID_OBJHANDLE) {
		void* handle = nullptr;
		if (source) {
			if (!(type_id & asTYPEID_OBJHANDLE)) return false; // This is a copy that was made for the call.
			if ((type_id & asTYPEID_HANDLETOCONST) && !(target_type & asTYPEID_HANDLETOCONST)) return false;
			g_script_engine->RefCastObject(source, value_type, type, &handle);
			if (!handle) return false;
		}
		void* old = *(void**)target;
		*(void**)target = handle;
		if (old) g_script_engine->ReleaseScriptObject(old, type);
		return true;
	}
	if (source && source == target) return true;
	return source && get_actual_type(source, value_type) == type && g_script_engine->AssignScriptObject(target, source, type) >= 0;
}

class script_object {
	asIScriptObject* object;
	int ref_count;
	bool gc_flag;
	// Finds a property along with its address. The last one is preferred, as a class comes after what it inherits.
	void* find_property(const std::string& name, int* type_id) {
		if (!object) return nullptr;
		asITypeInfo* type = object->GetObjectType();
		for (uint32_t i = type->GetPropertyCount(); i > 0; i--) {
			const char* property_name = nullptr;
			if (type->GetProperty(i - 1, &property_name, type_id) >= 0 && name == property_name) return object->GetAddressOfProperty(i - 1);
		}
		return nullptr;
	}
	static CScriptDictionary* call_failure(const std::string& reason, CScriptDictionary* args, CScriptArray* errors) {
		if (args) {
			args->DeleteAll();
			args->Release();
		}
		if (errors) {
			std::string blank;
			errors->InsertLast((void*)&reason);
			errors->InsertLast(&blank);
			errors->InsertLast(&blank);
			errors->Release();
		}
		return nullptr;
	}
public:
	script_object(asIScriptObject* object) : object(object), ref_count(1), gc_flag(false) {
		object->AddRef();
		g_script_engine->NotifyGarbageCollectorOfNewObject(this, g_script_engine->GetTypeInfoByName("script_object"));
	}
	~script_object() { release_references(nullptr); }
	void add_ref() {
		gc_flag = false;
		asAtomicInc(ref_count);
	}
	void release() {
		gc_flag = false;
		if (asAtomicDec(ref_count) < 1) delete this;
	}
	int get_ref_count() { return ref_count; }
	void set_gc_flag() { gc_flag = true; }
	bool get_gc_flag() { return gc_flag; }
	void enum_references(asIScriptEngine* engine) { if (object) engine->GCEnumCallback(object); }
	void release_references(asIScriptEngine* engine) {
		asIScriptObject* old = object;
		object = nullptr;
		if (old) old->Release();
	}
	asITypeInfo* get_type() { return object ? object->GetObjectType() : nullptr; }
	asIScriptObject* get_pointer() { return object; }
	void set_object(asIScriptObject* new_object) {
		asIScriptObject* old = object;
		object = new_object;
		if (object) object->AddRef();
		if (old) old->Release();
	}
	bool equals(script_object* other) { return other && object == other->object; }
	void cast(void** out, int type_id) {
		*out = nullptr;
		if (object) g_script_engine->RefCastObject(object, object->GetObjectType(), g_script_engine->GetTypeInfoById(type_id), out);
	}
	bool get(const std::string& name, void* value, int type_id) {
		int property_type;
		void* property = find_property(name, &property_type);
		if (!property) return false;
		if (is_primitive(property_type)) return is_primitive(type_id) && convert_number(value, type_id, property, property_type);
		if (is_primitive(type_id) || !type_id) return false;
		bool is_handle = property_type & asTYPEID_OBJHANDLE;
		void* source = is_handle ? *(void**)property : property;
		asITypeInfo* type = g_script_engine->GetTypeInfoById(property_type);
		asITypeInfo* value_type = g_script_engine->GetTypeInfoById(type_id);
		if (type_id & asTYPEID_OBJHANDLE) {
			if ((property_type & asTYPEID_HANDLETOCONST) && !(type_id & asTYPEID_HANDLETOCONST)) return false;
			if (!source) {
				*(void**)value = nullptr;
				return true;
			}
			g_script_engine->RefCastObject(source, type, value_type, (void**)value);
			return *(void**)value != nullptr;
		}
		return source && get_actual_type(source, type) == value_type && g_script_engine->AssignScriptObject(value, source, value_type) >= 0;
	}
	bool set(const std::string& name, void* value, int type_id) {
		int property_type;
		void* property = find_property(name, &property_type);
		return property && script_store_value(property, property_type, value, type_id);
	}
	script_object* get_object(const std::string& name) {
		int property_type;
		void* property = find_property(name, &property_type);
		if (!property || !(property_type & asTYPEID_SCRIPTOBJECT) || (property_type & asTYPEID_HANDLETOCONST)) return nullptr;
		asIScriptObject* source = (asIScriptObject*)(property_type & asTYPEID_OBJHANDLE ? *(void**)property : property);
		if (!source || (g_script_engine->GetTypeInfoById(property_type)->GetFlags() & asOBJ_FUNCDEF)) return nullptr;
		return new script_object(source);
	}
	CScriptDictionary* call(const std::string& method, CScriptDictionary* args, CScriptArray* errors, int max_statement_count) {
		asIScriptFunction* func = nullptr;
		if (object) func = method.find('(') == std::string::npos ? object->GetObjectType()->GetMethodByName(method.c_str(), false) : object->GetObjectType()->GetMethodByDecl(method.c_str(), false);
		if (!func) return call_failure("ERROR: There is no method " + method + ", or several of them.", args, errors);
		return script_call(func, object, args, errors, max_statement_count);
	}
	CScriptDictionary* call_function(asIScriptFunction* func, CScriptDictionary* args, CScriptArray* errors, int max_statement_count) {
		asITypeInfo* type = func ? func->GetObjectType() : nullptr;
		if (!object || !type || !(object->GetObjectType()->DerivesFrom(type) || object->GetObjectType()->Implements(type))) return call_failure("ERROR: The function isn't a method of the object.", args, errors);
		return script_call(func, object, args, errors, max_statement_count);
	}
};
static script_object* script_object_factory(void* value, int type_id) {
	if (!type_id || (type_id & asTYPEID_OBJHANDLE) && !*(void**)value) throw Poco::NullPointerException("script_object needs an object");
	if (!(type_id & asTYPEID_OBJHANDLE)) throw Poco::InvalidArgumentException("script_object needs a handle, put @ in front of the object"); // Otherwise it would refer to a copy.
	asITypeInfo* type = g_script_engine->GetTypeInfoById(type_id);
	if (!type || !(type->GetFlags() & asOBJ_SCRIPT_OBJECT) || (type_id & asTYPEID_HANDLETOCONST)) throw Poco::InvalidArgumentException("script_object needs a handle to an object of a script class that isn't const");
	return new script_object(*(asIScriptObject**)value);
}

static asITypeInfo* script_get_type(void* value, int type_id) {
	asITypeInfo* type = g_script_engine->GetTypeInfoById(type_id);
	if (!type || (type->GetFlags() & asOBJ_FUNCDEF)) return type;
	void* object = type_id & asTYPEID_OBJHANDLE ? *(void**)value : value;
	return get_actual_type(object, type);
}
static std::string script_type_get_name(asITypeInfo* type) { return type->GetName(); }
static std::string script_type_get_namespace_name(asITypeInfo* type) { return type->GetNamespace() ? type->GetNamespace() : ""; }
static std::string script_type_get_decl(asITypeInfo* type) { return g_script_engine->GetTypeDeclaration(type->GetTypeId(), true); }
static std::string script_type_get_module_name(asITypeInfo* type) { return type->GetModule() ? type->GetModule()->GetName() : ""; }
static bool script_type_get_is_class(asITypeInfo* type) { return is_script_class(type); }
static bool script_type_get_is_interface(asITypeInfo* type) { return (type->GetFlags() & asOBJ_SCRIPT_OBJECT) && !type->GetSize(); }
static bool script_type_get_is_enum(asITypeInfo* type) { return type->GetFlags() & asOBJ_ENUM; }
static bool script_type_get_is_shared(asITypeInfo* type) { return type->GetFlags() & asOBJ_SHARED; }
static bool script_type_get_is_abstract(asITypeInfo* type) { return type->GetFlags() & asOBJ_ABSTRACT; }
static bool script_type_get_is_final(asITypeInfo* type) { return is_script_class(type) && (type->GetFlags() & asOBJ_NOINHERIT); }
static bool script_type_derives_from(asITypeInfo* type, asITypeInfo* other) { return other && type->DerivesFrom(other); }
static bool script_type_implements(asITypeInfo* type, asITypeInfo* other) { return other && type->Implements(other); }
static bool script_type_equals(asITypeInfo* type, asITypeInfo* other) { return type == other; }
static asIScriptFunction* script_type_get_method_by_index(asITypeInfo* type, uint32_t index) { return type->GetMethodByIndex(index); }
static asIScriptFunction* script_type_get_method_by_name(asITypeInfo* type, const std::string& name) { return type->GetMethodByName(name.c_str()); }
static asIScriptFunction* script_type_get_method_by_decl(asITypeInfo* type, const std::string& decl) { return type->GetMethodByDecl(decl.c_str()); }
static std::string script_type_get_property_name(asITypeInfo* type, uint32_t index) {
	const char* name = nullptr;
	return type->GetProperty(index, &name) >= 0 && name ? name : "";
}
static std::string script_type_get_property_decl(asITypeInfo* type, uint32_t index) {
	const char* decl = type->GetPropertyDeclaration(index, true);
	std::string result = decl ? decl : "";
	size_t reference = result.rfind("& "); // Tells that the object is stored elsewhere, which isn't part of what the script declared.
	if (reference != std::string::npos) result.erase(reference, 1);
	return result;
}
static asITypeInfo* script_type_get_property_type(asITypeInfo* type, uint32_t index) {
	int type_id;
	return type->GetProperty(index, nullptr, &type_id) >= 0 ? g_script_engine->GetTypeInfoById(type_id) : nullptr;
}
static bool script_type_is_property_private(asITypeInfo* type, uint32_t index) {
	bool result = false;
	type->GetProperty(index, nullptr, nullptr, &result);
	return result;
}
static bool script_type_is_property_protected(asITypeInfo* type, uint32_t index) {
	bool result = false;
	type->GetProperty(index, nullptr, nullptr, nullptr, &result);
	return result;
}
static std::string script_type_get_enum_value_name(asITypeInfo* type, uint32_t index) {
	const char* name = type->GetEnumValueByIndex(index, nullptr);
	return name ? name : "";
}
static asINT64 script_type_get_enum_value(asITypeInfo* type, uint32_t index) {
	asINT64 value = 0;
	type->GetEnumValueByIndex(index, &value);
	switch (type->GetUnderlyingTypeId()) { // Negative values are given without their upper bits.
		case asTYPEID_INT8: return int8_t(value);
		case asTYPEID_INT16: return int16_t(value);
		case asTYPEID_INT32: return int32_t(value);
	}
	return value;
}
// Whether the values in a dictionary can be passed to a constructor. A number is accepted for any type of number, which script_call converts.
static bool factory_accepts(asIScriptFunction* factory, CScriptDictionary* args) {
	if (factory->GetParamCount() != (args ? args->GetSize() : 0)) return false;
	for (uint32_t i = 0; i < factory->GetParamCount(); i++) {
		int type_id;
		factory->GetParam(i, &type_id);
		CScriptDictionary::CIterator value = args->find(std::to_string(i + 1));
		if (value == args->end() || is_primitive(type_id) != is_primitive(value.GetTypeId())) return false;
		if (is_primitive(type_id)) continue;
		asITypeInfo* type = g_script_engine->GetTypeInfoById(type_id);
		asITypeInfo* value_type = g_script_engine->GetTypeInfoById(value.GetTypeId());
		if (!type || !value_type || type != value_type && !value_type->DerivesFrom(type) && !value_type->Implements(type)) return false;
	}
	return true;
}
static script_object* script_type_create(asITypeInfo* type, CScriptDictionary* args, CScriptArray* errors) {
	asIScriptFunction* factory = nullptr;
	if (is_script_class(type) && !(type->GetFlags() & asOBJ_ABSTRACT)) {
		for (uint32_t i = 0; i < type->GetFactoryCount() && !factory; i++) {
			if (factory_accepts(type->GetFactoryByIndex(i), args)) factory = type->GetFactoryByIndex(i);
		}
	}
	if (!factory) {
		std::string reason = "ERROR: There is no constructor of " + script_type_get_decl(type) + " for these arguments.";
		if (errors) {
			errors->InsertLast(&reason);
			errors->Release();
		}
		if (args) args->Release();
		return nullptr;
	}
	CScriptDictionary* result = script_call(factory, nullptr, args, errors);
	if (!result) return nullptr;
	script_object* object = nullptr;
	CScriptDictionary::CIterator value = result->find("0");
	if (value != result->end() && *(void**)value.GetAddressOfValue()) object = new script_object(*(asIScriptObject**)value.GetAddressOfValue());
	result->Release();
	return object;
}

// Copies the state of a module to a new version of it. Objects of classes that the module declares are recreated with the new version of their class, while anything else is moved or copied, and searched for such objects if it can contain any.
class module_migration {
	struct job {
		void* target; // The same as source for something that is kept, in which only the references to objects of the module must change.
		void* source;
		asITypeInfo* target_type;
		asITypeInfo* source_type;
	};
	asIScriptModule* from;
	asIScriptModule* to;
	std::unordered_map<int, int> types;
	std::unordered_map<void*, std::pair<void*, asITypeInfo*>> objects;
	std::vector<job> jobs; // Used instead of recursion, as a long chain of objects would exhaust the stack.
	std::vector<std::pair<void*, asITypeInfo*>> held; // Anything that must stay alive until the end.

	static asITypeInfo* get_type(int type_id) { return g_script_engine->GetTypeInfoById(type_id); }
	static bool is_named(asITypeInfo* type, const char* name) { return !(type->GetFlags() & asOBJ_SCRIPT_OBJECT) && !strcmp(type->GetName(), name); }
	static bool is_container(asITypeInfo* type) { return is_named(type, "array") || is_named(type, "grid") || is_named(type, "dictionary") || is_named(type, "any") || is_named(type, "ref") || is_named(type, "script_object"); }
	static bool is_counted(asITypeInfo* type) { return (type->GetFlags() & asOBJ_REF) && !(type->GetFlags() & (asOBJ_SCOPED | asOBJ_NOHANDLE)); }
	bool is_from_module(asITypeInfo* type) {
		if (!type) return false;
		for (uint32_t i = 0; i < type->GetSubTypeCount(); i++) {
			if (is_from_module(type->GetSubType(i))) return true;
		}
		return !type->GetSubTypeCount() && type->GetModule() == from;
	}
	// The type with the same declaration in the new version, or a negative value.
	int find_type(int type_id) {
		if (!is_from_module(get_type(type_id))) return type_id;
		auto known = types.find(type_id);
		if (known != types.end()) return known->second;
		std::string decl = g_script_engine->GetTypeDeclaration(type_id, true);
		return types[type_id] = to->GetTypeIdByDecl(decl.c_str());
	}
	void hold(void* object, asITypeInfo* type) {
		if (!is_counted(type)) return;
		g_script_engine->AddRefScriptObject(object, type);
		held.emplace_back(object, type);
	}
	void add_job(void* target, void* source, asITypeInfo* target_type, asITypeInfo* source_type) {
		if (is_counted(source_type) && objects.emplace(source, std::make_pair(target, target_type)).second) {
			hold(source, source_type);
			hold(target, target_type);
		}
		jobs.push_back({target, source, target_type, source_type});
		if (!is_script_class(source_type)) return;
		// Handles can refer to the objects inside of this one, so these must be known at once.
		for (uint32_t i = 0; i < target_type->GetPropertyCount(); i++) {
			int target_id, source_id;
			int s = find_property(target_type, i, source_type, &target_id, &source_id);
			if (s < 0 || is_primitive(target_id) || (target_id & asTYPEID_OBJHANDLE)) continue;
			void* target_property = ((asIScriptObject*)target)->GetAddressOfProperty(i);
			void* source_property = ((asIScriptObject*)source)->GetAddressOfProperty(s);
			if (target_property && source_property) add_job(target_property, source_property, get_type(target_id), get_type(source_id));
		}
	}
	// Returns the index of the property in the old version of a class, or -1 if it is new or has another type.
	int find_property(asITypeInfo* target_type, uint32_t index, asITypeInfo* source_type, int* target_id, int* source_id) {
		const char* name = nullptr;
		target_type->GetProperty(index, &name, target_id);
		for (uint32_t i = source_type->GetPropertyCount(); i > 0; i--) {
			const char* source_name = nullptr;
			source_type->GetProperty(i - 1, &source_name, source_id);
			if (!strcmp(name, source_name)) return find_type(*source_id) == *target_id ? i - 1 : -1;
		}
		return -1;
	}
	asIScriptFunction* convert_function(asIScriptFunction* func, int type_id) {
		asIScriptFunction* result = nullptr;
		if (func->GetFuncType() == asFUNC_DELEGATE) {
			int id;
			asIScriptFunction* method = func->GetDelegateFunction();
			void* object = convert(func->GetDelegateObject(), func->GetDelegateObjectType()->GetTypeId(), id);
			if (!object) return nullptr;
			if (object == func->GetDelegateObject()) return func;
			result = g_script_engine->CreateDelegate(get_type(id)->GetMethodByDecl(method->GetDeclaration(false, true)), object);
			if (result) held.emplace_back(result, get_type(type_id));
		} else if (func->GetModule() != from) return func;
		else result = to->GetFunctionByDecl(func->GetDeclaration(true, true));
		return result && function_matches_signature(result, get_type(type_id)->GetFuncdefSignature()) ? result : nullptr;
	}
	// Returns what takes the place of an object, which can be the object itself, or null if its class is gone.
	void* convert(void* object, int type_id, int& new_id) {
		auto known = objects.find(object);
		if (known != objects.end()) {
			new_id = known->second.second->GetTypeId();
			return known->second.first;
		}
		asITypeInfo* type = get_actual_type(object, get_type(type_id));
		new_id = type ? find_type(type->GetTypeId()) : -1;
		if (new_id < 0) return nullptr;
		asITypeInfo* new_type = get_type(new_id);
		if (new_type == type) {
			if (is_script_class(type) || is_container(type)) add_job(object, object, type, type);
			return object;
		}
		void* result = nullptr;
		if (is_script_class(type)) {
			if (is_script_class(new_type) && !(new_type->GetFlags() & asOBJ_ABSTRACT)) result = g_script_engine->CreateUninitializedScriptObject(new_type);
		} else if (is_named(type, "array")) result = CScriptArray::Create(new_type);
		else if (is_named(type, "grid")) result = CScriptGrid::Create(new_type);
		if (!result) return nullptr;
		add_job(result, object, new_type, type);
		g_script_engine->ReleaseScriptObject(result, new_type);
		return result;
	}
	bool convert_handle(void* object, int type_id, int new_type_id, void*& result) {
		result = nullptr;
		if (!object) return true;
		asITypeInfo* new_type = get_type(new_type_id);
		if (new_type->GetFlags() & asOBJ_FUNCDEF) {
			result = convert_function((asIScriptFunction*)object, new_type_id);
			return result;
		}
		int id;
		void* converted = convert(object, type_id, id);
		if (!converted) return false;
		asITypeInfo* type = get_type(id);
		if (type != new_type && !type->DerivesFrom(new_type) && !type->Implements(new_type)) return false;
		result = converted;
		return true;
	}
	bool migrate(void* target, int target_id, void* source, int source_id) {
		if (!target || !source || find_type(source_id) != target_id) return false;
		if (is_primitive(target_id)) return target == source || convert_number(target, target_id, source, source_id);
		if (!(target_id & asTYPEID_OBJHANDLE)) {
			add_job(target, source, get_type(target_id), get_type(source_id));
			return true;
		}
		void* handle;
		void* old = *(void**)target;
		if (!convert_handle(*(void**)source, source_id, target_id, handle)) return false;
		if (handle == old) return true;
		asITypeInfo* type = get_type(target_id);
		if (handle) g_script_engine->AddRefScriptObject(handle, type);
		*(void**)target = handle;
		if (old) g_script_engine->ReleaseScriptObject(old, type);
		return true;
	}
	void migrate_element(void* target, int target_id, void* source, int source_id) {
		if (migrate(target, target_id, source, source_id) || target != source || !(target_id & asTYPEID_OBJHANDLE)) return;
		void* old = *(void**)target; // An object whose class is gone.
		*(void**)target = nullptr;
		if (old) g_script_engine->ReleaseScriptObject(old, get_type(target_id));
	}
	// Used for a value in a dictionary or any. The store function saves a value of a type and returns the address of the object that was saved, or removes the value if the type is 0.
	template <class T> void migrate_stored(void* value, int type_id, bool in_place, T store) {
		if (!type_id) return;
		int new_id = find_type(type_id);
		if (new_id < 0) store(nullptr, 0);
		else if (is_primitive(type_id)) {
			if (!in_place || new_id != type_id) store(value, new_id);
		} else if (type_id & asTYPEID_OBJHANDLE) {
			void* handle;
			void* old = *(void**)value;
			if (!convert_handle(old, type_id, new_id, handle)) store(nullptr, 0);
			else if (!in_place || handle != old) store(&handle, new_id);
		} else if (new_id == type_id) {
			asITypeInfo* type = get_type(type_id);
			void* object = in_place ? value : store(value, type_id);
			if (object && (is_script_class(type) || is_container(type))) add_job(object, object, type, type);
		} else {
			asITypeInfo* type = get_type(type_id);
			asITypeInfo* new_type = get_type(new_id);
			hold(value, type);
			void* object = is_script_class(type) && is_script_class(new_type) ? g_script_engine->CreateUninitializedScriptObject(new_type) : is_named(type, "array") ? CScriptArray::Create(new_type) : nullptr;
			void* saved = object ? store(object, new_id) : store(nullptr, 0);
			if (object) g_script_engine->ReleaseScriptObject(object, new_type);
			if (saved) add_job(saved, value, new_type, type);
		}
	}
	void migrate_dictionary(CScriptDictionary* target, CScriptDictionary* source) {
		std::vector<std::string> keys;
		for (CScriptDictionary::CIterator i = source->begin(); i != source->end(); i++) keys.push_back(i.GetKey());
		if (target != source) target->DeleteAll();
		for (const std::string& key : keys) {
			CScriptDictionary::CIterator i = source->find(key);
			migrate_stored((void*)i.GetAddressOfValue(), i.GetTypeId(), target == source, [&](void* value, int type_id) -> void* {
				if (!type_id) {
					target->Delete(key);
					return nullptr;
				}
				target->Set(key, value, type_id);
				return (void*)target->find(key).GetAddressOfValue();
			});
		}
	}
	void migrate_any(CScriptAny* target, CScriptAny* source) {
		int type_id = source->GetTypeId();
		if (type_id && is_primitive(type_id) && find_type(type_id) == type_id) {
			if (target != source) target->CopyFrom(source);
			return;
		}
		void* value = source->GetAddressOfValue();
		asINT64 number = 0;
		if (is_primitive(type_id)) source->Retrieve(&number, type_id);
		migrate_stored(is_primitive(type_id) ? (void*)&number : type_id & asTYPEID_OBJHANDLE ? (void*)&value : value, type_id, target == source, [&](void* value, int type_id) -> void* {
			asINT64 nothing = 0;
			if (!type_id) target->Store(nothing);
			else target->Store(value, type_id);
			return target->GetAddressOfValue();
		});
	}
	static bool can_assign(asITypeInfo* type) {
		if (type->GetFlags() & asOBJ_POD) return true;
		for (uint32_t i = 0; i < type->GetMethodCount(); i++) {
			asIScriptFunction* method = type->GetMethodByIndex(i);
			int type_id;
			if (!strcmp(method->GetName(), "opAssign") && method->GetParamCount() == 1 && method->GetParam(0, &type_id) >= 0 && type_id == type->GetTypeId()) return true;
		}
		return false;
	}
	void run(const job& j) {
		if (is_script_class(j.source_type)) {
			for (uint32_t i = 0; i < j.target_type->GetPropertyCount(); i++) {
				int target_id, source_id;
				int s = find_property(j.target_type, i, j.source_type, &target_id, &source_id);
				if (s < 0 || !is_primitive(target_id) && !(target_id & asTYPEID_OBJHANDLE)) continue; // Objects have a job of their own.
				migrate_element(((asIScriptObject*)j.target)->GetAddressOfProperty(i), target_id, ((asIScriptObject*)j.source)->GetAddressOfProperty(s), source_id);
			}
		} else if (is_named(j.source_type, "array")) {
			CScriptArray* target = (CScriptArray*)j.target;
			CScriptArray* source = (CScriptArray*)j.source;
			if (target == source && is_primitive(source->GetElementTypeId())) return;
			if (target != source) target->Resize(source->GetSize());
			for (uint32_t i = 0; i < source->GetSize() && i < target->GetSize(); i++) migrate_element(target->At(i), target->GetElementTypeId(), source->At(i), source->GetElementTypeId());
		} else if (is_named(j.source_type, "grid")) {
			CScriptGrid* target = (CScriptGrid*)j.target;
			CScriptGrid* source = (CScriptGrid*)j.source;
			if (target == source && is_primitive(source->GetElementTypeId())) return;
			if (target != source) target->Resize(source->GetWidth(), source->GetHeight());
			for (uint32_t y = 0; y < source->GetHeight(); y++) {
				for (uint32_t x = 0; x < source->GetWidth(); x++) migrate_element(target->At(x, y), target->GetElementTypeId(), source->At(x, y), source->GetElementTypeId());
			}
		} else if (is_named(j.source_type, "dictionary")) migrate_dictionary((CScriptDictionary*)j.target, (CScriptDictionary*)j.source);
		else if (is_named(j.source_type, "any")) migrate_any((CScriptAny*)j.target, (CScriptAny*)j.source);
		else if (is_named(j.source_type, "ref")) {
			CScriptHandle* source = (CScriptHandle*)j.source;
			int id;
			void* object = source->GetRef() ? convert(source->GetRef(), source->GetTypeId(), id) : nullptr;
			((CScriptHandle*)j.target)->Set(object, object ? get_type(id) : nullptr);
		} else if (is_named(j.source_type, "weakref") || is_named(j.source_type, "const_weakref")) {
			asITypeInfo* type = j.source_type->GetSubType();
			void* old = ((CScriptWeakRef*)j.source)->Get();
			if (!old) return;
			void* object;
			if (convert_handle(old, type->GetTypeId(), j.target_type->GetSubType()->GetTypeId(), object)) {
				g_script_engine->AddRefScriptObject(object, j.target_type->GetSubType());
				((CScriptWeakRef*)j.target)->Set(object);
			}
			g_script_engine->ReleaseScriptObject(old, type);
		} else if (is_named(j.source_type, "script_object")) {
			asIScriptObject* object = ((script_object*)j.source)->get_pointer();
			int id;
			((script_object*)j.target)->set_object(object ? (asIScriptObject*)convert(object, object->GetTypeId(), id) : nullptr);
		} else if (j.target != j.source && j.target_type == j.source_type && can_assign(j.source_type)) g_script_engine->AssignScriptObject(j.target, j.source, j.source_type);
	}
public:
	module_migration(asIScriptModule* from, asIScriptModule* to) : from(from), to(to) {}
	~module_migration() { for (auto& i : held) g_script_engine->ReleaseScriptObject(i.first, i.second); }
	void run() {
		std::unordered_map<std::string, uint32_t> globals;
		const char* name;
		const char* name_space;
		int source_id, target_id;
		bool is_const;
		for (uint32_t i = 0; i < from->GetGlobalVarCount(); i++) {
			if (from->GetGlobalVar(i, &name, &name_space, nullptr, &is_const) >= 0 && !is_const) globals[std::string(name_space) + "::" + name] = i;
		}
		// Objects come first, so that handles to them are known to refer to them.
		for (bool handles : {false, true}) {
			for (uint32_t i = 0; i < to->GetGlobalVarCount(); i++) {
				if (to->GetGlobalVar(i, &name, &name_space, &target_id, &is_const) < 0 || is_const || ((target_id & asTYPEID_OBJHANDLE) != 0) != handles) continue;
				auto source = globals.find(std::string(name_space) + "::" + name);
				if (source == globals.end()) continue;
				from->GetGlobalVar(source->second, nullptr, nullptr, &source_id);
				migrate(to->GetAddressOfGlobalVar(i), target_id, from->GetAddressOfGlobalVar(source->second), source_id);
			}
		}
		while (!jobs.empty()) {
			job j = jobs.back();
			jobs.pop_back();
			run(j);
		}
	}
};
void script_module_copy_globals(asIScriptModule* from, asIScriptModule* to) { module_migration(from, to).run(); }

void RegisterScriptReflection(asIScriptEngine* engine) {
	engine->RegisterObjectType(_O("script_type"), 0, asOBJ_REF);
	engine->RegisterObjectBehaviour(_O("script_type"), asBEHAVE_ADDREF, _O("void f()"), asMETHOD(asITypeInfo, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_type"), asBEHAVE_RELEASE, _O("void f()"), asMETHOD(asITypeInfo, Release), asCALL_THISCALL);
	engine->RegisterObjectType(_O("script_object"), 0, asOBJ_REF | asOBJ_GC);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_FACTORY, _O("script_object@ f(const ?&in object)"), asFUNCTION(script_object_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_ADDREF, _O("void f()"), asMETHOD(script_object, add_ref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_RELEASE, _O("void f()"), asMETHOD(script_object, release), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_GETREFCOUNT, _O("int f()"), asMETHOD(script_object, get_ref_count), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_SETGCFLAG, _O("void f()"), asMETHOD(script_object, set_gc_flag), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_GETGCFLAG, _O("bool f()"), asMETHOD(script_object, get_gc_flag), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_ENUMREFS, _O("void f(int&in)"), asMETHOD(script_object, enum_references), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_object"), asBEHAVE_RELEASEREFS, _O("void f(int&in)"), asMETHOD(script_object, release_references), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("script_type@+ get_type() property"), asMETHOD(script_object, get_type), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("bool opEquals(script_object@+ other)"), asMETHOD(script_object, equals), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("void opCast(?&out object)"), asMETHOD(script_object, cast), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("bool get(const string&in name, ?&out value)"), asMETHOD(script_object, get), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("bool set(const string&in name, const ?&in value)"), asMETHOD(script_object, set), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("script_object@ get_object(const string&in name)"), asMETHOD(script_object, get_object), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("dictionary@ call(const string&in method, dictionary@ args = null, string[]@ errors = null, int max_statement_count = 0)"), asMETHOD(script_object, call), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_object"), _O("dictionary@ call(script_function@+ method, dictionary@ args = null, string[]@ errors = null, int max_statement_count = 0)"), asMETHOD(script_object, call_function), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_name() property"), asFUNCTION(script_type_get_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_namespace_name() property"), asFUNCTION(script_type_get_namespace_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_decl() property"), asFUNCTION(script_type_get_decl), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_module_name() property"), asFUNCTION(script_type_get_module_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_type@+ get_base_type() property"), asMETHOD(asITypeInfo, GetBaseType), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_class() property"), asFUNCTION(script_type_get_is_class), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_interface() property"), asFUNCTION(script_type_get_is_interface), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_enum() property"), asFUNCTION(script_type_get_is_enum), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_shared() property"), asFUNCTION(script_type_get_is_shared), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_abstract() property"), asFUNCTION(script_type_get_is_abstract), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool get_is_final() property"), asFUNCTION(script_type_get_is_final), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool opEquals(script_type@+ other)"), asFUNCTION(script_type_equals), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool derives_from(script_type@+ type)"), asFUNCTION(script_type_derives_from), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool implements(script_type@+ type)"), asFUNCTION(script_type_implements), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_object@ create(dictionary@ args = null, string[]@ errors = null)"), asFUNCTION(script_type_create), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("uint get_interface_count()"), asMETHOD(asITypeInfo, GetInterfaceCount), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_type@+ get_interface(uint index)"), asMETHOD(asITypeInfo, GetInterface), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("uint get_method_count()"), asMETHOD(asITypeInfo, GetMethodCount), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_function@+ get_method_by_index(uint index)"), asFUNCTION(script_type_get_method_by_index), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_function@+ get_method_by_name(const string&in name)"), asFUNCTION(script_type_get_method_by_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_function@+ get_method_by_decl(const string&in decl)"), asFUNCTION(script_type_get_method_by_decl), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("uint get_property_count()"), asMETHOD(asITypeInfo, GetPropertyCount), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_property_name(uint index)"), asFUNCTION(script_type_get_property_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_property_decl(uint index)"), asFUNCTION(script_type_get_property_decl), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("script_type@+ get_property_type(uint index)"), asFUNCTION(script_type_get_property_type), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool is_property_private(uint index)"), asFUNCTION(script_type_is_property_private), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("bool is_property_protected(uint index)"), asFUNCTION(script_type_is_property_protected), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("uint get_enum_value_count()"), asMETHOD(asITypeInfo, GetEnumValueCount), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_type"), _O("string get_enum_value_name(uint index)"), asFUNCTION(script_type_get_enum_value_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_type"), _O("int64 get_enum_value(uint index)"), asFUNCTION(script_type_get_enum_value), asCALL_CDECL_OBJFIRST);
	engine->RegisterGlobalFunction(_O("script_type@+ script_get_type(const ?&in value)"), asFUNCTION(script_get_type), asCALL_CDECL);
}
