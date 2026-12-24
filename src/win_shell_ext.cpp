/* win_shell_ext.cpp - Windows 11 modern context menu (IExplorerCommand) shell extension
 *
 * Provides direct top-level Windows 11 File Explorer context menu integration for .nvgt scripts
 * (Run Script, Edit Script, Debug Script, and dynamic Compile Script targets) via a Sparse Package
 * MSIX manifest + native COM IExplorerCommand server with zero external runtime dependencies.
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

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <olectl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <shobjidl_core.h>
#include <atomic>
#include <cwctype>
#include <string>
#include <vector>
#include "win_shell_ext.h"

namespace {

HMODULE g_module = nullptr;
std::atomic<long> g_dll_refs{0};

std::wstring get_install_dir() {
	wchar_t path[32768];
	DWORD len = GetModuleFileNameW(g_module, path, static_cast<DWORD>(std::size(path)));
	if (len == 0 || len >= std::size(path)) return L"";
	std::wstring dir(path, len);
	size_t slash = dir.find_last_of(L"\\/");
	if (slash != std::wstring::npos) dir.resize(slash);
	return dir;
}

bool file_exists(const std::wstring& path) {
	DWORD attrs = GetFileAttributesW(path.c_str());
	return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool ends_with_nvgt_ext(const std::wstring& path) {
	if (path.size() < 5) return false;
	const wchar_t* ext = path.c_str() + (path.size() - 5);
	return _wcsicmp(ext, L".nvgt") == 0;
}

std::vector<std::wstring> collect_nvgt_files(IShellItemArray* items) {
	std::vector<std::wstring> out;
	if (!items) return out;
	DWORD count = 0;
	if (FAILED(items->GetCount(&count)) || count == 0) return out;
	out.reserve(count);
	for (DWORD i = 0; i < count; ++i) {
		IShellItem* item = nullptr;
		if (SUCCEEDED(items->GetItemAt(i, &item)) && item) {
			PWSTR path = nullptr;
			if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
				std::wstring wpath(path);
				CoTaskMemFree(path);
				if (ends_with_nvgt_ext(wpath)) out.push_back(std::move(wpath));
			}
			item->Release();
		}
	}
	return out;
}

std::wstring parent_dir_of(const std::wstring& file_path) {
	size_t slash = file_path.find_last_of(L"\\/");
	return (slash != std::wstring::npos) ? file_path.substr(0, slash) : L"";
}

bool query_reg_string(HKEY root, const wchar_t* subkey, const wchar_t* value_name, std::wstring& out) {
	HKEY key = nullptr;
	if (RegOpenKeyExW(root, subkey, 0, KEY_READ, &key) != ERROR_SUCCESS) return false;
	DWORD type = 0;
	DWORD size = 0;
	LONG rc = RegQueryValueExW(key, value_name, nullptr, &type, nullptr, &size);
	if (rc != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size == 0) {
		RegCloseKey(key);
		return false;
	}
	std::wstring raw(size / sizeof(wchar_t), L'\0');
	rc = RegQueryValueExW(key, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(raw.data()), &size);
	RegCloseKey(key);
	if (rc != ERROR_SUCCESS) return false;
	while (!raw.empty() && raw.back() == L'\0') raw.pop_back();
	if (type == REG_EXPAND_SZ) {
		DWORD needed = ExpandEnvironmentStringsW(raw.c_str(), nullptr, 0);
		if (needed > 0) {
			std::wstring expanded(needed, L'\0');
			DWORD written = ExpandEnvironmentStringsW(raw.c_str(), expanded.data(), needed);
			if (written > 0) {
				expanded.resize(written);
				while (!expanded.empty() && expanded.back() == L'\0') expanded.pop_back();
				out = std::move(expanded);
				return true;
			}
		}
	}
	out = std::move(raw);
	return !out.empty();
}

void launch_process(const std::wstring& exe, const std::wstring& args, const std::wstring& workdir) {
	ShellExecuteW(
		nullptr,
		L"open",
		exe.c_str(),
		args.empty() ? nullptr : args.c_str(),
		workdir.empty() ? nullptr : workdir.c_str(),
		SW_SHOWNORMAL
	);
}

void launch_editor_for_file(const std::wstring& script_path) {
	std::wstring cmd_template;
	if (!query_reg_string(HKEY_CURRENT_USER, L"Software\\Classes\\NVGTScript\\shell\\edit\\command", nullptr, cmd_template)) {
		query_reg_string(HKEY_LOCAL_MACHINE, L"Software\\Classes\\NVGTScript\\shell\\edit\\command", nullptr, cmd_template);
	}
	std::wstring workdir = parent_dir_of(script_path);
	if (!cmd_template.empty()) {
		std::wstring cmd = cmd_template;
		bool replaced = false;
		for (const wchar_t* token : { L"%L", L"%l", L"%1" }) {
			size_t pos = cmd.find(token);
			while (pos != std::wstring::npos) {
				cmd.replace(pos, 2, script_path);
				pos = cmd.find(token, pos + script_path.size());
				replaced = true;
			}
		}
		if (!replaced) {
			cmd += L" \"";
			cmd += script_path;
			cmd += L"\"";
		}
		STARTUPINFOW si = {};
		si.cb = sizeof(si);
		PROCESS_INFORMATION pi = {};
		std::vector<wchar_t> mutable_cmd(cmd.begin(), cmd.end());
		mutable_cmd.push_back(L'\0');
		if (CreateProcessW(nullptr, mutable_cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, workdir.empty() ? nullptr : workdir.c_str(), &si, &pi)) {
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
			return;
		}
	}
	launch_process(L"notepad.exe", L"\"" + script_path + L"\"", workdir);
}

enum class CommandKind {
	RootMenu,
	RunScript,
	EditScript,
	DebugScript,
	CompileMenu,
	CompileTarget,
};

struct CompilePlatformDef {
	const wchar_t* stub_filename;
	const wchar_t* platform_arg;
	const wchar_t* display_name;
	BYTE guid_id;
};

static const CompilePlatformDef kCompilePlatforms[] = {
	{ L"nvgt_windows.bin",       L"windows",       L"Windows",       0x20 },
	{ L"nvgt_windows_arm64.bin", L"windows_arm64", L"Windows ARM64", 0x22 },
	{ L"nvgt_mac.bin",           L"mac",           L"macOS",         0x24 },
	{ L"nvgt_linux.bin",         L"linux",         L"Linux",         0x26 },
	{ L"nvgt_linux_arm64.bin",   L"linux_arm64",   L"Linux ARM64",   0x2C },
	{ L"nvgt_android.bin",       L"android",       L"Android",       0x28 },
	{ L"nvgt_ios.bin",           L"ios",           L"iOS",           0x2A },
};

GUID make_command_guid(BYTE suffix) {
	GUID g = CLSID_NVGTContextMenu;
	g.Data4[7] = suffix;
	return g;
}

class NVGTExplorerCommand;

class NVGTEnumExplorerCommand final : public IEnumExplorerCommand {
	std::atomic<ULONG> _refs{1};
	std::vector<IExplorerCommand*> _commands;
	size_t _index = 0;

public:
	explicit NVGTEnumExplorerCommand(std::vector<IExplorerCommand*> commands)
		: _commands(std::move(commands)) {
		++g_dll_refs;
	}

	~NVGTEnumExplorerCommand() {
		for (IExplorerCommand* cmd : _commands) {
			if (cmd) cmd->Release();
		}
		--g_dll_refs;
	}

	IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IEnumExplorerCommand)) {
			*ppv = static_cast<IEnumExplorerCommand*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	IFACEMETHODIMP_(ULONG) AddRef() override {
		return ++_refs;
	}

	IFACEMETHODIMP_(ULONG) Release() override {
		ULONG remaining = --_refs;
		if (remaining == 0) delete this;
		return remaining;
	}

	IFACEMETHODIMP Next(ULONG celt, IExplorerCommand** pUICommand, ULONG* pceltFetched) override {
		if (!pUICommand) return E_POINTER;
		ULONG fetched = 0;
		while (fetched < celt && _index < _commands.size()) {
			pUICommand[fetched] = _commands[_index];
			pUICommand[fetched]->AddRef();
			++_index;
			++fetched;
		}
		if (pceltFetched) *pceltFetched = fetched;
		return (fetched == celt) ? S_OK : S_FALSE;
	}

	IFACEMETHODIMP Skip(ULONG celt) override {
		if (_index + celt <= _commands.size()) {
			_index += celt;
			return S_OK;
		}
		_index = _commands.size();
		return S_FALSE;
	}

	IFACEMETHODIMP Reset() override {
		_index = 0;
		return S_OK;
	}

	IFACEMETHODIMP Clone(IEnumExplorerCommand** ppenum) override {
		if (!ppenum) return E_POINTER;
		std::vector<IExplorerCommand*> copy;
		copy.reserve(_commands.size());
		for (IExplorerCommand* cmd : _commands) {
			if (cmd) cmd->AddRef();
			copy.push_back(cmd);
		}
		auto* cloned = new NVGTEnumExplorerCommand(std::move(copy));
		cloned->_index = _index;
		*ppenum = cloned;
		return S_OK;
	}
};

class NVGTExplorerCommand final : public IExplorerCommand, public IObjectWithSite {
	std::atomic<ULONG> _refs{1};
	IUnknown* _site = nullptr;
	CommandKind _kind;
	std::wstring _title;
	std::wstring _platform;
	bool _compile_debug = false;
	GUID _canonical_guid;

	static std::vector<IExplorerCommand*> build_compile_subcommands() {
		std::vector<IExplorerCommand*> subs;
		std::wstring stub_dir = get_install_dir();
		if (stub_dir.empty()) return subs;
		stub_dir += L"\\stub\\";
		for (const auto& def : kCompilePlatforms) {
			if (!file_exists(stub_dir + def.stub_filename)) continue;
			subs.push_back(new NVGTExplorerCommand(
				CommandKind::CompileTarget,
				std::wstring(def.display_name) + L" (Debug)",
				def.platform_arg,
				true,
				make_command_guid(def.guid_id)
			));
			subs.push_back(new NVGTExplorerCommand(
				CommandKind::CompileTarget,
				std::wstring(def.display_name) + L" (Release)",
				def.platform_arg,
				false,
				make_command_guid(static_cast<BYTE>(def.guid_id + 1))
			));
		}
		return subs;
	}

	static bool has_any_stub() {
		std::wstring stub_dir = get_install_dir();
		if (stub_dir.empty()) return false;
		stub_dir += L"\\stub\\";
		for (const auto& def : kCompilePlatforms) {
			if (file_exists(stub_dir + def.stub_filename)) return true;
		}
		return false;
	}

public:
	NVGTExplorerCommand(
		CommandKind kind,
		std::wstring title,
		std::wstring platform,
		bool compile_debug,
		GUID canonical_guid
	)
		: _kind(kind),
		  _title(std::move(title)),
		  _platform(std::move(platform)),
		  _compile_debug(compile_debug),
		  _canonical_guid(canonical_guid) {
		++g_dll_refs;
	}

	~NVGTExplorerCommand() {
		if (_site) _site->Release();
		--g_dll_refs;
	}

	static NVGTExplorerCommand* create_root() {
		return new NVGTExplorerCommand(
			CommandKind::RootMenu,
			L"NVGT",
			L"",
			false,
			CLSID_NVGTContextMenu
		);
	}

	// IUnknown
	IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IExplorerCommand)) {
			*ppv = static_cast<IExplorerCommand*>(this);
			AddRef();
			return S_OK;
		}
		if (IsEqualIID(riid, IID_IObjectWithSite)) {
			*ppv = static_cast<IObjectWithSite*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	IFACEMETHODIMP_(ULONG) AddRef() override {
		return ++_refs;
	}

	IFACEMETHODIMP_(ULONG) Release() override {
		ULONG remaining = --_refs;
		if (remaining == 0) delete this;
		return remaining;
	}

	// IObjectWithSite
	IFACEMETHODIMP SetSite(IUnknown* pUnkSite) override {
		if (_site) _site->Release();
		_site = pUnkSite;
		if (_site) _site->AddRef();
		return S_OK;
	}

	IFACEMETHODIMP GetSite(REFIID riid, void** ppvSite) override {
		if (!ppvSite) return E_POINTER;
		if (!_site) {
			*ppvSite = nullptr;
			return E_FAIL;
		}
		return _site->QueryInterface(riid, ppvSite);
	}

	// IExplorerCommand
	IFACEMETHODIMP GetTitle(IShellItemArray* /*psiItemArray*/, LPWSTR* ppszName) override {
		if (!ppszName) return E_POINTER;
		return SHStrDupW(_title.c_str(), ppszName);
	}

	IFACEMETHODIMP GetIcon(IShellItemArray* /*psiItemArray*/, LPWSTR* ppszIcon) override {
		if (!ppszIcon) return E_POINTER;
		*ppszIcon = nullptr;
		if (_kind != CommandKind::RootMenu) return E_NOTIMPL;
		std::wstring dir = get_install_dir();
		if (dir.empty()) return E_NOTIMPL;
		std::wstring exe = dir + L"\\nvgtw.exe";
		if (!file_exists(exe)) return E_NOTIMPL;
		std::wstring icon_spec = exe + L",0";
		return SHStrDupW(icon_spec.c_str(), ppszIcon);
	}

	IFACEMETHODIMP GetToolTip(IShellItemArray* /*psiItemArray*/, LPWSTR* ppszInfotip) override {
		if (!ppszInfotip) return E_POINTER;
		*ppszInfotip = nullptr;
		return E_NOTIMPL;
	}

	IFACEMETHODIMP GetCanonicalName(GUID* pguidCommandName) override {
		if (!pguidCommandName) return E_POINTER;
		*pguidCommandName = _canonical_guid;
		return S_OK;
	}

	IFACEMETHODIMP GetState(IShellItemArray* psiItemArray, BOOL /*fOkToBeSlow*/, EXPCMDSTATE* pCmdState) override {
		if (!pCmdState) return E_POINTER;
		if (psiItemArray != nullptr) {
			auto files = collect_nvgt_files(psiItemArray);
			if (files.empty()) {
				*pCmdState = ECS_HIDDEN;
				return S_OK;
			}
		}
		if (_kind == CommandKind::CompileMenu && !has_any_stub()) {
			*pCmdState = ECS_HIDDEN;
			return S_OK;
		}
		*pCmdState = ECS_ENABLED;
		return S_OK;
	}

	IFACEMETHODIMP Invoke(IShellItemArray* psiItemArray, IBindCtx* /*pbc*/) override {
		if (_kind == CommandKind::RootMenu || _kind == CommandKind::CompileMenu) return S_OK;
		auto files = collect_nvgt_files(psiItemArray);
		if (files.empty()) return S_OK;
		std::wstring dir = get_install_dir();
		std::wstring nvgtw_exe = dir.empty() ? L"nvgtw.exe" : (dir + L"\\nvgtw.exe");
		std::wstring nvgt_exe = dir.empty() ? L"nvgt.exe" : (dir + L"\\nvgt.exe");

		for (const std::wstring& file : files) {
			std::wstring workdir = parent_dir_of(file);
			switch (_kind) {
				case CommandKind::RunScript:
					launch_process(nvgtw_exe, L"\"" + file + L"\"", workdir);
					break;
				case CommandKind::EditScript:
					launch_editor_for_file(file);
					break;
				case CommandKind::DebugScript:
					launch_process(nvgt_exe, L"-d \"" + file + L"\"", workdir);
					break;
				case CommandKind::CompileTarget: {
					std::wstring mode_flag = _compile_debug ? L"-C" : L"-c";
					std::wstring args = L"-p" + _platform + L" " + mode_flag + L" \"" + file + L"\"";
					launch_process(nvgtw_exe, args, workdir);
					break;
				}
				default:
					break;
			}
		}
		return S_OK;
	}

	IFACEMETHODIMP GetFlags(EXPCMDFLAGS* pFlags) override {
		if (!pFlags) return E_POINTER;
		if (_kind == CommandKind::RootMenu || _kind == CommandKind::CompileMenu) {
			*pFlags = ECF_HASSUBCOMMANDS;
		} else {
			*pFlags = ECF_DEFAULT;
		}
		return S_OK;
	}

	IFACEMETHODIMP EnumSubCommands(IEnumExplorerCommand** ppEnum) override {
		if (!ppEnum) return E_POINTER;
		*ppEnum = nullptr;
		if (_kind == CommandKind::RootMenu) {
			std::vector<IExplorerCommand*> subs;
			subs.push_back(new NVGTExplorerCommand(CommandKind::RunScript,   L"Run Script",     L"", false, make_command_guid(0x02)));
			subs.push_back(new NVGTExplorerCommand(CommandKind::EditScript,  L"Edit Script",    L"", false, make_command_guid(0x03)));
			subs.push_back(new NVGTExplorerCommand(CommandKind::DebugScript, L"Debug Script",   L"", false, make_command_guid(0x04)));
			subs.push_back(new NVGTExplorerCommand(CommandKind::CompileMenu, L"Compile Script", L"", false, make_command_guid(0x05)));
			*ppEnum = new NVGTEnumExplorerCommand(std::move(subs));
			return S_OK;
		}
		if (_kind == CommandKind::CompileMenu) {
			auto subs = build_compile_subcommands();
			*ppEnum = new NVGTEnumExplorerCommand(std::move(subs));
			return S_OK;
		}
		return E_NOTIMPL;
	}
};

