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
#include <obfuscate.h>
#include <Poco/Exception.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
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
	switch (g_ScriptEngine->GetSizeOfPrimitiveType(dst_type)) { // Enums can have any of these sizes too.
		case 1: *(asINT8*)dst = asINT8(asINT64(value)); return true;
		case 2: *(asINT16*)dst = asINT16(asINT64(value)); return true;
		case 4: *(asINT32*)dst = asINT32(asINT64(value)); return true;
		case 8: *(asINT64*)dst = asINT64(value); return true;
	}
	return false;
}
static bool convert_number(void* dst, int dst_type, const void* src, int src_type) {
	switch (src_type) {
		case asTYPEID_BOOL: return store_number(dst, dst_type, asINT64(*(const bool*)src));
		case asTYPEID_UINT8: return store_number(dst, dst_type, asINT64(*(const asBYTE*)src));
		case asTYPEID_UINT16: return store_number(dst, dst_type, asINT64(*(const asWORD*)src));
		case asTYPEID_UINT32: return store_number(dst, dst_type, asINT64(*(const asDWORD*)src));
		case asTYPEID_UINT64: return store_number(dst, dst_type, *(const asQWORD*)src);
		case asTYPEID_FLOAT: return store_number(dst, dst_type, *(const float*)src);
		case asTYPEID_DOUBLE: return store_number(dst, dst_type, *(const double*)src);
	}
	switch (g_ScriptEngine->GetSizeOfPrimitiveType(src_type)) {
		case 1: return store_number(dst, dst_type, asINT64(*(const asINT8*)src));
		case 2: return store_number(dst, dst_type, asINT64(*(const asINT16*)src));
		case 4: return store_number(dst, dst_type, asINT64(*(const asINT32*)src));
		case 8: return store_number(dst, dst_type, *(const asINT64*)src);
	}
	return false;
}
// The class that an object really has, which can derive from the one that is known about it.
static asITypeInfo* get_actual_type(void* object, asITypeInfo* type) { return object && type && (type->GetFlags() & asOBJ_SCRIPT_OBJECT) ? ((asIScriptObject*)object)->GetObjectType() : type; }

