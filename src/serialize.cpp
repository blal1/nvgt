/* serialize.cpp - code for data serialization routines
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

// Protocol format: the first 4 bytes are a magic header. Dictionaries serialized by old versions of NVGT begin with \x0e\x16\x07\x14 and are still readable by deserialize() below (see deserialize_legacy). Anything written from now on begins with "\x0e\x16\x07\x04" followed by a 4 byte revision number and is read/written using the tagged value_tag format implemented in this file.
// Revision 0 is a tree of values. Revision 1 is only written if there are objects of classes that implement auto_serializable, see object_writer.

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <angelscript.h>
#include <Poco/BinaryReader.h>
#include <Poco/BinaryWriter.h>
#include <Poco/MemoryStream.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/NameValueCollection.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
#include "jolt.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h"
#include "script_reflection.h"
#include "serialize.h"

int g_StringTypeid = 0;
static int g_DictionaryTypeId = 0;
static int string_type_id() {
	if (!g_StringTypeid) g_StringTypeid = g_ScriptEngine->GetStringFactory();
	return g_StringTypeid;
}
static int dictionary_type_id() {
	if (!g_DictionaryTypeId) g_DictionaryTypeId = g_ScriptEngine->GetTypeInfoByName("dictionary")->GetTypeId();
	return g_DictionaryTypeId;
}
static int dictionary_handle_type_id() { return dictionary_type_id() | asTYPEID_OBJHANDLE; }
// The module of whatever script function is currently calling into us, needed to resolve array element types and user script classes by name/declaration when deserializing.
static asIScriptModule* current_module() {
	asIScriptContext* ctx = asGetActiveContext();
	asIScriptFunction* func = ctx ? ctx->GetFunction(0) : nullptr;
	return func ? func->GetModule() : nullptr;
}

// Every value we know how to (de)serialize is prefixed with one of these tags. Add a new entry plus a branch in write_value/read_value below to teach serialize() about another type.
enum class value_tag : unsigned char {
	boolean = 1, int8, uint8, int16, uint16, int32, uint32, int64, uint64, float32, float64,
	string, dictionary, array, pod, json_object, json_array, name_value_collection, script_object,
	object_ref = 20, null_handle, // Only in revision 1.
	absent = 0 // Takes the place of a value that isn't there, or that is written elsewhere.
};

static thread_local int g_serialize_depth = 0;
class serialize_depth_guard {
public:
	bool exceeded;
	serialize_depth_guard(int limit) : exceeded(++g_serialize_depth > limit) {}
	~serialize_depth_guard() { g_serialize_depth--; }
};
// Reading counts every value while writing only counts containers, so the writer must stop one level earlier or its deepest values couldn't be read back.
static const int max_read_depth = 128, max_write_depth = max_read_depth - 1;

// The objects that are being written at this moment, from the outermost to the innermost. One that contains itself, directly or not, can't be represented and is treated as unsupported at the point where it repeats.
static thread_local std::vector<const void*> g_open_containers;
class open_container_guard {
public:
	open_container_guard(const void* obj) { g_open_containers.push_back(obj); }
	~open_container_guard() { g_open_containers.pop_back(); }
	static bool is_open(const void* obj) { return std::find(g_open_containers.begin(), g_open_containers.end(), obj) != g_open_containers.end(); }
};

// Runs a registered/script function (which must return an object handle) through a pooled context. Only needed for the script_object contract below, everything else we can talk to directly in c++.
static void* invoke(asIScriptFunction* func, void* obj, void* arg = nullptr) {
	if (!func) return nullptr;
	asIScriptContext* ctx = g_ScriptEngine->RequestContext();
	if (!ctx) return nullptr;
	void* result = nullptr;
	if (ctx->Prepare(func) >= 0) {
		if (obj) ctx->SetObject(obj);
		if (arg) ctx->SetArgObject(0, arg);
		if (ctx->Execute() == asEXECUTION_FINISHED) {
			result = ctx->GetReturnObject();
			if (result) g_ScriptEngine->AddRefScriptObject(result, g_ScriptEngine->GetTypeInfoById(func->GetReturnTypeId()));
		}
	}
	end_nested_call(ctx, true);
	return result;
}
// Locates a factory (constructor) taking exactly one dictionary@ argument, and a 0 argument method called opCast returning dictionary@; together these let a script class opt into serialization support.
static asIScriptFunction* find_dictionary_factory(asITypeInfo* ti) {
	const int want = dictionary_handle_type_id();
	for (asUINT i = 0; i < ti->GetFactoryCount(); i++) {
		asIScriptFunction* f = ti->GetFactoryByIndex(i);
		int pt = 0;
		if (f->GetParamCount() == 1 && f->GetParam(0, &pt) >= 0 && pt == want) return f;
	}
	return nullptr;
}
static asIScriptFunction* find_dictionary_opcast(asITypeInfo* ti) {
	const int want = dictionary_handle_type_id();
	for (asUINT i = 0; i < ti->GetMethodCount(); i++) {
		asIScriptFunction* f = ti->GetMethodByIndex(i);
		if (!strcmp(f->GetName(), "opCast") && f->GetParamCount() == 0 && f->GetReturnTypeId() == want) return f;
	}
	return nullptr;
}

static bool has_dictionary_conversion(asITypeInfo* ti) { return find_dictionary_factory(ti) && find_dictionary_opcast(ti); }
static asITypeInfo* g_auto_serializable = nullptr;
static bool is_auto_serializable(asITypeInfo* ti) { return ti && (ti->GetFlags() & asOBJ_SCRIPT_OBJECT) && ti->GetSize() > 0 && ti->Implements(g_auto_serializable); }

static bool write_value(Poco::BinaryWriter& w, const void* ref, int type_id);
// Writes revision 1, which consists of all objects, arrays and dictionaries that can be reached in the form of a table, so that references to the same one stay that way, and nothing is recursive. In this order:
// * A dictionary that makes versions of NVGT that don't know this revision fail.
// * The types: their kind, declaration, and for classes the names of the properties.
// * The entries: their type, length if they are an array, and a list of those that are stored directly in them rather than through a handle. The first one is the dictionary that was serialized.
// * The contents of each entry, in which other entries are object_ref values.
// * The values of classes that are converted to a dictionary. They come last as their constructors may use any of the other objects.
class object_writer {
	struct entry {
		void* object;
		asITypeInfo* type;
		Poco::UInt32 type_index, count;
		std::vector<std::pair<Poco::UInt32, Poco::UInt32>> children;
	};
	struct late_value {
		Poco::UInt32 entry, slot;
		std::string key;
		void* object;
		asITypeInfo* type;
	};
	object_writer* outer;
	std::vector<entry> entries;
	std::unordered_map<void*, Poco::UInt32> known;
	std::unordered_map<asITypeInfo*, Poco::UInt32> type_indices;
	std::vector<asITypeInfo*> types;
	std::vector<late_value> late; // Only holds what is still to be written.
	bool can_write(void* object, asITypeInfo* ti);
	bool write_slot(Poco::BinaryWriter& w, const void* ref, int type_id, Poco::UInt32 index, Poco::UInt32 slot, const std::string* key);
	void write_contents(Poco::BinaryWriter& w, Poco::UInt32 index);
public:
	static thread_local object_writer* active;
	bool needed; // Whether revision 0 isn't enough, set when the first object is found.
	bool enabled;
	object_writer() : outer(active), needed(false), enabled(false) { active = this; }
	~object_writer() {
		active = outer;
		for (entry& e : entries) g_ScriptEngine->ReleaseScriptObject(e.object, e.type);
		for (late_value& v : late) g_ScriptEngine->ReleaseScriptObject(v.object, v.type);
	}
	Poco::UInt32 add(void* object, asITypeInfo* ti);
	void write(std::ostream& stream, CScriptDictionary& dict);
};
thread_local object_writer* object_writer::active = nullptr;
// Determines the class of an object that is written as an entry, or returns null.
static asITypeInfo* get_auto_serializable_type(void* obj, asITypeInfo* ti) {
	if (!obj || !(ti->GetFlags() & asOBJ_SCRIPT_OBJECT)) return nullptr;
	ti = ((asIScriptObject*)obj)->GetObjectType();
	return is_auto_serializable(ti) && !has_dictionary_conversion(ti) ? ti : nullptr;
}

static bool try_write_value(const void* ref, int type_id, std::string& out) {
	std::ostringstream ss;
	Poco::BinaryWriter w(ss);
	if (!write_value(w, ref, type_id)) return false;
	out = ss.str();
	return true;
}
// A dictionary's contents are just however many (key, serialized value) pairs made it through try_write_value; keys whose value can't be serialized are silently dropped.
static void write_dictionary_body(Poco::BinaryWriter& w, CScriptDictionary* dict) {
	std::vector<std::pair<std::string, std::string>> entries;
	for (CScriptDictionary::CIterator it = dict->begin(); it != dict->end(); it++) {
		std::string bytes;
		if (try_write_value(it.GetAddressOfValue(), it.GetTypeId(), bytes))
			entries.emplace_back(it.GetKey(), std::move(bytes));
	}
	w << (Poco::UInt32)entries.size();
	for (auto& e : entries) {
		w << e.first;
		w.writeRaw(e.second);
	}
}
// Arrays are homogeneous, so unlike dictionary keys we can't drop individual elements; if any element fails the whole array is unsupported and the caller drops it instead.
static bool write_array_body(Poco::BinaryWriter& w, CScriptArray* arr) {
	int elem_type = arr->GetElementTypeId();
	asUINT count = arr->GetSize();
	std::vector<std::string> elems(count);
	for (asUINT i = 0; i < count; i++) {
		if (!try_write_value(arr->At(i), elem_type, elems[i])) return false;
	}
	w << (Poco::UInt32)count;
	for (auto& e : elems) w.writeRaw(e);
	return true;
}
static bool write_script_object(Poco::BinaryWriter& w, void* obj, asITypeInfo* ti, bool is_null) {
	asIScriptFunction* factory = find_dictionary_factory(ti);
	asIScriptFunction* opcast = find_dictionary_opcast(ti);
	if ((!factory || !opcast) && !(is_null && is_auto_serializable(ti))) return false;
	w << (unsigned char)value_tag::script_object;
	w << std::string(g_ScriptEngine->GetTypeDeclaration(ti->GetTypeId(), true)); // The namespace is needed to find the class again.
	w << is_null;
	if (is_null) return true;
	CScriptDictionary* d = (CScriptDictionary*)invoke(opcast, obj);
	if (!d) return false;
	write_dictionary_body(w, d);
	d->Release();
	return true;
}
static bool write_value(Poco::BinaryWriter& w, const void* ref, int type_id) {
	switch (type_id) {
		case asTYPEID_BOOL: w << (unsigned char)value_tag::boolean; w << *(bool*)ref; return true;
		case asTYPEID_INT8: w << (unsigned char)value_tag::int8; w << *(int8_t*)ref; return true;
		case asTYPEID_UINT8: w << (unsigned char)value_tag::uint8; w << *(uint8_t*)ref; return true;
		case asTYPEID_INT16: w << (unsigned char)value_tag::int16; w << *(int16_t*)ref; return true;
		case asTYPEID_UINT16: w << (unsigned char)value_tag::uint16; w << *(uint16_t*)ref; return true;
		case asTYPEID_INT32: w << (unsigned char)value_tag::int32; w << *(int32_t*)ref; return true;
		case asTYPEID_UINT32: w << (unsigned char)value_tag::uint32; w << *(uint32_t*)ref; return true;
		case asTYPEID_INT64: w << (unsigned char)value_tag::int64; w << *(int64_t*)ref; return true;
		case asTYPEID_UINT64: w << (unsigned char)value_tag::uint64; w << *(uint64_t*)ref; return true;
		case asTYPEID_FLOAT: w << (unsigned char)value_tag::float32; w << *(float*)ref; return true;
		case asTYPEID_DOUBLE: w << (unsigned char)value_tag::float64; w << *(double*)ref; return true;
		default: break;
	}
	if (type_id == string_type_id()) {
		w << (unsigned char)value_tag::string;
		w << *(std::string*)ref;
		return true;
	}
	// Enums and any other type angelscript considers primitive-sized fall back to a raw byte copy keyed on their declaration, the same mechanism used for POD value types like vector below.
	int prim_size = g_ScriptEngine->GetSizeOfPrimitiveType(type_id);
	if (prim_size > 0) {
		w << (unsigned char)value_tag::pod;
		w << std::string(g_ScriptEngine->GetTypeDeclaration(type_id, true));
		w << (Poco::UInt32)prim_size;
		w.writeRaw((const char*)ref, prim_size);
		return true;
	}
	if (!(type_id & asTYPEID_MASK_OBJECT)) return false;
	bool is_handle = type_id & asTYPEID_OBJHANDLE;
	void* obj = is_handle ? *(void**)ref : const_cast<void*>(ref);
	bool is_null = is_handle && !obj;
	asITypeInfo* ti = g_ScriptEngine->GetTypeInfoById(type_id);
	object_writer* objects = object_writer::active;
	if (asITypeInfo* object_type = ti ? get_auto_serializable_type(obj, ti) : nullptr) {
		objects->needed = true;
		if (!objects->enabled) return false;
		w << (unsigned char)value_tag::object_ref << objects->add(obj, object_type);
		return true;
	}
	if (objects->needed && !objects->enabled) return false; // All of this is going to be written again.
	serialize_depth_guard depth(max_write_depth);
	if (depth.exceeded) return false;
	if (!ti || !is_null && open_container_guard::is_open(obj)) return false;
	open_container_guard container(obj);
	const char* name = ti->GetName();
	if (!strcmp(name, "dictionary")) {
		w << (unsigned char)value_tag::dictionary;
		w << is_null;
		if (!is_null) write_dictionary_body(w, (CScriptDictionary*)obj);
		return true;
	}
	if (!strcmp(name, "array")) {
		w << (unsigned char)value_tag::array;
		w << std::string(g_ScriptEngine->GetTypeDeclaration(ti->GetSubTypeId(0), true));
		w << is_null;
		return is_null ? true : write_array_body(w, (CScriptArray*)obj);
	}
	if (!strcmp(name, "json_object")) {
		w << (unsigned char)value_tag::json_object;
		w << is_null;
		if (!is_null) w << ((poco_json_object*)obj)->stringify();
		return true;
	}
	if (!strcmp(name, "json_array")) {
		w << (unsigned char)value_tag::json_array;
		w << is_null;
		if (!is_null) w << ((poco_json_array*)obj)->stringify();
		return true;
	}
	if (!strcmp(name, "name_value_collection")) {
		w << (unsigned char)value_tag::name_value_collection;
		w << is_null;
		if (!is_null) {
			Poco::Net::NameValueCollection* nvc = (Poco::Net::NameValueCollection*)obj;
			w << (Poco::UInt32)nvc->size();
			for (const auto& kv : *nvc) {
				w << kv.first;
				w << kv.second;
			}
		}
		return true;
	}
	if (type_id & asTYPEID_SCRIPTOBJECT) return write_script_object(w, obj, ti, is_null);
	if (!is_handle && !strcmp(name, "vector")) { // vector is a scoped reference type with no registered size, but is written in the same 3 float pod layout it had as a value type so that previously serialized data remains compatible.
		const vector3* v = (const vector3*)obj;
		w << (unsigned char)value_tag::pod << std::string("vector") << (Poco::UInt32)(sizeof(float) * 3) << v->GetX() << v->GetY() << v->GetZ();
		return true;
	}
	if ((ti->GetFlags() & asOBJ_POD) && !is_handle) {
		asUINT size = ti->GetSize();
		w << (unsigned char)value_tag::pod;
		w << std::string(g_ScriptEngine->GetTypeDeclaration(type_id, false));
		w << (Poco::UInt32)size;
		w.writeRaw((const char*)ref, size);
		return true;
	}
	return false; // Unsupported type, the caller (a dictionary key or array element) drops it.
}

static bool is_array(asITypeInfo* ti) { return (ti->GetFlags() & asOBJ_TEMPLATE) && !strcmp(ti->GetName(), "array"); }
static bool is_dictionary(asITypeInfo* ti) { return ti->GetTypeId() == dictionary_type_id(); }
// Whether an object, which isn't null, can be written. As in revision 0, an array is left out if this isn't the case for one of its elements.
bool object_writer::can_write(void* object, asITypeInfo* ti) {
	if (ti->GetFlags() & asOBJ_SCRIPT_OBJECT) return get_auto_serializable_type(object, ti) || has_dictionary_conversion(ti) || has_dictionary_conversion(((asIScriptObject*)object)->GetObjectType());
	if (is_dictionary(ti) || known.count(object)) return true;
	if (!is_array(ti)) {
		if (ti->GetTypeId() == string_type_id()) return true;
		const char* name = ti->GetName();
		return !strcmp(name, "json_object") || !strcmp(name, "json_array") || !strcmp(name, "name_value_collection") || !strcmp(name, "vector") || (ti->GetFlags() & asOBJ_POD);
	}
	CScriptArray* arr = (CScriptArray*)object;
	int type_id = arr->GetElementTypeId();
	if (!(type_id & asTYPEID_MASK_OBJECT)) return true;
	asITypeInfo* element_type = g_ScriptEngine->GetTypeInfoById(type_id);
	if (!element_type) return false;
	for (asUINT i = 0; i < arr->GetSize(); i++) {
		void* element = type_id & asTYPEID_OBJHANDLE ? *(void**)arr->At(i) : arr->At(i);
		if (element && !can_write(element, element_type)) return false;
	}
	return true;
}
Poco::UInt32 object_writer::add(void* object, asITypeInfo* ti) {
	auto result = known.emplace(object, Poco::UInt32(entries.size()));
	if (!result.second) return result.first->second;
	auto type = type_indices.emplace(ti, Poco::UInt32(types.size()));
	if (type.second) types.push_back(ti);
	entries.push_back({object, ti, type.first->second, 0});
	g_ScriptEngine->AddRefScriptObject(object, ti);
	return result.first->second;
}
// Writes a property, an element of an array, or if there is a key, a value of a dictionary. Returns false if nothing was written, either because it isn't supported or because it is stored elsewhere.
bool object_writer::write_slot(Poco::BinaryWriter& w, const void* ref, int type_id, Poco::UInt32 index, Poco::UInt32 slot, const std::string* key) {
	if (!(type_id & asTYPEID_MASK_OBJECT)) {
		if (key || type_id <= asTYPEID_DOUBLE) return write_value(w, ref, type_id);
		asINT64 value = 0; // The type of an enum is known where it's read.
		switch (g_ScriptEngine->GetSizeOfPrimitiveType(type_id)) {
			case 1: value = *(asINT8*)ref; break;
			case 2: value = *(asINT16*)ref; break;
			case 4: value = *(asINT32*)ref; break;
			case 8: value = *(asINT64*)ref; break;
			default: return false;
		}
		w << (unsigned char)value_tag::int64 << (Poco::Int64)value;
		return true;
	}
	asITypeInfo* ti = g_ScriptEngine->GetTypeInfoById(type_id);
	if (!ti || (ti->GetFlags() & asOBJ_FUNCDEF)) return false;
	bool is_handle = type_id & asTYPEID_OBJHANDLE;
	void* obj = is_handle ? *(void**)ref : const_cast<void*>(ref);
	if (!obj) {
		if (!is_handle) return false;
		if (key) return write_value(w, ref, type_id);
		w << (unsigned char)value_tag::null_handle;
		return true;
	}
	if (!can_write(obj, ti)) return false;
	asITypeInfo* object_type = is_array(ti) || is_dictionary(ti) ? ti : get_auto_serializable_type(obj, ti);
	if (object_type) {
		Poco::UInt32 id = add(obj, object_type);
		if (!is_handle && !key) {
			entries[index].children.emplace_back(slot, id);
			return false;
		}
		w << (unsigned char)value_tag::object_ref << id;
		return true;
	}
	if (ti->GetFlags() & asOBJ_SCRIPT_OBJECT) {
		if (!has_dictionary_conversion(ti)) ti = ((asIScriptObject*)obj)->GetObjectType();
		late.push_back({index, slot, key ? *key : "", obj, ti});
		g_ScriptEngine->AddRefScriptObject(obj, ti);
		return false;
	}
	return write_value(w, ref, type_id);
}
void object_writer::write_contents(Poco::BinaryWriter& w, Poco::UInt32 index) {
	void* object = entries[index].object;
	asITypeInfo* ti = entries[index].type;
	if (is_dictionary(ti)) {
		std::ostringstream values;
		Poco::BinaryWriter values_writer(values);
		Poco::UInt32 count = 0;
		CScriptDictionary* dict = (CScriptDictionary*)object;
		for (CScriptDictionary::CIterator it = dict->begin(); it != dict->end(); it++) {
			std::ostringstream value;
			Poco::BinaryWriter value_writer(value);
			if (!write_slot(value_writer, it.GetAddressOfValue(), it.GetTypeId(), index, 0, &it.GetKey())) continue;
			values_writer << it.GetKey();
			values_writer.writeRaw(value.str());
			count++;
		}
		w << count;
		w.writeRaw(values.str());
	} else if (is_array(ti)) {
		CScriptArray* arr = (CScriptArray*)object;
		entries[index].count = arr->GetSize();
		for (asUINT i = 0; i < arr->GetSize(); i++) {
			if (!write_slot(w, arr->At(i), arr->GetElementTypeId(), index, i, nullptr)) w << (unsigned char)value_tag::absent;
		}
	} else {
		asIScriptObject* obj = (asIScriptObject*)object;
		for (asUINT i = 0; i < ti->GetPropertyCount(); i++) {
			if (!write_slot(w, obj->GetAddressOfProperty(i), obj->GetPropertyTypeId(i), index, i, nullptr)) w << (unsigned char)value_tag::absent;
		}
	}
}
void object_writer::write(std::ostream& stream, CScriptDictionary& dict) {
	enabled = true;
	std::ostringstream contents, late_contents;
	Poco::BinaryWriter contents_writer(contents), late_writer(late_contents);
	add(&dict, g_ScriptEngine->GetTypeInfoById(dictionary_type_id()));
	Poco::UInt32 written = 0, late_count = 0;
	while (written < entries.size() || !late.empty()) {
		if (written < entries.size()) {
			write_contents(contents_writer, written++);
			continue;
		}
		// This runs code of the script, which can lead to more entries.
		late_value v = std::move(late.back());
		late.pop_back();
		std::ostringstream value;
		Poco::BinaryWriter value_writer(value);
		open_container_guard container(v.object);
		bool success = write_script_object(value_writer, v.object, v.type, false);
		g_ScriptEngine->ReleaseScriptObject(v.object, v.type);
		if (!success) continue;
		late_writer << v.entry;
		if (v.entry < entries.size() && is_dictionary(entries[v.entry].type)) late_writer << v.key;
		else late_writer << v.slot;
		late_writer.writeRaw(value.str());
		late_count++;
	}
	Poco::BinaryWriter w(stream);
	w << (Poco::UInt32)1 << std::string() << (unsigned char)value_tag::object_ref; // Unknown to older versions.
	w << (Poco::UInt32)types.size();
	for (asITypeInfo* ti : types) {
		bool is_class = ti->GetFlags() & asOBJ_SCRIPT_OBJECT;
		w << (unsigned char)(is_class ? value_tag::script_object : is_array(ti) ? value_tag::array : value_tag::dictionary);
		w << std::string(g_ScriptEngine->GetTypeDeclaration(ti->GetTypeId(), true));
		if (!is_class) continue;
		w << (Poco::UInt32)ti->GetPropertyCount();
		for (asUINT i = 0; i < ti->GetPropertyCount(); i++) {
			const char* name = nullptr;
			ti->GetProperty(i, &name);
			w << std::string(name);
		}
	}
	w << (Poco::UInt32)entries.size();
	for (const entry& e : entries) {
		w << e.type_index << e.count << (Poco::UInt32)e.children.size();
		for (const auto& child : e.children) w << child.first << child.second;
	}
	w.writeRaw(contents.str());
	w << late_count;
	w.writeRaw(late_contents.str());
}

// Invoked with the raw value/type produced by read_value; implemented differently by dictionary and array bodies since CScriptDictionary::Set needs an explicit type id while CScriptArray::SetValue infers it from the array's own element type.
using value_setter = std::function<void(void*, int)>;

// The data may come from the network or a modified file, so a size is checked against what is left of it before anything is allocated.
static void check_remaining(Poco::BinaryReader& r, Poco::UInt64 size) {
	if (size > (Poco::UInt64)std::max<std::streamsize>(r.stream().rdbuf()->in_avail(), 0)) throw std::runtime_error("serialized data is truncated or corrupt");
}
static void read_bytes(Poco::BinaryReader& r, Poco::UInt32 size, std::string& out) {
	check_remaining(r, size);
	r.readRaw(size, out);
}
static std::string read_string(Poco::BinaryReader& r) {
	Poco::UInt32 size = 0;
	r.read7BitEncoded(size);
	std::string result;
	read_bytes(r, size, result);
	return result;
}
static Poco::UInt32 read_count(Poco::BinaryReader& r) {
	Poco::UInt32 count = 0;
	r >> count;
	check_remaining(r, (Poco::UInt64)count * 2); // No entry of any container takes less than 2 bytes.
	return count;
}
static std::string read_type_name(Poco::BinaryReader& r) {
	std::string name = read_string(r);
	if (name.size() > 2048) throw std::runtime_error("corrupt serialized data"); // Parsing a declaration is recursive, so an absurdly long one could overflow the stack.
	return name;
}
static CScriptDictionary* read_dictionary_body(Poco::BinaryReader& r, asIScriptModule* mod);
// Whether deserialized data may contain arrays with elements of this type, so that it can't create any object of the engine.
static bool can_read_element(int type_id) {
	if (!(type_id & asTYPEID_MASK_OBJECT)) return type_id != asTYPEID_VOID;
	asITypeInfo* ti = g_ScriptEngine->GetTypeInfoById(type_id);
	if (!ti || (ti->GetFlags() & asOBJ_FUNCDEF)) return false;
	if (ti->GetFlags() & asOBJ_SCRIPT_OBJECT) return (type_id & asTYPEID_OBJHANDLE) || is_auto_serializable(ti) || has_dictionary_conversion(ti);
	if (is_array(ti)) return can_read_element(ti->GetSubTypeId());
	const char* name = ti->GetName();
	return type_id == string_type_id() || is_dictionary(ti) || !strcmp(name, "json_object") || !strcmp(name, "json_array") || !strcmp(name, "name_value_collection") || !strcmp(name, "vector") || (ti->GetFlags() & (asOBJ_VALUE | asOBJ_POD)) == (asOBJ_VALUE | asOBJ_POD);
}
static asIScriptObject* create_auto_serializable(asITypeInfo* ti) {
	if (!is_auto_serializable(ti) || (ti->GetFlags() & asOBJ_ABSTRACT)) return nullptr;
	for (asUINT i = 0; i < ti->GetFactoryCount(); i++) {
		if (!ti->GetFactoryByIndex(i)->GetParamCount()) return (asIScriptObject*)invoke(ti->GetFactoryByIndex(i), nullptr);
	}
	return (asIScriptObject*)g_ScriptEngine->CreateUninitializedScriptObject(ti);
}
// Reads what object_writer writes. The data is not to be trusted: it only decides which of the classes that implement auto_serializable are created, and every value must fit where it is stored.
class object_reader {
	struct type {
		value_tag kind;
		std::string decl;
		std::vector<std::string> properties;
	};
	struct entry {
		Poco::UInt32 type_index, count;
		std::vector<std::pair<Poco::UInt32, Poco::UInt32>> children;
		void* object;
		asITypeInfo* type;
		bool is_child, is_done;
	};
	object_reader* outer;
	asIScriptModule* mod;
	std::vector<type> types;
	std::vector<entry> entries;
	struct copy { Poco::UInt32 target, slot, source; };
	std::vector<copy> copies; // What was a handle but is stored in the object itself now, which can only be copied once everything has its value.
	std::unordered_map<Poco::UInt32, std::unordered_map<asITypeInfo*, std::vector<int>>> property_indices;
	[[noreturn]] static void fail() { throw std::runtime_error("corrupt serialized data"); }
	const std::vector<int>& get_property_indices(const entry& e);
	void* get_slot(const entry& e, Poco::UInt32 slot, int& type_id);
	void set_object(entry& e, void* object, asITypeInfo* ti);
	void create(entry& e);
	void create_all();
	void read_slot(Poco::BinaryReader& r, Poco::UInt32 id, Poco::UInt32 slot);
public:
	static thread_local object_reader* active;
	object_reader(asIScriptModule* mod) : outer(active), mod(mod) { active = this; }
	~object_reader() {
		active = outer;
		for (entry& e : entries) {
			if (e.object) g_ScriptEngine->ReleaseScriptObject(e.object, e.type);
		}
	}
	void read_reference(Poco::BinaryReader& r, const value_setter& set);
	CScriptDictionary* read(Poco::BinaryReader& r);
};
thread_local object_reader* object_reader::active = nullptr;
static void read_array_body(Poco::BinaryReader& r, asIScriptModule* mod, CScriptArray* arr);
static void read_value(Poco::BinaryReader& r, asIScriptModule* mod, const value_setter& set) {
	serialize_depth_guard depth(max_read_depth);
	if (depth.exceeded) throw std::runtime_error("serialized data is nested too deeply");
	unsigned char tag;
	r >> tag;
	switch ((value_tag)tag) {
		case value_tag::boolean: { unsigned char byte; r >> byte; bool v = byte != 0; set(&v, asTYPEID_BOOL); return; }
		case value_tag::int8: { int8_t v; r >> v; set(&v, asTYPEID_INT8); return; }
		case value_tag::uint8: { uint8_t v; r >> v; set(&v, asTYPEID_UINT8); return; }
		case value_tag::int16: { int16_t v; r >> v; set(&v, asTYPEID_INT16); return; }
		case value_tag::uint16: { uint16_t v; r >> v; set(&v, asTYPEID_UINT16); return; }
		case value_tag::int32: { int32_t v; r >> v; set(&v, asTYPEID_INT32); return; }
		case value_tag::uint32: { uint32_t v; r >> v; set(&v, asTYPEID_UINT32); return; }
		case value_tag::int64: { int64_t v; r >> v; set(&v, asTYPEID_INT64); return; }
		case value_tag::uint64: { uint64_t v; r >> v; set(&v, asTYPEID_UINT64); return; }
		case value_tag::float32: { float v; r >> v; set(&v, asTYPEID_FLOAT); return; }
		case value_tag::float64: { double v; r >> v; set(&v, asTYPEID_DOUBLE); return; }
		case value_tag::string: { std::string v = read_string(r); set(&v, string_type_id()); return; }
		case value_tag::pod: {
			std::string decl = read_type_name(r);
			Poco::UInt32 size = 0;
			r >> size;
			std::string bytes;
			read_bytes(r, size, bytes);
			asITypeInfo* ti = mod ? mod->GetTypeInfoByDecl(decl.c_str()) : nullptr;
			if (ti && decl == "vector" && size == sizeof(float) * 3) {
				float xyz[3];
				memcpy(xyz, bytes.data(), sizeof(xyz));
				vector3 v(xyz[0], xyz[1], xyz[2]);
				set(&v, ti->GetTypeId());
				return;
			}
			if (ti && !(ti->GetFlags() & asOBJ_ENUM) && (ti->GetFlags() & (asOBJ_VALUE | asOBJ_POD)) != (asOBJ_VALUE | asOBJ_POD)) ti = nullptr;
			if (ti && (asUINT)ti->GetSize() == size) set((void*)bytes.data(), ti->GetTypeId());
			return;
		}
		case value_tag::dictionary: {
			bool is_null;
			r >> is_null;
			int tid = dictionary_handle_type_id();
			if (is_null) { void* n = nullptr; set(&n, tid); return; }
			CScriptDictionary* d = read_dictionary_body(r, mod);
			set(&d, tid);
			d->Release();
			return;
		}
		case value_tag::array: {
			std::string elem_decl = read_type_name(r);
			bool is_null;
			r >> is_null;
			asITypeInfo* arr_ti = mod ? mod->GetTypeInfoByDecl(("array<" + elem_decl + ">").c_str()) : nullptr;
			if (arr_ti && !is_array(arr_ti)) arr_ti = nullptr;
			if (is_null) {
				if (arr_ti) { void* n = nullptr; int tid = arr_ti->GetTypeId() | asTYPEID_OBJHANDLE; set(&n, tid); }
				return;
			}
			std::unique_ptr<CScriptArray, void(*)(CScriptArray*)> guard(arr_ti ? CScriptArray::Create(arr_ti) : nullptr, [](CScriptArray* a) { a->Release(); });
			read_array_body(r, mod, guard.get());
			CScriptArray* arr = guard.release();
			if (arr) {
				int tid = arr_ti->GetTypeId() | asTYPEID_OBJHANDLE;
				set(&arr, tid);
				arr->Release();
			}
			return;
		}
		case value_tag::json_object: {
			bool is_null;
			r >> is_null;
			asITypeInfo* ti = g_ScriptEngine->GetTypeInfoByName("json_object");
			if (is_null) { if (ti) { void* n = nullptr; int tid = ti->GetTypeId() | asTYPEID_OBJHANDLE; set(&n, tid); } return; }
			std::string text = read_string(r);
			Poco::JSON::Parser parser;
			parser.setDepth(max_json_depth);
			poco_json_object* obj = new poco_json_object(parser.parse(text).extract<Poco::JSON::Object::Ptr>());
			if (ti) { void* p = obj; set(&p, ti->GetTypeId() | asTYPEID_OBJHANDLE); }
			obj->release();
			return;
		}
		case value_tag::json_array: {
			bool is_null;
			r >> is_null;
			asITypeInfo* ti = g_ScriptEngine->GetTypeInfoByName("json_array");
			if (is_null) { if (ti) { void* n = nullptr; int tid = ti->GetTypeId() | asTYPEID_OBJHANDLE; set(&n, tid); } return; }
			std::string text = read_string(r);
			Poco::JSON::Parser parser;
			parser.setDepth(max_json_depth);
			poco_json_array* obj = new poco_json_array(parser.parse(text).extract<Poco::JSON::Array::Ptr>());
			if (ti) { void* p = obj; set(&p, ti->GetTypeId() | asTYPEID_OBJHANDLE); }
			obj->release();
			return;
		}
		case value_tag::name_value_collection: {
			bool is_null;
			r >> is_null;
			asITypeInfo* ti = g_ScriptEngine->GetTypeInfoByName("name_value_collection");
			if (is_null) { if (ti) { void* n = nullptr; int tid = ti->GetTypeId() | asTYPEID_OBJHANDLE; set(&n, tid); } return; }
			Poco::UInt32 count = read_count(r);
			std::unique_ptr<Poco::Net::NameValueCollection, void(*)(Poco::Net::NameValueCollection*)> guard(new (angelscript_refcounted_create<Poco::Net::NameValueCollection>()) Poco::Net::NameValueCollection(), angelscript_refcounted_release<Poco::Net::NameValueCollection>);
			for (Poco::UInt32 i = 0; i < count; i++) {
				std::string name = read_string(r), value = read_string(r);
				guard->add(name, value);
			}
			Poco::Net::NameValueCollection* nvc = guard.release();
			if (ti) { void* p = nvc; set(&p, ti->GetTypeId() | asTYPEID_OBJHANDLE); }
			angelscript_refcounted_release<Poco::Net::NameValueCollection>(nvc);
			return;
		}
		case value_tag::script_object: {
			std::string class_name = read_type_name(r);
			bool is_null;
			r >> is_null;
			asITypeInfo* ti = mod ? mod->GetTypeInfoByDecl(class_name.c_str()) : nullptr;
			if (is_null) {
				if (ti) { void* n = nullptr; int tid = ti->GetTypeId() | asTYPEID_OBJHANDLE; set(&n, tid); }
				return;
			}
			CScriptDictionary* d = read_dictionary_body(r, mod); // Always parseable regardless of whether the class still exists, since it's just our own dictionary format.
			asIScriptFunction* factory = ti ? find_dictionary_factory(ti) : nullptr;
			if (factory || is_auto_serializable(ti)) {
				void* obj = factory ? invoke(factory, nullptr, d) : create_auto_serializable(ti);
				if (obj) {
					if (!factory) { // The class had a conversion to a dictionary when this was written.
						asIScriptObject* script_obj = (asIScriptObject*)obj;
						for (asUINT i = 0; i < script_obj->GetPropertyCount(); i++) {
							CScriptDictionary::CIterator it = d->find(script_obj->GetPropertyName(i));
							if (it == d->end()) continue;
							int value_type = it.GetTypeId();
							void* value = const_cast<void*>(it.GetAddressOfValue());
							if ((value_type & asTYPEID_OBJHANDLE) && !*(void**)value) value_type = 0;
							script_store_value(script_obj->GetAddressOfProperty(i), script_obj->GetPropertyTypeId(i), value, value_type);
						}
					}
					int tid = ti->GetTypeId() | asTYPEID_OBJHANDLE;
					set(&obj, tid);
					g_ScriptEngine->ReleaseScriptObject(obj, ti);
				}
			}
			d->Release();
			return;
		}
		case value_tag::object_ref:
			if (!object_reader::active) throw std::runtime_error("corrupt serialized data");
			object_reader::active->read_reference(r, set);
			return;
		default: throw std::runtime_error("corrupt serialized data");
	}
}
static CScriptDictionary* read_dictionary_body(Poco::BinaryReader& r, asIScriptModule* mod) {
	std::unique_ptr<CScriptDictionary, void(*)(CScriptDictionary*)> dict(CScriptDictionary::Create(g_ScriptEngine), [](CScriptDictionary* d) { d->Release(); });
	Poco::UInt32 count = read_count(r);
	for (Poco::UInt32 i = 0; i < count; i++) {
		std::string key = read_string(r);
		read_value(r, mod, [&](void* v, int t) { dict->Set(key, v, t); });
	}
	return dict.release();
}
static void read_array_body(Poco::BinaryReader& r, asIScriptModule* mod, CScriptArray* arr) {
	Poco::UInt32 count = read_count(r);
	if (count && arr && !can_read_element(arr->GetElementTypeId())) arr = nullptr;
	if (arr) arr->Resize(count);
	for (Poco::UInt32 i = 0; i < count; i++) {
		read_value(r, mod, [&](void* v, int t) {
			if (!arr || i >= arr->GetSize()) return;
			int elem_type = arr->GetElementTypeId();
			if (t == elem_type) arr->SetValue(i, v);
			else if (t == (elem_type | asTYPEID_OBJHANDLE) && *(void**)v) arr->SetValue(i, *(void**)v);
		});
	}
}

// For each property that was written, the index it has now or -1. Properties can have the same name if one is private to a base class, so those of the class itself come first.
const std::vector<int>& object_reader::get_property_indices(const entry& e) {
	auto result = property_indices[e.type_index].emplace(e.type, std::vector<int>());
	std::vector<int>& indices = result.first->second;
	if (!result.second) return indices;
	const std::vector<std::string>& names = types[e.type_index].properties;
	std::unordered_map<std::string, std::vector<int>> current;
	for (asUINT i = 0; i < e.type->GetPropertyCount(); i++) {
		const char* name = nullptr;
		e.type->GetProperty(i, &name);
		current[name].push_back(i);
	}
	indices.assign(names.size(), -1);
	for (size_t i = names.size(); i > 0; i--) {
		auto found = current.find(names[i - 1]);
		if (found == current.end() || found->second.empty()) continue;
		indices[i - 1] = found->second.back();
		found->second.pop_back();
	}
	return indices;
}
// The address and type of what belongs in a slot, or null if it doesn't exist any more.
void* object_reader::get_slot(const entry& e, Poco::UInt32 slot, int& type_id) {
	if (!e.object) return nullptr;
	if (types[e.type_index].kind == value_tag::array) {
		CScriptArray* arr = (CScriptArray*)e.object;
		type_id = arr->GetElementTypeId();
		return slot < arr->GetSize() ? arr->At(slot) : nullptr; // Constructors of the script can have changed the size.
	}
	int index = get_property_indices(e)[slot];
	if (index < 0) return nullptr;
	type_id = ((asIScriptObject*)e.object)->GetPropertyTypeId(index);
	return ((asIScriptObject*)e.object)->GetAddressOfProperty(index);
}
// Takes over the reference.
void object_reader::set_object(entry& e, void* object, asITypeInfo* ti) {
	e.object = object;
	e.type = ti;
	if (object && types[e.type_index].kind == value_tag::array) {
		CScriptArray* arr = (CScriptArray*)object;
		if (e.count && !can_read_element(arr->GetElementTypeId())) {
			g_ScriptEngine->ReleaseScriptObject(object, ti);
			e.object = nullptr;
		} else arr->Resize(e.count);
	}
}
void object_reader::create(entry& e) {
	const type& t = types[e.type_index];
	if (t.kind == value_tag::dictionary) {
		set_object(e, CScriptDictionary::Create(g_ScriptEngine), g_ScriptEngine->GetTypeInfoById(dictionary_type_id()));
		return;
	}
	asITypeInfo* ti = mod ? mod->GetTypeInfoByDecl(t.decl.c_str()) : nullptr;
	if (!ti) return;
	if (t.kind == value_tag::array) {
		if (is_array(ti)) set_object(e, CScriptArray::Create(ti), ti);
	} else if (is_auto_serializable(ti)) set_object(e, create_auto_serializable(ti), ti);
}
// Creates everything first, as a handle can refer to something that is stored directly in an object which comes later.
void object_reader::create_all() {
	std::vector<Poco::UInt32> pending;
	for (Poco::UInt32 i = 0; i < entries.size(); i++) {
		if (!entries[i].is_child) pending.push_back(i);
	}
	size_t done = 0;
	while (!pending.empty()) {
		entry& e = entries[pending.back()];
		pending.pop_back();
		if (!e.object) create(e);
		e.is_done = true;
		done++;
		for (const auto& child : e.children) {
			entry& c = entries[child.second];
			value_tag kind = types[c.type_index].kind;
			int type_id;
			void* object = get_slot(e, child.first, type_id);
			asITypeInfo* ti = object && (type_id & asTYPEID_MASK_OBJECT) && !(type_id & asTYPEID_OBJHANDLE) ? g_ScriptEngine->GetTypeInfoById(type_id) : nullptr;
			if (ti && (kind == value_tag::array ? is_array(ti) : kind == value_tag::dictionary ? is_dictionary(ti) : is_auto_serializable(ti))) {
				g_ScriptEngine->AddRefScriptObject(object, ti);
				set_object(c, object, ti);
				if (kind == value_tag::dictionary) ((CScriptDictionary*)object)->DeleteAll(); // The constructor can have put something in it.
			}
			pending.push_back(child.second);
		}
	}
	if (done != entries.size()) fail(); // Something is stored inside of itself.
}
void object_reader::read_reference(Poco::BinaryReader& r, const value_setter& set) {
	Poco::UInt32 id;
	r >> id;
	if (id >= entries.size()) fail();
	entry& e = entries[id];
	if (e.object) set(&e.object, e.type->GetTypeId() | asTYPEID_OBJHANDLE);
}
void object_reader::read_slot(Poco::BinaryReader& r, Poco::UInt32 id, Poco::UInt32 slot) {
	const entry& e = entries[id];
	int tag = r.stream().peek(), type_id;
	if (tag == (int)value_tag::absent) {
		r.stream().get();
		return;
	}
	if (tag == (int)value_tag::null_handle) {
		r.stream().get();
		void* target = get_slot(e, slot, type_id);
		if (target && (type_id & asTYPEID_OBJHANDLE)) script_store_value(target, type_id, nullptr, 0);
		return;
	}
	if (tag == (int)value_tag::object_ref && get_slot(e, slot, type_id) && !(type_id & asTYPEID_OBJHANDLE)) {
		r.stream().get();
		Poco::UInt32 source;
		r >> source;
		if (source >= entries.size()) fail();
		copies.push_back({id, slot, source});
		return;
	}
	read_value(r, mod, [&](void* value, int value_type) {
		void* target = get_slot(e, slot, type_id);
		if (target) script_store_value(target, type_id, value, (value_type & asTYPEID_OBJHANDLE) && !*(void**)value ? 0 : value_type);
	});
}
CScriptDictionary* object_reader::read(Poco::BinaryReader& r) {
	std::string guard;
	r.readRaw(6, guard);
	Poco::UInt32 size = read_count(r);
	for (Poco::UInt32 i = 0; i < size; i++) {
		type t;
		unsigned char kind;
		r >> kind;
		t.kind = (value_tag)kind;
		if (t.kind != value_tag::script_object && t.kind != value_tag::array && t.kind != value_tag::dictionary) fail();
		t.decl = read_type_name(r);
		if (t.kind == value_tag::script_object) {
			t.properties.resize(read_count(r));
			for (std::string& name : t.properties) name = read_string(r);
		}
		types.push_back(std::move(t));
	}
	size = read_count(r);
	check_remaining(r, (Poco::UInt64)size * 12);
	entries.resize(size);
	Poco::UInt64 elements = 0;
	for (entry& e : entries) {
		e.object = nullptr;
		r >> e.type_index >> e.count;
		if (e.type_index >= types.size()) fail();
		const type& t = types[e.type_index];
		if (t.kind != value_tag::array && e.count) fail();
		elements += e.count;
		check_remaining(r, elements); // Each of them follows later.
		Poco::UInt32 children = read_count(r);
		check_remaining(r, (Poco::UInt64)children * 8);
		for (Poco::UInt32 i = 0; i < children; i++) {
			Poco::UInt32 slot, id;
			r >> slot >> id;
			if (!id || id >= entries.size() || entries[id].is_child || slot >= (t.kind == value_tag::array ? e.count : t.properties.size())) fail();
			entries[id].is_child = true;
			e.children.emplace_back(slot, id);
		}
	}
	if (entries.empty() || types[entries[0].type_index].kind != value_tag::dictionary) fail();
	create_all();
	for (Poco::UInt32 id = 0; id < entries.size(); id++) {
		const entry& e = entries[id];
		const type& t = types[e.type_index];
		if (t.kind == value_tag::dictionary) {
			Poco::UInt32 count = read_count(r);
			for (Poco::UInt32 i = 0; i < count; i++) {
				std::string key = read_string(r);
				read_value(r, mod, [&](void* value, int type_id) { ((CScriptDictionary*)e.object)->Set(key, value, type_id); });
			}
		} else {
			size_t count = t.kind == value_tag::array ? e.count : t.properties.size();
			for (size_t i = 0; i < count; i++) read_slot(r, id, Poco::UInt32(i));
			for (const auto& child : e.children) { // What was stored in the object itself may be a handle now.
				entry& c = entries[child.second];
				int type_id;
				void* target = get_slot(e, child.first, type_id);
				if (c.object && target && (type_id & asTYPEID_OBJHANDLE)) script_store_value(target, type_id, &c.object, c.type->GetTypeId() | asTYPEID_OBJHANDLE);
			}
		}
	}
	size = read_count(r);
	for (Poco::UInt32 i = 0; i < size; i++) {
		Poco::UInt32 id, slot;
		r >> id;
		if (id >= entries.size()) fail();
		const entry& e = entries[id];
		const type& t = types[e.type_index];
		if (t.kind == value_tag::dictionary) {
			std::string key = read_string(r);
			read_value(r, mod, [&](void* value, int type_id) { ((CScriptDictionary*)e.object)->Set(key, value, type_id); });
			continue;
		}
		r >> slot;
		if (slot >= (t.kind == value_tag::array ? e.count : t.properties.size())) fail();
		read_slot(r, id, slot);
	}
	for (const copy& c : copies) {
		int type_id;
		void* target = get_slot(entries[c.target], c.slot, type_id);
		entry& source = entries[c.source];
		if (target && source.object) script_store_value(target, type_id, &source.object, source.type->GetTypeId() | asTYPEID_OBJHANDLE);
	}
	CScriptDictionary* result = (CScriptDictionary*)entries[0].object;
	result->AddRef();
	return result;
}

// Cleaned up but format-compatible reimplementation of the pre-2025 dictionary format (bool/int64/double/string only, keyed on a 1 byte type tag). Bounds every read against the remaining buffer instead of trusting embedded lengths, since that trust is what made the original implementation crash-prone on truncated or malformed input.
static CScriptDictionary* deserialize_legacy(const std::string& input) {
	CScriptDictionary* dict = CScriptDictionary::Create(g_ScriptEngine);
	size_t pos = 4; // The 4 byte legacy magic was already matched by the caller.
	auto fits = [&](size_t n) { return pos + n <= input.size(); };
	if (!fits(4)) return dict;
	Poco::UInt32 count = 0;
	memcpy(&count, input.data() + pos, 4);
	pos += 4;
	for (Poco::UInt32 i = 0; i < count; i++) {
		if (!fits(2)) break;
		uint16_t keylen = 0;
		memcpy(&keylen, input.data() + pos, 2);
		pos += 2;
		if (!fits(keylen)) break;
		std::string key(input.data() + pos, keylen);
		pos += keylen;
		if (!fits(1)) break;
		unsigned char type = (unsigned char)input[pos++];
		if (type < 1 || type > 4) break;
		if (type == 1) {
			if (!fits(1)) break;
			bool val = input[pos++] != 0;
			dict->Set(key, &val, asTYPEID_BOOL);
		} else if (type == 2) {
			if (!fits(8)) break;
			asINT64 val = 0;
			memcpy(&val, input.data() + pos, 8);
			pos += 8;
			dict->Set(key, val);
		} else if (type == 3) {
			if (!fits(8)) break;
			double val = 0;
			memcpy(&val, input.data() + pos, 8);
			pos += 8;
			dict->Set(key, val);
		} else if (type == 4) {
			if (!fits(4)) break;
			Poco::UInt32 len = 0;
			memcpy(&len, input.data() + pos, 4);
			pos += 4;
			if (!fits(len)) break;
			std::string val(input.data() + pos, len);
			pos += len;
			dict->Set(key, &val, string_type_id());
		}
	}
	return dict;
}

static const char LEGACY_MAGIC[4] = {'\x0e', '\x16', '\x07', '\x14'};
static const char CURRENT_HEADER[8] = {'\x0e', '\x16', '\x07', '\x04', 0, 0, 0, 0};
static const char OBJECTS_HEADER[8] = {'\x0e', '\x16', '\x07', '\x04', 1, 0, 0, 0};

std::string serialize(CScriptDictionary& dict) {
	if (dict.GetSize() < 1) return "";
	std::ostringstream ss;
	ss.write(CURRENT_HEADER, sizeof(CURRENT_HEADER));
	Poco::BinaryWriter w(ss);
	object_writer objects;
	open_container_guard container(&dict);
	write_dictionary_body(w, &dict);
	if (!objects.needed) return ss.str();
	std::ostringstream objects_stream;
	objects_stream.write(OBJECTS_HEADER, sizeof(OBJECTS_HEADER));
	objects.write(objects_stream, dict);
	return objects_stream.str();
}
CScriptDictionary* deserialize(const std::string& input) {
	if (input.size() >= 4 && !memcmp(input.data(), LEGACY_MAGIC, 4)) return deserialize_legacy(input);
	if (input.size() < sizeof(CURRENT_HEADER) || memcmp(input.data(), CURRENT_HEADER, 4) != 0) return CScriptDictionary::Create(g_ScriptEngine);
	Poco::MemoryInputStream ms(input.data() + sizeof(CURRENT_HEADER), input.size() - sizeof(CURRENT_HEADER));
	Poco::BinaryReader r(ms);
	r.setExceptions();
	bool has_objects = !memcmp(input.data(), OBJECTS_HEADER, sizeof(OBJECTS_HEADER));
	if (!has_objects && memcmp(input.data(), CURRENT_HEADER, sizeof(CURRENT_HEADER))) throw std::runtime_error("the data was serialized by a newer version of NVGT");
	object_reader objects(current_module());
	return has_objects ? objects.read(r) : read_dictionary_body(r, current_module());
}

void RegisterSerializationFunctions(asIScriptEngine* engine) {
	engine->RegisterInterface("auto_serializable");
	g_auto_serializable = engine->GetTypeInfoByName("auto_serializable");
	engine->RegisterObjectMethod("dictionary", "string serialize()", asFUNCTION(serialize), asCALL_CDECL_OBJLAST);
	engine->RegisterGlobalFunction("dictionary@ deserialize(const string& in data)", asFUNCTION(deserialize), asCALL_CDECL);
}