class NVGTClassFactory final : public IClassFactory {
	std::atomic<ULONG> _refs{1};

public:
	NVGTClassFactory() { ++g_dll_refs; }
	~NVGTClassFactory() { --g_dll_refs; }

	IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
			*ppv = static_cast<IClassFactory*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	IFACEMETHODIMP_(ULONG) AddRef() override {
		return ++_refs;
	}

	IFACEMETHODIMP_(ULONG) Release() override {
		ULONG remaining = --_refs;
		if (remaining == 0) delete this;
		return remaining;
	}

	IFACEMETHODIMP CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject) override {
		if (!ppvObject) return E_POINTER;
		*ppvObject = nullptr;
		if (pUnkOuter != nullptr) return CLASS_E_NOAGGREGATION;
		NVGTExplorerCommand* cmd = NVGTExplorerCommand::create_root();
		HRESULT hr = cmd->QueryInterface(riid, ppvObject);
		cmd->Release();
		return hr;
	}

	IFACEMETHODIMP LockServer(BOOL fLock) override {
		if (fLock) ++g_dll_refs;
		else --g_dll_refs;
		return S_OK;
	}
};

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
	if (fdwReason == DLL_PROCESS_ATTACH) {
		g_module = hinstDLL;
		DisableThreadLibraryCalls(hinstDLL);
	}
	return TRUE;
}