class script_object {
	asIScriptObject* object;
	int ref_count;
	bool gc_flag;
	// Finds a property along with its address. The last one is preferred, as a class comes after what it inherits.
	void* find_property(const std::string& name, int* type_id) {
		if (!object) return nullptr;
		asITypeInfo* type = object->GetObjectType();
		for (asUINT i = type->GetPropertyCount(); i > 0; i--) {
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
		g_ScriptEngine->NotifyGarbageCollectorOfNewObject(this, g_ScriptEngine->GetTypeInfoByName("script_object"));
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
	bool equals(script_object* other) { return other && object == other->object; }
	void cast(void** out, int type_id) {
		*out = nullptr;
		if (object) g_ScriptEngine->RefCastObject(object, object->GetObjectType(), g_ScriptEngine->GetTypeInfoById(type_id), out);
	}
	bool get(const std::string& name, void* value, int type_id) {
		int property_type;
		void* property = find_property(name, &property_type);
		if (!property) return false;
		if (is_primitive(property_type)) return is_primitive(type_id) && convert_number(value, type_id, property, property_type);
		if (is_primitive(type_id) || !type_id) return false;
		bool is_handle = property_type & asTYPEID_OBJHANDLE;
		void* source = is_handle ? *(void**)property : property;
		asITypeInfo* type = g_ScriptEngine->GetTypeInfoById(property_type);
		asITypeInfo* value_type = g_ScriptEngine->GetTypeInfoById(type_id);
		if (type_id & asTYPEID_OBJHANDLE) {
			if ((property_type & asTYPEID_HANDLETOCONST) && !(type_id & asTYPEID_HANDLETOCONST)) return false;
			if (!source) {
				*(void**)value = nullptr;
				return true;
			}
			g_ScriptEngine->RefCastObject(source, type, value_type, (void**)value);
			return *(void**)value != nullptr;
		}
		return source && get_actual_type(source, type) == value_type && g_ScriptEngine->AssignScriptObject(value, source, value_type) >= 0;
	}
	bool set(const std::string& name, void* value, int type_id) {
		int property_type;
		void* property = find_property(name, &property_type);
		if (!property) return false;
		if (is_primitive(property_type)) return is_primitive(type_id) && convert_number(property, property_type, value, type_id);
		if (is_primitive(type_id)) return false;
		void* source = !type_id ? nullptr : type_id & asTYPEID_OBJHANDLE ? *(void**)value : value;
		asITypeInfo* type = g_ScriptEngine->GetTypeInfoById(property_type);
		asITypeInfo* value_type = g_ScriptEngine->GetTypeInfoById(type_id);
		if (property_type & asTYPEID_OBJHANDLE) {
			void* handle = nullptr;
			if (source) {
				if (!(type_id & asTYPEID_OBJHANDLE)) return false; // This is a copy that was made for the call.
				if ((type_id & asTYPEID_HANDLETOCONST) && !(property_type & asTYPEID_HANDLETOCONST)) return false;
				g_ScriptEngine->RefCastObject(source, value_type, type, &handle);
				if (!handle) return false;
			}
			void* old = *(void**)property;
			*(void**)property = handle;
			if (old) g_ScriptEngine->ReleaseScriptObject(old, type);
			return true;
		}
		return source && get_actual_type(source, value_type) == type && g_ScriptEngine->AssignScriptObject(property, source, type) >= 0;
	}
	script_object* get_object(const std::string& name) {
		int property_type;
		void* property = find_property(name, &property_type);
		if (!property || !(property_type & asTYPEID_SCRIPTOBJECT) || (property_type & asTYPEID_HANDLETOCONST)) return nullptr;
		asIScriptObject* source = (asIScriptObject*)(property_type & asTYPEID_OBJHANDLE ? *(void**)property : property);
		if (!source || (g_ScriptEngine->GetTypeInfoById(property_type)->GetFlags() & asOBJ_FUNCDEF)) return nullptr;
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
	asITypeInfo* type = g_ScriptEngine->GetTypeInfoById(type_id);
	if (!type || !(type->GetFlags() & asOBJ_SCRIPT_OBJECT) || (type_id & asTYPEID_HANDLETOCONST)) throw Poco::InvalidArgumentException("script_object needs a handle to an object of a script class that isn't const");
	return new script_object(*(asIScriptObject**)value);
}

static asITypeInfo* script_get_type(void* value, int type_id) {
	asITypeInfo* type = g_ScriptEngine->GetTypeInfoById(type_id);
	if (!type || (type->GetFlags() & asOBJ_FUNCDEF)) return type;
	void* object = type_id & asTYPEID_OBJHANDLE ? *(void**)value : value;
	return get_actual_type(object, type);
}
static std::string script_type_get_name(asITypeInfo* type) { return type->GetName(); }
static std::string script_type_get_namespace_name(asITypeInfo* type) { return type->GetNamespace() ? type->GetNamespace() : ""; }
static std::string script_type_get_decl(asITypeInfo* type) { return g_ScriptEngine->GetTypeDeclaration(type->GetTypeId(), true); }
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
static asIScriptFunction* script_type_get_method_by_index(asITypeInfo* type, asUINT index) { return type->GetMethodByIndex(index); }
static asIScriptFunction* script_type_get_method_by_name(asITypeInfo* type, const std::string& name) { return type->GetMethodByName(name.c_str()); }
static asIScriptFunction* script_type_get_method_by_decl(asITypeInfo* type, const std::string& decl) { return type->GetMethodByDecl(decl.c_str()); }
static std::string script_type_get_property_name(asITypeInfo* type, asUINT index) {
	const char* name = nullptr;
	return type->GetProperty(index, &name) >= 0 && name ? name : "";
}
static std::string script_type_get_property_decl(asITypeInfo* type, asUINT index) {
	const char* decl = type->GetPropertyDeclaration(index, true);
	std::string result = decl ? decl : "";
	size_t reference = result.rfind("& "); // Tells that the object is stored elsewhere, which isn't part of what the script declared.
	if (reference != std::string::npos) result.erase(reference, 1);
	return result;
}
static asITypeInfo* script_type_get_property_type(asITypeInfo* type, asUINT index) {
	int type_id;
	return type->GetProperty(index, nullptr, &type_id) >= 0 ? g_ScriptEngine->GetTypeInfoById(type_id) : nullptr;
}
static bool script_type_is_property_private(asITypeInfo* type, asUINT index) {
	bool result = false;
	type->GetProperty(index, nullptr, nullptr, &result);
	return result;
}
static bool script_type_is_property_protected(asITypeInfo* type, asUINT index) {
	bool result = false;
	type->GetProperty(index, nullptr, nullptr, nullptr, &result);
	return result;
}
static std::string script_type_get_enum_value_name(asITypeInfo* type, asUINT index) {
	const char* name = type->GetEnumValueByIndex(index, nullptr);
	return name ? name : "";
}
static asINT64 script_type_get_enum_value(asITypeInfo* type, asUINT index) {
	asINT64 value = 0;
	type->GetEnumValueByIndex(index, &value);
	switch (type->GetUnderlyingTypeId()) { // Negative values are given without their upper bits.
		case asTYPEID_INT8: return asINT8(value);
		case asTYPEID_INT16: return asINT16(value);
		case asTYPEID_INT32: return asINT32(value);
	}
	return value;
}
// Whether the values in a dictionary can be passed to a constructor. A number is accepted for any type of number, which script_call converts.
static bool factory_accepts(asIScriptFunction* factory, CScriptDictionary* args) {
	if (factory->GetParamCount() != (args ? args->GetSize() : 0)) return false;
	for (asUINT i = 0; i < factory->GetParamCount(); i++) {
		int type_id;
		factory->GetParam(i, &type_id);
		CScriptDictionary::CIterator value = args->find(std::to_string(i + 1));
		if (value == args->end() || is_primitive(type_id) != is_primitive(value.GetTypeId())) return false;
		if (is_primitive(type_id)) continue;
		asITypeInfo* type = g_ScriptEngine->GetTypeInfoById(type_id);
		asITypeInfo* value_type = g_ScriptEngine->GetTypeInfoById(value.GetTypeId());
		if (!type || !value_type || type != value_type && !value_type->DerivesFrom(type) && !value_type->Implements(type)) return false;
	}
	return true;
}
static script_object* script_type_create(asITypeInfo* type, CScriptDictionary* args, CScriptArray* errors) {
	asIScriptFunction* factory = nullptr;
	if (is_script_class(type) && !(type->GetFlags() & asOBJ_ABSTRACT)) {
		for (asUINT i = 0; i < type->GetFactoryCount() && !factory; i++) {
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
