/* system_fingerprint.cpp - code for identifying the computer that a script runs on
 * The functions that collect facts about the system are separate from those that combine them. The combinations of generate_system_fingerprint and generate_system_fingerprint_legacy1 must never change, nor must the facts that they use: scripts compare the results with those that they stored years ago, to check licenses or to enforce bans.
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
#include <vector>
#include <SDL3/SDL.h>
#ifdef _WIN32
	#define WIN32_LEAN_AND_MEAN
	#define VC_EXTRALEAN
	#include <windows.h>
	#include <iphlpapi.h>
	#if defined(_M_IX86) || defined(_M_X64)
		#include <intrin.h>
	#endif
#else
	#include <sys/types.h>
	#include <sys/socket.h>
	#include <unistd.h>
	#ifdef __APPLE__
		#include <TargetConditionals.h>
		#include <ifaddrs.h>
		#include <net/if_dl.h>
		#include <net/if_types.h>
		#if !TARGET_OS_IPHONE
			#include <CoreFoundation/CoreFoundation.h>
			#include <IOKit/IOKitLib.h>
		#endif
		#include "apple.h"
	#else
		#include <sys/ioctl.h>
		#include <sys/utsname.h>
		#include <netinet/in.h>
		#include <linux/if.h>
		#include <linux/sockios.h>
		#if !defined(__ANDROID__) && (defined(__i386__) || defined(__x86_64__))
			#include <cpuid.h>
		#endif
		#ifdef __ANDROID__
			#include "android.h"
		#else
			#include <fstream>
		#endif
	#endif
#endif
#include <obfuscate.h>
#include <Poco/Path.h>
#include <Poco/String.h>
#include "system_fingerprint.h"
#include "hash.h"

// Combinations. These only depend on their arguments, so that they can be checked with facts of any system.

uint16_t fingerprint_sum(const std::string& bytes) {
	uint32_t sum = 0;
	for (size_t i = 0; i < bytes.size(); i++) sum += (uint32_t)(unsigned char)bytes[i] << (i % 2 ? 8 : 0);
	return (uint16_t)sum;
}

std::string fingerprint_encode(const std::string& text) {
	// The last character of the alphabet is a null, so many fingerprints contain some. That was a mistake, but it can't be corrected without changing them.
	static const std::string alphabet("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz\0", 63);
	const std::string digest = sha256(text, true);
	std::string result;
	for (size_t i = 0; i < digest.size(); i++) {
		uint32_t value = 0;
		for (size_t j = 0; j < 4; j++) value += (unsigned char)digest[(i + j) % digest.size()];
		value = ~value * (uint32_t)(i + 1);
		result += alphabet[value >> 4 & 14];
		result += alphabet[value & 62];
	}
	return result;
}

std::string fingerprint_combine(int memory, const std::string& processor, uint16_t processor_sum, uint16_t disk_sum, const std::string& application_id) {
	return fingerprint_encode(std::to_string(memory) + processor + std::to_string(processor_sum) + std::to_string(disk_sum) + application_id);
}

std::string fingerprint_combine_legacy1(std::pair<uint16_t, uint16_t> adapter_sums, uint16_t processor_sum, uint16_t disk_sum, const std::string& application_id) {
	const auto [lower, higher] = std::minmax(adapter_sums.first, adapter_sums.second);
	return fingerprint_encode(std::to_string(lower) + std::to_string(higher) + std::to_string(processor_sum) + std::to_string(disk_sum) + application_id);
}

std::string system_id_combine(const std::vector<std::string>& identifiers, const std::string& application_id) {
	if (std::all_of(identifiers.begin(), identifiers.end(), [](const std::string& i) { return i.empty(); })) return "";
	// The lengths make sure that different values can't result in the same text.
	std::string text = "nvgt system id 1\n";
	for (const std::string& i : identifiers) text += std::to_string(i.size()) + ":" + i + "\n";
	return sha256(text + std::to_string(application_id.size()) + ":" + application_id, false);
}

std::string smbios_find_uuid(const std::string& table) {
	for (size_t pos = 0; pos + 4 <= table.size();) {
		const size_t type = (unsigned char)table[pos], size = (unsigned char)table[pos + 1];
		if (size < 4 || pos + size > table.size()) break;
		if (type == 1 && size >= 24) {
			const std::string uuid = table.substr(pos + 8, 16);
			// The standard reserves these two values for a computer without a UUID.
			if (uuid == std::string(16, '\0') || uuid == std::string(16, '\xff')) return "";
			return uuid;
		}
		// The strings of a structure follow it, up to an empty one.
		pos = table.find(std::string(2, '\0'), pos + size);
		if (pos == std::string::npos) break;
		pos += 2;
	}
	return "";
}

// Facts about the system.

#ifdef __APPLE__
static std::string platform_expert_text(const char* name) {
	std::string result;
	#if !TARGET_OS_IPHONE
	io_service_t service = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("IOPlatformExpertDevice"));
	if (!service) return result;
	CFStringRef key = CFStringCreateWithCString(kCFAllocatorDefault, name, kCFStringEncodingASCII);
	CFTypeRef value = IORegistryEntryCreateCFProperty(service, key, kCFAllocatorDefault, 0);
	CFRelease(key);
	IOObjectRelease(service);
	if (!value) return result;
	char text[256];
	if (CFGetTypeID(value) == CFStringGetTypeID() && CFStringGetCString((CFStringRef)value, text, sizeof(text), kCFStringEncodingMacRoman)) result = text;
	CFRelease(value);
	#endif
	return result;
}
#endif

static uint16_t get_processor_sum() {
	#if defined(__APPLE__)
	return (uint16_t)(SDL_GetNumLogicalCPUCores() + SDL_GetCPUCacheLineSize());
	#elif defined(__ANDROID__)
	return 0;
	#elif defined(_M_IX86) || defined(_M_X64) || defined(__i386__) || defined(__x86_64__)
	// The number of the last basic leaf, and the name of the manufacturer. They are the same on all cores.
	int registers[4] = {0, 0, 0, 0};
	#ifdef _WIN32
	__cpuid(registers, 0);
	#else
	__cpuid(0, registers[0], registers[1], registers[2], registers[3]);
	#endif
	return fingerprint_sum(std::string((const char*)registers, sizeof(registers)));
	#elif defined(_WIN32)
	SYSTEM_INFO info = {};
	GetNativeSystemInfo(&info);
	return (uint16_t)(info.wProcessorArchitecture + info.wProcessorLevel + info.wProcessorRevision + SDL_GetNumLogicalCPUCores() + SDL_GetCPUCacheLineSize());
	#else
	return 589; // Every ARM computer with Linux has had this value from the start.
	#endif
}

static uint16_t get_disk_sum() {
	#if defined(_WIN32)
	DWORD serial = 0;
	GetVolumeInformationW(L"c:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
	return fingerprint_sum(std::string((const char*)&serial, sizeof(serial)));
	#elif defined(__APPLE__)
	// Instead of the disk, this is about the serial number of the computer. Its characters are distributed over 8 bytes, and only the first two are used.
	std::string bytes(2, '\0');
	const std::string serial = platform_expert_text("IOPlatformSerialNumber");
	for (size_t i = 0; i < serial.size(); i++) if (i % 8 < 2) bytes[i % 8] ^= serial[i];
	return fingerprint_sum(bytes);
	#else
	// The name of the computer takes the place of the disk.
	utsname names;
	return fingerprint_sum(uname(&names) < 0 ? "unknown" : names.nodename);
	#endif
}

static std::pair<uint16_t, uint16_t> get_adapter_sums() {
	std::vector<uint16_t> sums;
	#if defined(_WIN32)
	std::vector<IP_ADAPTER_INFO> adapters(32); // The result is as without any adapters if there are more.
	ULONG size = (ULONG)(adapters.size() * sizeof(IP_ADAPTER_INFO));
	if (GetAdaptersInfo(adapters.data(), &size) == ERROR_SUCCESS)
		for (const IP_ADAPTER_INFO* a = adapters.data(); a && sums.size() < 2; a = a->Next) sums.push_back(fingerprint_sum(std::string((const char*)a->Address, a->AddressLength)));
	#elif defined(__APPLE__)
	ifaddrs* adapters = nullptr;
	if (getifaddrs(&adapters) == 0) {
		for (const ifaddrs* a = adapters; a && sums.size() < 2; a = a->ifa_next) {
			if (!a->ifa_addr || a->ifa_addr->sa_family != AF_LINK) continue;
			const sockaddr_dl* link = (const sockaddr_dl*)a->ifa_addr;
			if (link->sdl_type == IFT_ETHER) sums.push_back(fingerprint_sum(std::string((const char*)LLADDR(link), 6)));
		}
		freeifaddrs(adapters);
	}
	#else
	// Only adapters with an IPv4 address are listed. The first one is usually the loopback device, with an address of zeros.
	const int s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s >= 0) {
		std::vector<ifreq> adapters(128);
		ifconf list = {};
		list.ifc_len = (int)(adapters.size() * sizeof(ifreq));
		list.ifc_req = adapters.data();
		if (ioctl(s, SIOCGIFCONF, &list) == 0)
			for (size_t i = 0; i < list.ifc_len / sizeof(ifreq) && sums.size() < 2; i++)
				if (ioctl(s, SIOCGIFHWADDR, &adapters[i]) == 0) sums.push_back(fingerprint_sum(std::string(adapters[i].ifr_hwaddr.sa_data, 6)));
		close(s);
	}
	#endif
	sums.resize(2);
	return {sums[0], sums[1]};
}

// Identifiers that the system or the manufacturer gives to one computer or installation. An identifier that isn't available is an empty string.
static std::vector<std::string> get_system_identifiers() {
	#if defined(_WIN32)
	std::string guid, table;
	char text[256] = "";
	DWORD size = sizeof(text);
	if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", "MachineGuid", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, text, &size) == ERROR_SUCCESS) guid = Poco::toLower(Poco::trim(std::string(text)));
	// The GUID belongs to the installation and is copied with an image of the disk, but the UUID in the firmware isn't.
	table.resize(GetSystemFirmwareTable('RSMB', 0, nullptr, 0));
	if (!table.empty() && GetSystemFirmwareTable('RSMB', 0, table.data(), (DWORD)table.size()) != table.size()) table.clear();
	return {guid, smbios_find_uuid(table.size() > 8 ? table.substr(8) : "")}; // The table comes after a header of 8 bytes.
	#elif defined(__ANDROID__)
	return {android_get_device_id()};
	#elif defined(__APPLE__)
		#if TARGET_OS_IPHONE
		return {apple_get_vendor_id()};
		#else
		return {platform_expert_text("IOPlatformUUID")};
		#endif
	#else
	for (const char* path : {"/etc/machine-id", "/var/lib/dbus/machine-id"}) {
		std::string id;
		std::ifstream file(path);
		// An image that was prepared for copying can contain an empty file or the word uninitialized.
		if (file >> id && id.size() == 32 && id.find_first_not_of("0123456789abcdef") == std::string::npos && id.find_first_not_of('0') != std::string::npos) return {id};
	}
	return {};
	#endif
}

std::string generate_system_fingerprint(const std::string& application_id) {
	// These variables only exist on Windows. Elsewhere the text remains as it is.
	return fingerprint_combine(SDL_GetSystemRAM(), Poco::Path::expand(std::string(_O("%NUMBER_OF_PROCESSORS% %PROCESSOR_ARCHITECTURE% %PROCESSOR_IDENTIFIER% %PROCESSOR_LEVEL% %PROCESSOR_REVISION%"))), get_processor_sum(), get_disk_sum(), application_id);
}
std::string generate_system_fingerprint_legacy1(const std::string& application_id) { return fingerprint_combine_legacy1(get_adapter_sums(), get_processor_sum(), get_disk_sum(), application_id); }
std::string generate_system_id(const std::string& application_id) { return system_id_combine(get_system_identifiers(), application_id); }

void RegisterSystemFingerprintFunction(asIScriptEngine* engine) {
	engine->RegisterGlobalFunction(_O("string generate_system_fingerprint(const string&in application_id = \"\")"), asFUNCTION(generate_system_fingerprint), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string generate_system_fingerprint_legacy1(const string&in application_id = \"\")"), asFUNCTION(generate_system_fingerprint_legacy1), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string generate_system_id(const string&in application_id = \"\")"), asFUNCTION(generate_system_id), asCALL_CDECL);
}
