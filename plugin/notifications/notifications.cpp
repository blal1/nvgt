/* notifications.cpp - Windows toast notifications
 * This is an altered version of the notifications plugin from Power Plugins for NVGT. The tray icon was removed as NVGT has system_tray, and the handling of threads, object lifetimes, errors and shortcuts was rewritten.
 * Original copyright (c) 2026 Aman Kumar Gupta and Aryan Choudhary, zlib license, see license.txt.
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

#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <vector>
#if defined(_WIN32) && __has_include(<winrt/Windows.UI.Notifications.h>)
	#define notifications_available
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include <windows.h>
	#include <propsys.h>
	#include <shlobj.h>
	#include <shobjidl.h>
	#include <winrt/Windows.Foundation.h>
	#include <winrt/Windows.Data.Xml.Dom.h>
	#include <winrt/Windows.UI.Notifications.h>
#endif
#include "../../src/nvgt_plugin.h"

#ifdef notifications_available
namespace toasts = winrt::Windows::UI::Notifications;

static const size_t max_buttons = 5; // Windows refuses to show a toast with more.
static const size_t max_tracked_toasts = 20; // How many toasts per app the notification center keeps.

static std::wstring to_utf16(const std::string& str) {
	if (str.empty()) return L"";
	int size = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), nullptr, 0);
	std::wstring result(size, 0);
	MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), result.data(), size);
	return result;
}
// Markup needs no escaping as text is only given to the XML document through its object model, but characters that XML can't represent at all would make Windows drop the notification.
static std::wstring to_xml_text(const std::string& str) {
	std::wstring result = to_utf16(str);
	std::erase_if(result, [](wchar_t c) { return (c < 0x20 && c != '\t' && c != '\n' && c != '\r') || c == 0xfffe || c == 0xffff; });
	return result;
}
static std::vector<std::string> split(const std::string& str) { // Unlike with std::getline, "a|" has 2 items.
	std::vector<std::string> result;
	size_t start = 0, end;
	while ((end = str.find('|', start)) != std::string::npos) {
		result.push_back(str.substr(start, end - start));
		start = end + 1;
	}
	result.push_back(str.substr(start));
	return result;
}
static std::string describe_exception() { // Only call this within a catch block.
	try {
		throw;
	} catch (const winrt::hresult_error& e) {
		return winrt::to_string(e.message());
	} catch (const std::exception& e) {
		return e.what();
	} catch (...) {
		return "unknown error";
	}
}

// Everything the event handlers of toasts touch. Windows calls these on its own threads, possibly after the script released its toast_notifier, so they only hold a weak reference to this. No lock is held while calling into Windows, as it could call a handler before returning.
class notifier_state : public std::enable_shared_from_this<notifier_state> {
	struct tracked_toast {
		toasts::ToastNotification toast{nullptr};
		winrt::event_token activated, dismissed, failed;
		void revoke() noexcept {
			try {
				toast.Activated(activated);
				toast.Dismissed(dismissed);
				toast.Failed(failed);
			} catch (...) {}
		}
	};
	std::mutex mutex;
	std::map<uint64_t, tracked_toast> tracked; // A toast's events only arrive for as long as its object exists. Keyed by increasing ids, so the first is the oldest.
	std::queue<std::string> actions;
	std::string error;
	uint64_t next_id = 0;
	bool closed = false;
	void forget(uint64_t id) {
		std::map<uint64_t, tracked_toast>::node_type node;
		{
			std::lock_guard<std::mutex> lock(mutex);
			node = tracked.extract(id);
		}
		if (node) node.mapped().revoke();
	}
public:
	bool fail(const std::string& message) {
		std::lock_guard<std::mutex> lock(mutex);
		error = message;
		return false;
	}
	bool succeed() {
		std::lock_guard<std::mutex> lock(mutex);
		error.clear();
		return true;
	}
	std::string get_error() {
		std::lock_guard<std::mutex> lock(mutex);
		return error;
	}
	std::string get_action() {
		std::lock_guard<std::mutex> lock(mutex);
		if (actions.empty()) return "";
		std::string result = std::move(actions.front());
		actions.pop();
		return result;
	}
	void close() {
		std::map<uint64_t, tracked_toast> closing;
		{
			std::lock_guard<std::mutex> lock(mutex);
			closed = true;
			closing.swap(tracked);
		}
		for (auto& i : closing) i.second.revoke();
	}
	bool show(const std::wstring& app_id, const winrt::Windows::Data::Xml::Dom::XmlDocument& document) {
		tracked_toast t;
		t.toast = toasts::ToastNotification(document);
		uint64_t id, oldest = 0;
		{
			std::lock_guard<std::mutex> lock(mutex);
			id = ++next_id;
		}
		std::weak_ptr<notifier_state> weak = weak_from_this();
		t.activated = t.toast.Activated([weak, id](const toasts::ToastNotification&, const winrt::Windows::Foundation::IInspectable& args) {
			auto self = weak.lock();
			if (!self) return;
			try {
				if (auto activation = args.try_as<toasts::ToastActivatedEventArgs>()) {
					std::string action = winrt::to_string(activation.Arguments());
					std::lock_guard<std::mutex> lock(self->mutex);
					if (!self->closed) self->actions.push(std::move(action));
				}
				self->forget(id);
			} catch (...) {}
		});
		t.dismissed = t.toast.Dismissed([weak, id](const toasts::ToastNotification&, const toasts::ToastDismissedEventArgs& args) {
			auto self = weak.lock();
			if (!self) return;
			try {
				if (args.Reason() != toasts::ToastDismissalReason::TimedOut) self->forget(id); // One that timed out moved to the notification center, where it can still be clicked.
			} catch (...) {}
		});
		t.failed = t.toast.Failed([weak, id](const toasts::ToastNotification&, const toasts::ToastFailedEventArgs& args) {
			auto self = weak.lock();
			if (!self) return;
			try {
				self->fail(winrt::to_string(winrt::hresult_error(args.ErrorCode()).message()));
				self->forget(id);
			} catch (...) {}
		});
		toasts::ToastNotification toast = t.toast;
		bool added = false;
		{
			std::lock_guard<std::mutex> lock(mutex);
			if (!closed) {
				error.clear(); // Before showing the toast, so that an error from its failed event isn't lost.
				if (tracked.size() >= max_tracked_toasts) oldest = tracked.begin()->first;
				tracked.emplace(id, t);
				added = true;
			}
		}
		if (!added) {
			t.revoke();
			return fail("NVGT is shutting down");
		}
		if (oldest) forget(oldest);
		try {
			toasts::ToastNotifier notifier = toasts::ToastNotificationManager::CreateToastNotifier(app_id);
			toasts::NotificationSetting setting = toasts::NotificationSetting::Enabled;
			try {
				setting = notifier.Setting();
			} catch (const winrt::hresult_error&) {} // Windows has no settings for an app until it has shown a notification.
			if (setting != toasts::NotificationSetting::Enabled) {
				forget(id);
				return fail("notifications are turned off in the settings of Windows");
			}
			notifier.Show(toast);
		} catch (...) {
			std::string message = describe_exception();
			forget(id);
			return fail(message);
		}
		return true;
	}
};

static std::mutex g_notifiers_mutex;
static std::vector<std::weak_ptr<notifier_state>> g_notifiers;
static bool g_shut_down = false;
static void notifications_shutdown() {
	std::vector<std::weak_ptr<notifier_state>> notifiers;
	{
		std::lock_guard<std::mutex> lock(g_notifiers_mutex);
		g_shut_down = true;
		notifiers.swap(g_notifiers);
	}
	for (auto& i : notifiers) {
		if (auto state = i.lock()) state->close();
	}
}
static std::shared_ptr<notifier_state> create_state() {
	auto state = std::make_shared<notifier_state>();
	bool shut_down;
	{
		std::lock_guard<std::mutex> lock(g_notifiers_mutex);
		shut_down = g_shut_down;
		std::erase_if(g_notifiers, [](const std::weak_ptr<notifier_state>& i) { return i.expired(); });
		if (!shut_down) g_notifiers.push_back(state);
	}
	if (shut_down) state->close();
	return state;
}
static void prepare_windows_runtime() {
	static std::once_flag once;
	std::call_once(once, []() {
		// This lets any thread that hasn't initialized COM use it, without choosing an apartment for the thread as CoInitialize would. That choice belongs to the engine, whose window needs a single threaded one for dialogs and the clipboard. It is never undone because other threads could still be using it.
		CO_MTA_USAGE_COOKIE cookie;
		CoIncrementMTAUsage(&cookie);
		// Windows can hold on to event handlers after they are revoked, so this library must never be unloaded.
		HMODULE module;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&notifications_shutdown), &module);
	});
}

static const PROPERTYKEY app_id_key = {{0x9f4c2855, 0x9f79, 0x4b39, {0xa8, 0xd0, 0xe1, 0xd4, 0x2d, 0xe1, 0xd5, 0xf3}}, 5}; // PKEY_AppUserModel_ID
static std::wstring get_executable_path() {
	std::wstring result(MAX_PATH, 0);
	while (true) {
		DWORD length = GetModuleFileNameW(nullptr, result.data(), (DWORD)result.size());
		if (!length) winrt::throw_last_error();
		if (length < result.size()) {
			result.resize(length);
			return result;
		}
		result.resize(result.size() * 2);
	}
}
static std::wstring get_start_menu_path() {
	wchar_t* path = nullptr;
	HRESULT hr = SHGetKnownFolderPath(FOLDERID_Programs, KF_FLAG_CREATE, nullptr, &path);
	std::wstring result = SUCCEEDED(hr) ? path : L"";
	CoTaskMemFree(path);
	winrt::check_hresult(hr);
	return result;
}
static std::wstring get_shortcut_app_id(const winrt::com_ptr<IShellLinkW>& link) {
	PROPVARIANT value;
	PropVariantInit(&value);
	winrt::check_hresult(link.as<IPropertyStore>()->GetValue(app_id_key, &value));
	std::wstring result = value.vt == VT_LPWSTR && value.pwszVal ? value.pwszVal : L"";
	PropVariantClear(&value);
	return result;
}
static std::string check_app_id(const std::wstring& id) {
	if (id.empty() || id.size() > 128) return "the app id must have between 1 and 128 characters";
	if (std::any_of(id.begin(), id.end(), [](wchar_t c) { return c <= ' ' || c == '\\'; })) return "the app id can't contain spaces, control characters or backslashes";
	return "";
}
static std::string check_shortcut_name(const std::wstring& name) { // It must be a plain filename so that nothing outside of the start menu can be written to.
	if (name.empty() || name.size() > 200) return "the shortcut name must have between 1 and 200 characters";
	if (std::any_of(name.begin(), name.end(), [](wchar_t c) { return c < ' ' || wcschr(L"\\/:*?\"<>|", c); })) return "the shortcut name contains characters that aren't allowed in a filename";
	return "";
}
#endif

class toast_notifier {
	int refcount = 1;
	std::mutex mutex;
	std::string app_id = "NVGT.Game";
	#ifdef notifications_available
	std::shared_ptr<notifier_state> state = create_state();
	#endif
public:
	#ifdef notifications_available
	~toast_notifier() { state->close(); }
	#endif
	void add_ref() { asAtomicInc(refcount); }
	void release() {
		if (asAtomicDec(refcount) < 1) delete this;
	}
	std::string get_app_id() {
		std::lock_guard<std::mutex> lock(mutex);
		return app_id;
	}
	void set_app_id(const std::string& id) {
		std::lock_guard<std::mutex> lock(mutex);
		app_id = id;
	}
	#ifdef notifications_available
	bool get_available() { return true; }
	std::string get_last_error() { return state->get_error(); }
	std::string get_action() { return state->get_action(); }
	bool show(const std::string& title, const std::string& body) { return show(title, body, {}, {}); }
	bool show_buttons(const std::string& title, const std::string& body, const std::string& buttons, const std::string& actions) {
		if (buttons.empty() && actions.empty()) return show(title, body);
		std::vector<std::string> labels = split(buttons), ids = split(actions);
		if (labels.size() != ids.size()) return state->fail("there must be as many actions as buttons");
		if (labels.size() > max_buttons) return state->fail("a notification can't have more than 5 buttons");
		for (size_t i = 0; i < labels.size(); i++) {
			if (labels[i].empty() || ids[i].empty()) return state->fail("buttons and actions can't be empty");
		}
		return show(title, body, labels, ids);
	}
	bool show(const std::string& title, const std::string& body, const std::vector<std::string>& labels, const std::vector<std::string>& ids) {
		try {
			std::wstring id = to_utf16(get_app_id());
			std::string problem = check_app_id(id);
			if (!problem.empty()) return state->fail(problem);
			prepare_windows_runtime();
			auto document = toasts::ToastNotificationManager::GetTemplateContent(toasts::ToastTemplateType::ToastText02);
			auto text = document.GetElementsByTagName(L"text");
			text.Item(0).AppendChild(document.CreateTextNode(to_xml_text(title)));
			text.Item(1).AppendChild(document.CreateTextNode(to_xml_text(body)));
			auto root = document.DocumentElement();
			root.SetAttribute(L"launch", L"default"); // What get_action returns if the notification itself is clicked.
			if (!labels.empty()) {
				auto buttons = document.CreateElement(L"actions");
				root.AppendChild(buttons);
				for (size_t i = 0; i < labels.size(); i++) {
					auto button = document.CreateElement(L"action");
					button.SetAttribute(L"content", to_xml_text(labels[i]));
					button.SetAttribute(L"arguments", to_xml_text(ids[i]));
					button.SetAttribute(L"activationType", L"foreground");
					buttons.AppendChild(button);
				}
			}
			return state->show(id, document);
		} catch (...) {
			return state->fail(describe_exception());
		}
	}
	bool install_shortcut(const std::string& id, const std::string& name) {
		try {
			std::wstring wide_id = to_utf16(id), wide_name = to_utf16(name);
			std::string problem = check_app_id(wide_id);
			if (problem.empty()) problem = check_shortcut_name(wide_name);
			if (!problem.empty()) return state->fail(problem);
			prepare_windows_runtime();
			std::wstring executable = get_executable_path(), path = get_start_menu_path() + L"\\" + wide_name + L".lnk";
			auto link = winrt::create_instance<IShellLinkW>(CLSID_ShellLink, CLSCTX_INPROC_SERVER);
			bool exists = GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES, current = false;
			if (exists) {
				winrt::check_hresult(link.as<IPersistFile>()->Load(path.c_str(), STGM_READ));
				if (get_shortcut_app_id(link) != wide_id) return state->fail("a different shortcut with this name already exists");
				wchar_t target[MAX_PATH] = {};
				current = link->GetPath(target, MAX_PATH, nullptr, SLGP_RAWPATH) == S_OK && !_wcsicmp(target, executable.c_str());
				link = winrt::create_instance<IShellLinkW>(CLSID_ShellLink, CLSCTX_INPROC_SERVER);
			}
			if (!current) {
				winrt::check_hresult(link->SetPath(executable.c_str()));
				winrt::check_hresult(link->SetWorkingDirectory(executable.substr(0, executable.find_last_of(L'\\')).c_str()));
				PROPVARIANT value;
				PropVariantInit(&value);
				value.vt = VT_LPWSTR;
				value.pwszVal = wide_id.data(); // SetValue copies this, so it must not be cleared.
				auto properties = link.as<IPropertyStore>();
				winrt::check_hresult(properties->SetValue(app_id_key, value));
				winrt::check_hresult(properties->Commit());
				winrt::check_hresult(link.as<IPersistFile>()->Save(path.c_str(), TRUE));
				SHChangeNotify(exists ? SHCNE_UPDATEITEM : SHCNE_CREATE, SHCNF_PATHW, path.c_str(), nullptr);
			}
			set_app_id(id);
			return state->succeed();
		} catch (...) {
			return state->fail(describe_exception());
		}
	}
	#else
	bool get_available() { return false; }
	std::string get_last_error() { return "notifications are not supported on this platform"; }
	std::string get_action() { return ""; }
	bool show(const std::string& title, const std::string& body) { return false; }
	bool show_buttons(const std::string& title, const std::string& body, const std::string& buttons, const std::string& actions) { return false; }
	bool install_shortcut(const std::string& id, const std::string& name) { return false; }
	#endif
};
static toast_notifier* new_toast_notifier() { return new toast_notifier(); }

plugin_main(nvgt_plugin_shared* shared) {
	if (!prepare_plugin(shared)) return false;
	asIScriptEngine* engine = shared->script_engine;
	engine->RegisterObjectType("toast_notifier", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("toast_notifier", asBEHAVE_FACTORY, "toast_notifier@ f()", asFUNCTION(new_toast_notifier), asCALL_CDECL);
	engine->RegisterObjectBehaviour("toast_notifier", asBEHAVE_ADDREF, "void f()", asMETHOD(toast_notifier, add_ref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("toast_notifier", asBEHAVE_RELEASE, "void f()", asMETHOD(toast_notifier, release), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "bool get_available() const property", asMETHOD(toast_notifier, get_available), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "string get_last_error() const property", asMETHOD(toast_notifier, get_last_error), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "string get_app_id() const property", asMETHOD(toast_notifier, get_app_id), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "void set_app_id(const string&in id) property", asMETHOD(toast_notifier, set_app_id), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "bool show(const string&in title, const string&in body)", asMETHODPR(toast_notifier, show, (const std::string&, const std::string&), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "bool show(const string&in title, const string&in body, const string&in buttons, const string&in actions)", asMETHOD(toast_notifier, show_buttons), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "string get_action()", asMETHOD(toast_notifier, get_action), asCALL_THISCALL);
	engine->RegisterObjectMethod("toast_notifier", "bool install_shortcut(const string&in app_id, const string&in name)", asMETHOD(toast_notifier, install_shortcut), asCALL_THISCALL);
	#ifdef notifications_available
	nvgt_register_shutdown_notification(notifications_shutdown);
	#endif
	return true;
}