STDAPI DllCanUnloadNow() {
	return g_dll_refs.load() == 0 ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv) {
	if (!ppv) return E_POINTER;
	*ppv = nullptr;
	if (!IsEqualCLSID(rclsid, CLSID_NVGTContextMenu)) return CLASS_E_CLASSNOTAVAILABLE;
	auto* factory = new NVGTClassFactory();
	HRESULT hr = factory->QueryInterface(riid, ppv);
	factory->Release();
	return hr;
}

STDAPI DllRegisterServer() {
	wchar_t dll_path[32768];
	DWORD len = GetModuleFileNameW(g_module, dll_path, static_cast<DWORD>(std::size(dll_path)));
	if (len == 0 || len >= std::size(dll_path)) return E_FAIL;

	std::wstring clsid_key = std::wstring(L"Software\\Classes\\CLSID\\") + NVGT_SHELL_CLSID_STR;
	std::wstring inproc_key = clsid_key + L"\\InprocServer32";

	HKEY key = nullptr;
	if (RegCreateKeyExW(HKEY_CURRENT_USER, clsid_key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) {
		return SELFREG_E_CLASS;
	}
	const wchar_t* desc = L"NVGT Windows 11 Context Menu Handler";
	RegSetValueExW(key, nullptr, 0, REG_SZ, reinterpret_cast<const BYTE*>(desc), static_cast<DWORD>((wcslen(desc) + 1) * sizeof(wchar_t)));
	RegCloseKey(key);

	if (RegCreateKeyExW(HKEY_CURRENT_USER, inproc_key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) {
		return SELFREG_E_CLASS;
	}
	RegSetValueExW(key, nullptr, 0, REG_SZ, reinterpret_cast<const BYTE*>(dll_path), static_cast<DWORD>((len + 1) * sizeof(wchar_t)));
	const wchar_t* model = L"Apartment";
	RegSetValueExW(key, L"ThreadingModel", 0, REG_SZ, reinterpret_cast<const BYTE*>(model), static_cast<DWORD>((wcslen(model) + 1) * sizeof(wchar_t)));
	RegCloseKey(key);
	return S_OK;
}

STDAPI DllUnregisterServer() {
	std::wstring clsid_key = std::wstring(L"Software\\Classes\\CLSID\\") + NVGT_SHELL_CLSID_STR;
	LSTATUS st = RegDeleteTreeW(HKEY_CURRENT_USER, clsid_key.c_str());
	return (st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND) ? S_OK : E_FAIL;
}
