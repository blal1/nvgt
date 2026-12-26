/* apple_bundling.cpp - icons, property lists and signatures of the application bundles made for macOS and iOS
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

#include "xplatform.h"
#if !defined(NVGT_STUB) && !defined(NVGT_MOBILE) && !defined(NVGT_LIBRARY)
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <sstream>
#include <vector>
#include <Poco/BinaryReader.h>
#include <Poco/Checksum.h>
#include <Poco/DeflatingStream.h>
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/FileStream.h>
#include <Poco/Format.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>
#include <Poco/NumberParser.h>
#include <Poco/Path.h>
#include <Poco/StreamCopier.h>
#include <Poco/String.h>
#include <Poco/StringTokenizer.h>
#include <Poco/TemporaryFile.h>
#include <SDL3/SDL.h>
#include "apple_bundling.h"
#include "bundling.h"
#include "misc_functions.h" // is_valid_utf8
#include "nvgt.h"
using namespace std;
using namespace Poco;

static const string g_default_ios_minimum = "16.0"; // Used if the stub doesn't tell, see CMakePresets.json.

static string read_file(const string& path) {
	string result;
	FileInputStream f(path);
	StreamCopier::copyToString(f, result);
	return result;
}
static void write_file(const string& path, const string& data) {
	FileOutputStream f(path);
	f.write(data.data(), data.size());
	f.close();
}

// Property lists
plist_ptr make_plist_dict() { return plist_ptr(plist_new_dict(), plist_free); }
plist_t make_plist_string(const string& text) {
	bool valid = is_valid_utf8(text, false);
	for (const char c : text) {
		if (uint8_t(c) < 32 && c != '\t' && c != '\n' && c != '\r') valid = false;
	}
	if (!valid) throw Exception("the name, version or another text for the application contains characters that aren't allowed there. Check that the configuration file is saved as UTF-8");
	return plist_new_string(text.c_str());
}
void write_plist(plist_t plist, const string& path) {
	char* xml = nullptr;
	uint32_t size = 0;
	if (plist_to_xml(plist, &xml, &size) != PLIST_ERR_SUCCESS) throw Exception(format("unable to create %s", path));
	const string data(xml, size);
	plist_mem_free(xml);
	write_file(path, data);
}
static plist_ptr parse_plist_dict(const string& data, const string& name) {
	plist_t plist = nullptr;
	plist_from_memory(data.data(), data.size(), &plist, nullptr);
	plist_ptr result(plist, plist_free);
	if (!plist || plist_get_node_type(plist) != PLIST_DICT) throw Exception(format("%s isn't a valid property list with a dictionary", name));
	return result;
}
static string get_plist_string(plist_t node) {
	if (!node || plist_get_node_type(node) != PLIST_STRING) return "";
	uint64_t length = 0;
	const char* text = plist_get_string_ptr(node, &length);
	return string(text, length);
}
static void set_plist_strings(plist_t dict, const char* key, const vector<string>& values) {
	plist_t array = plist_new_array();
	for (const string& value : values) plist_array_append_item(array, make_plist_string(value));
	plist_dict_set_item(dict, key, array);
}

// Mach-O
static string format_macho_version(uint32_t version) {
	const string result = format("%u.%u", version >> 16, version >> 8 & 0xff);
	return version & 0xff ? format("%s.%u", result, version & 0xff) : result;
}
macho_versions read_macho_versions(istream& program) {
	macho_versions result;
	BinaryReader br(program, BinaryReader::LITTLE_ENDIAN_BYTE_ORDER);
	uint32_t command_count = 0, command_size = 0;
	program.seekg(16);
	br >> command_count >> command_size;
	streamoff position = 32;
	const streamoff end = position + command_size;
	for (uint32_t i = 0; i < command_count && position + 16 <= end && program.good(); i++) {
		uint32_t command = 0, size = 0, minimum = 0, sdk = 0;
		program.seekg(position);
		br >> command >> size;
		if (command == 0x32) br >> minimum; // LC_BUILD_VERSION has a platform before the versions, LC_VERSION_MIN_IPHONEOS doesn't.
		if (command == 0x32 || command == 0x25) {
			br >> minimum >> sdk;
			if (!program.good()) break;
			result.minimum = format_macho_version(minimum);
			if (sdk) result.sdk = format_macho_version(sdk);
			break;
		}
		if (size < 8) break;
		position += size;
	}
	program.clear();
	return result;
}
static bool is_macho(const string& path) {
	FileInputStream f(path);
	uint8_t header[8] = {};
	f.read((char*)header, sizeof(header));
	if (f.gcount() < (streamsize)sizeof(header)) return false;
	const uint32_t magic = uint32_t(header[0]) << 24 | header[1] << 16 | header[2] << 8 | header[3];
	if (magic == 0xcffaedfe || magic == 0xcefaedfe || magic == 0xfeedface || magic == 0xfeedfacf) return true;
	return (magic == 0xcafebabe || magic == 0xcafebabf) && !header[4] && !header[5] && !header[6] && header[7] < 32; // Java classes begin with the same number, followed by a version that is higher.
}
// Everything in an application that needs its own signature, what is inside of something else first.
static void find_nested_code(const filesystem::path& directory, const filesystem::path& executable, vector<string>& result) {
	static const vector<string> bundle_extensions = {"app", "appex", "bundle", "framework", "plugin", "xpc"};
	vector<filesystem::directory_entry> entries;
	for (const filesystem::directory_entry& e : filesystem::directory_iterator(directory)) entries.push_back(e);
	sort(entries.begin(), entries.end());
	for (const filesystem::directory_entry& e : entries) {
		if (e.is_symlink() || e.path() == executable) continue;
		const u8string name = e.path().u8string();
		const string path(name.begin(), name.end());
		if (e.is_directory()) {
			find_nested_code(e.path(), executable, result);
			const string extension = toLower(Path(path).makeFile().getExtension());
			const bool has_info = filesystem::exists(e.path() / "Info.plist") || filesystem::exists(e.path() / "Contents" / "Info.plist") || filesystem::exists(e.path() / "Resources" / "Info.plist"); // A folder of the game could also be called like that.
			if (has_info && find(bundle_extensions.begin(), bundle_extensions.end(), extension) != bundle_extensions.end()) result.push_back(path);
		} else if (e.is_regular_file() && is_macho(path)) result.push_back(path);
	}
}

// Icons
using surface_ptr = unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
static surface_ptr check_surface(SDL_Surface* surface, const string& path) {
	if (!surface) throw Exception(format("unable to process the icon %s: %s", path, string(SDL_GetError())));
	return surface_ptr(surface, SDL_DestroySurface);
}
static surface_ptr load_icon(const string& path) {
	const surface_ptr loaded = check_surface(SDL_LoadSurface(path.c_str()), path);
	if (loaded->w != loaded->h || loaded->w < 1024) throw Exception(format("the icon %s has %d by %d pixels, but it must be a square of at least 1024 by 1024 pixels", path, loaded->w, loaded->h));
	return check_surface(SDL_ConvertSurface(loaded.get(), SDL_PIXELFORMAT_RGBA32), path);
}
static string big_endian(uint32_t value) { return {char(value >> 24), char(value >> 16), char(value >> 8), char(value)}; }
// Returns a .png file. Each pixel is the average of what it covers in the source, as SDL's own scaling skips pixels when it makes an image much smaller.
static string make_icon(SDL_Surface* source, int size, bool opaque) {
	string pixels;
	const int channels = opaque ? 3 : 4;
	const double scale = double(source->w) / size;
	for (int y = 0; y < size; y++) {
		pixels += '\0'; // Each row begins with the filter that it uses, here none.
		for (int x = 0; x < size; x++) {
			uint8_t target[4];
			double sum[3] = {}, alpha = 0, area = 0;
			const double left = x * scale, right = left + scale, top = y * scale, bottom = top + scale;
			for (int sy = int(top); sy < source->h && sy < bottom; sy++) {
				const double height = min(bottom, sy + 1.0) - max(top, double(sy));
				const uint8_t* pixel = (const uint8_t*)source->pixels + sy * source->pitch + int(left) * 4;
				for (int sx = int(left); sx < source->w && sx < right; sx++, pixel += 4) {
					const double weight = height * (min(right, sx + 1.0) - max(left, double(sx)));
					area += weight;
					alpha += weight * pixel[3];
					for (int c = 0; c < 3; c++) sum[c] += weight * pixel[3] * pixel[c];
				}
			}
			for (int c = 0; c < 3; c++) {
				double value = alpha > 0 ? sum[c] / alpha : 0;
				if (opaque) value = value * alpha / (255 * area) + 255 - alpha / area; // On a white background.
				target[c] = uint8_t(clamp(value + 0.5, 0.0, 255.0));
			}
			target[3] = uint8_t(clamp(alpha / area + 0.5, 0.0, 255.0));
			pixels.append((const char*)target, channels);
		}
	}
	// SDL always writes an alpha channel, which Apple refuses even if nothing is transparent.
	ostringstream compressed;
	DeflatingOutputStream deflater(compressed, DeflatingStreamBuf::STREAM_ZLIB);
	deflater.write(pixels.data(), pixels.size());
	deflater.close();
	const auto chunk = [](const string& type, const string& data) {
		Checksum checksum(Checksum::TYPE_CRC32);
		checksum.update(type + data);
		return big_endian(data.size()) + type + data + big_endian(checksum.checksum());
	};
	return "\x89PNG\r\n\x1a\n" + chunk("IHDR", big_endian(size) + big_endian(size) + string({8, char(opaque ? 2 : 6), 0, 0, 0})) + chunk("IDAT", compressed.str()) + chunk("IEND", "");
}
static string make_icns(SDL_Surface* source) {
	static const vector<pair<string, int>> types = {{"icp4", 16}, {"ic11", 32}, {"ic12", 64}, {"ic07", 128}, {"ic08", 256}, {"ic13", 256}, {"ic09", 512}, {"ic14", 512}, {"ic10", 1024}};
	string images, png;
	int png_size = 0;
	for (const auto& [type, size] : types) {
		if (size != png_size) png = make_icon(source, size, false);
		png_size = size;
		images += type + big_endian(png.size() + 8) + png;
	}
	return "icns" + big_endian(images.size() + 8) + images;
}

static vector<int> parse_version(const string& version) {
	vector<int> result;
	for (const string& part : StringTokenizer(version, ".")) {
		int number;
		if (part.empty() || part.find_first_not_of("0123456789") != string::npos || !NumberParser::tryParse(part, number)) return {};
		result.push_back(number);
	}
	if (result.empty() || result.size() > 3) return {};
	result.resize(3);
	return result;
}
static vector<string> split_list(const string& list) {
	const StringTokenizer tokens(toLower(list), " ,;\t", StringTokenizer::TOK_TRIM | StringTokenizer::TOK_IGNORE_EMPTY);
	return vector<string>(tokens.begin(), tokens.end());
}

apple_bundler::apple_bundler(Util::LayeredConfiguration& config, const string& script_directory, bool ios, function<void(const string&)> set_status) : config(config), script_directory(script_directory), ios(ios), prefix(ios ? "build.ios_" : "build.mac_"), set_status(set_status) {
	identity = config.getString(prefix + "signature_identity", "");
	rcodesign = get_path("build.rcodesign");
	if (!rcodesign.empty() && !identity.empty()) identity = get_path(prefix + "signature_identity");
	if (!ios) notary_profile = rcodesign.empty() ? config.getString("build.mac_notary_profile", "") : get_path("build.mac_notary_profile");
	else provisioning_profile = get_path("build.ios_provisioning_profile");
	tool_directory = get_path("build.apple_tools");
}
string apple_bundler::get_path(const string& option) const {
	const string path = config.getString(option, "");
	return path.empty() ? "" : Path(Path::expand(path)).makeAbsolute(Path::forDirectory(script_directory)).toString();
}
bool apple_bundler::has_tools() const {
	#ifdef __APPLE__
	return true;
	#else
	return !tool_directory.empty();
	#endif
}
// The arguments are given to the program directly, without a shell that could interpret them.
string apple_bundler::run_tool(const string& name, const vector<string>& args) const {
	string path = name, std_out, std_err;
	if (name != rcodesign) {
		path = Path(Path::forDirectory(tool_directory.empty() ? "/usr/bin" : tool_directory), name).toString();
		#ifdef _WIN32
		path += ".exe";
		#endif
	}
	if (!File(path).exists()) throw Exception(format("the tool %s doesn't exist", path));
	if (!system_command(path, args, "", std_out, std_err)) throw Exception(format("%s failed: %s", Path(path).getBaseName() + (args.empty() ? "" : " " + args[0]), trim(std_err + "\n" + std_out)));
	return std_out;
}

void apple_bundler::check(bool bundle) const {
	const auto check_file = [&](const string& option) {
		const string path = get_path(option);
		if (!path.empty() && !(File(path).exists() && File(path).isFile())) throw Exception(format("the file %s doesn't exist. It's set with the option %s", path, option));
	};
	if (bundle) {
		check_file("build.product_icon");
		check_file(prefix + "info_plist");
	}
	if (identity.empty()) {
		if (!notary_profile.empty()) throw Exception("an application must be signed before it can be notarized. Set the option build.mac_signature_identity as well, or remove build.mac_notary_profile");
		return;
	}
	const string without = format("To compile without a signature, set the option %ssignature_identity to nothing", prefix);
	if (!bundle) throw Exception(format("only an application can be signed, but %sbundle is 0. %s", prefix, without));
	if (rcodesign.empty() && !has_tools()) throw Exception(format("applications for macOS and iOS can only be signed with the tools of Apple on a Mac, or with rcodesign, whose path is set with the option build.rcodesign. %s", without));
	check_file(prefix + "signature_entitlements");
	if (!rcodesign.empty()) {
		check_file("build.rcodesign");
		check_file(prefix + "signature_identity");
		check_file("build.rcodesign_password_file");
		if (toLower(Path(identity).getExtension()) != "pem" && config.getString("build.rcodesign_password_file", "").empty()) throw Exception("rcodesign needs the password of the certificate. Write it to a file that only you can read, and set the path of this file with the option build.rcodesign_password_file");
		if (!ios) check_file("build.mac_notary_profile");
	}
	if (ios) {
		if (provisioning_profile.empty()) throw Exception(format("a signature for iOS needs a provisioning profile. Set its path with the option build.ios_provisioning_profile. %s", without));
		check_file("build.ios_provisioning_profile");
	} else if (identity == "-" && !notary_profile.empty()) throw Exception("Apple only notarizes applications that are signed with a certificate of the type Developer ID Application");
}

// The App Store only takes the icon from an asset catalog, which nothing but a tool in Xcode can make. iPhones also accept the files that are always added.
void apple_bundler::add_asset_catalog(plist_t primary_icon, const string& app, const string& icon, const string& minimum_version) const {
	TemporaryFile work;
	const string icon_set = Path(work.path()).append("Assets.xcassets/AppIcon.appiconset").toString();
	File(icon_set).createDirectories();
	const string info = "\"info\": {\"author\": \"xcode\", \"version\": 1}";
	write_file(Path(work.path()).append("Assets.xcassets/Contents.json").toString(), "{" + info + "}\n");
	write_file(icon_set + "/Contents.json", "{\"images\": [{\"filename\": \"AppIcon.png\", \"idiom\": \"universal\", \"platform\": \"ios\", \"size\": \"1024x1024\"}], " + info + "}\n");
	write_file(icon_set + "/AppIcon.png", icon);
	vector<string> args = {"actool", Path(work.path()).append("Assets.xcassets").toString(), "--compile", app, "--platform", "iphoneos", "--minimum-deployment-target", minimum_version, "--app-icon", "AppIcon", "--output-partial-info-plist", Path(work.path()).append("partial.plist").toString()};
	for (const string& device : split_list(config.getString("build.ios_devices", "iphone, ipad"))) args.insert(args.end(), {"--target-device", device});
	try {
		run_tool("xcrun", args);
		if (!File(Path(app).append("Assets.car")).exists()) throw Exception("actool didn't make a catalog");
		plist_dict_set_item(primary_icon, "CFBundleIconName", make_plist_string("AppIcon"));
	} catch (const Exception& e) {
		g_script_engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, format("The icon couldn't be stored in an asset catalog, so the App Store won't accept the application. It can still be installed on devices. This needs a complete installation of Xcode. %s", e.message()).c_str());
	}
}
void apple_bundler::add_icon(plist_t info, const string& app, const string& minimum_version) const {
	const string path = get_path("build.product_icon");
	if (path.empty()) return;
	set_status("creating icon...");
	const surface_ptr source = load_icon(path);
	if (!ios) {
		write_file(Path(app).append("Contents/Resources/AppIcon.icns").toString(), make_icns(source.get()));
		plist_dict_set_item(info, "CFBundleIconFile", make_plist_string("AppIcon"));
		return;
	}
	// Icons for iOS may not be transparent.
	static const vector<pair<string, int>> files = {{"AppIcon60x60@2x.png", 120}, {"AppIcon60x60@3x.png", 180}, {"AppIcon76x76@2x~ipad.png", 152}, {"AppIcon83.5x83.5@2x~ipad.png", 167}};
	for (const auto& [name, size] : files) write_file(Path(app).append(name).toString(), make_icon(source.get(), size, true));
	const string large = has_tools() ? make_icon(source.get(), 1024, true) : "";
	const plist_ptr primary = make_plist_dict();
	if (!large.empty()) add_asset_catalog(primary.get(), app, large, minimum_version);
	const auto add = [&](const char* key, const vector<string>& names) {
		plist_t icon = plist_copy(primary.get());
		set_plist_strings(icon, "CFBundleIconFiles", names);
		plist_t icons = plist_new_dict();
		plist_dict_set_item(icons, "CFBundlePrimaryIcon", icon);
		plist_dict_set_item(info, key, icons);
	};
	add("CFBundleIcons", {"AppIcon60x60"});
	add("CFBundleIcons~ipad", {"AppIcon60x60", "AppIcon76x76", "AppIcon83.5x83.5"});
}

void apple_bundler::write_info(plist_t info, const string& app, const macho_versions& versions) const {
	const string name = get_plist_string(plist_dict_get_item(info, "CFBundleName"));
	// The system ends a program that opens the microphone without this text, and only shows it when that happens.
	plist_dict_set_item(info, "NSMicrophoneUsageDescription", make_plist_string(config.getString("build.microphone_usage", format("%s uses the microphone to record sound.", name))));
	const string stub_minimum = versions.minimum.empty() ? g_default_ios_minimum : versions.minimum;
	const string minimum = config.getString("build.ios_minimum_version", stub_minimum);
	if (ios) {
		const vector<int> minimum_parts = parse_version(minimum);
		if (minimum_parts.empty()) throw Exception(format("build.ios_minimum_version must be a version such as 17.0, not %s", minimum));
		if (minimum_parts < parse_version(stub_minimum)) throw Exception(format("build.ios_minimum_version is %s, but NVGT needs at least iOS %s", minimum, stub_minimum));
		plist_dict_set_item(info, "MinimumOSVersion", make_plist_string(minimum));
		plist_dict_set_item(info, "UILaunchScreen", plist_new_dict()); // Without a launch screen, iOS shows the program in the size of an old phone.
		plist_dict_set_item(info, "DTPlatformName", make_plist_string("iphoneos"));
		if (!versions.sdk.empty()) {
			plist_dict_set_item(info, "DTPlatformVersion", make_plist_string(versions.sdk));
			plist_dict_set_item(info, "DTSDKName", make_plist_string("iphoneos" + versions.sdk));
			// For a program made with the SDK of iOS 27, UIRequiresFullScreen no longer prevents a new size, but only delays it until the user lets go of the window, on iPhones as well. Ignoring it there gives the program the normal behavior, for which SDL is made. See Apple's technical note TN3192.
			if (parse_version(versions.sdk) >= vector<int>{27, 0, 0}) plist_dict_set_item(info, "UIRequiresFullScreenIgnoredStartingWithVersion", make_plist_string("27"));
		}
		const string motion = config.getString("build.ios_motion_usage", "");
		if (!motion.empty()) plist_dict_set_item(info, "NSMotionUsageDescription", make_plist_string(motion));
		plist_t devices = plist_new_array();
		plist_dict_set_item(info, "UIDeviceFamily", devices);
		for (const string& device : split_list(config.getString("build.ios_devices", "iphone, ipad"))) {
			if (device != "iphone" && device != "ipad") throw Exception(format("build.ios_devices can contain iphone and ipad, but not %s", device));
			plist_array_append_item(devices, plist_new_uint(device == "iphone" ? 1 : 2));
		}
		if (!plist_array_get_size(devices)) throw Exception("build.ios_devices must contain iphone, ipad or both");
		static const vector<pair<string, string>> orientation_names = {{"portrait", "Portrait"}, {"portrait_upside_down", "PortraitUpsideDown"}, {"landscape_left", "LandscapeLeft"}, {"landscape_right", "LandscapeRight"}};
		vector<string> orientations;
		for (const string& orientation : split_list(config.getString("build.ios_orientations", "portrait, portrait_upside_down, landscape_left, landscape_right"))) {
			const auto it = find_if(orientation_names.begin(), orientation_names.end(), [&](const auto& o) { return o.first == orientation; });
			if (it == orientation_names.end()) throw Exception(format("build.ios_orientations can contain portrait, portrait_upside_down, landscape_left and landscape_right, but not %s", orientation));
			orientations.push_back("UIInterfaceOrientation" + it->second);
		}
		if (orientations.empty()) throw Exception("build.ios_orientations must contain at least one orientation");
		set_plist_strings(info, "UISupportedInterfaceOrientations", orientations);
	}
	add_icon(info, app, minimum);
	const string additions = get_path(prefix + "info_plist");
	if (!additions.empty()) {
		const plist_ptr source = parse_plist_dict(read_file(additions), additions);
		plist_dict_merge(&info, source.get());
	}
	write_plist(info, Path(app).append(ios ? "Info.plist" : "Contents/Info.plist").toString());
}

// Writes what the signature permits the program to do.
void apple_bundler::write_entitlements(const string& app, const string& path) const {
	const string custom = get_path(prefix + "signature_entitlements");
	if (!custom.empty()) {
		const string data = read_file(custom);
		parse_plist_dict(data, custom);
		write_file(path, data);
		return;
	}
	if (!ios) {
		// The same ones as those of NVGT itself.
		const plist_ptr entitlements = make_plist_dict();
		for (const char* key : {"com.apple.security.cs.allow-jit", "com.apple.security.cs.disable-executable-page-protection", "com.apple.security.device.audio-input"}) plist_dict_set_item(entitlements.get(), key, plist_new_bool(1));
		write_plist(entitlements.get(), path);
		return;
	}
	// A profile is a property list in a signed envelope, in which it's readable as it is.
	const string data = read_file(provisioning_profile);
	const size_t begin = data.find("<?xml"), end = data.find("</plist>", begin == string::npos ? 0 : begin);
	if (begin == string::npos || end == string::npos) throw Exception(format("%s isn't a provisioning profile", provisioning_profile));
	const plist_ptr profile = parse_plist_dict(data.substr(begin, end + 8 - begin), provisioning_profile);
	plist_t expiration = plist_dict_get_item(profile.get(), "ExpirationDate");
	if (expiration && plist_get_node_type(expiration) == PLIST_DATE) {
		int64_t seconds = 0;
		plist_get_unix_date_val(expiration, &seconds);
		if (seconds < time(nullptr)) throw Exception(format("the provisioning profile %s has expired. Get a new one from Apple", provisioning_profile));
	}
	plist_t entitlements = plist_dict_get_item(profile.get(), "Entitlements");
	const string app_id = entitlements && plist_get_node_type(entitlements) == PLIST_DICT ? get_plist_string(plist_dict_get_item(entitlements, "application-identifier")) : "";
	if (app_id.find('.') == string::npos) throw Exception(format("the provisioning profile %s isn't meant for iOS", provisioning_profile));
	const string team_prefix = app_id.substr(0, app_id.find('.') + 1);
	const plist_ptr info = parse_plist_dict(read_file(Path(app).append("Info.plist").toString()), "Info.plist");
	const string identifier = get_plist_string(plist_dict_get_item(info.get(), "CFBundleIdentifier"));
	const string full_id = team_prefix + identifier;
	if (app_id.back() == '*' ? !full_id.starts_with(app_id.substr(0, app_id.size() - 1)) : full_id != app_id) throw Exception(format("the provisioning profile %s is for %s, but the identifier of the application is %s. Set the option build.product_identifier", provisioning_profile, app_id.substr(team_prefix.size()), identifier));
	// Wildcards say what an application may ask for. The signature must contain what it really asks for.
	const plist_ptr result = make_plist_dict();
	plist_dict_iter it = nullptr;
	plist_dict_new_iter(entitlements, &it);
	while (true) {
		char* key_text = nullptr;
		plist_t value = nullptr;
		plist_dict_next_item(entitlements, it, &key_text, &value);
		if (!key_text) break;
		const string key = key_text;
		plist_mem_free(key_text);
		if (key == "application-identifier") plist_dict_set_item(result.get(), key.c_str(), make_plist_string(full_id));
		else if (key == "keychain-access-groups") set_plist_strings(result.get(), key.c_str(), {full_id});
		else if (get_plist_string(value).find('*') != string::npos) continue;
		else if (plist_get_node_type(value) == PLIST_ARRAY) {
			plist_t array = plist_copy(value);
			for (uint32_t i = plist_array_get_size(array); i > 0; i--) {
				if (get_plist_string(plist_array_get_item(array, i - 1)).find('*') != string::npos) plist_array_remove_item(array, i - 1);
			}
			if (plist_array_get_size(array) || !plist_array_get_size(value)) plist_dict_set_item(result.get(), key.c_str(), array);
			else plist_free(array);
		} else plist_dict_set_item(result.get(), key.c_str(), plist_copy(value));
	}
	plist_mem_free(it);
	write_plist(result.get(), path);
}
// Only programs get entitlements. The names of the options are those of Apple's codesign tool.
void apple_bundler::codesign(const string& path, const string& entitlements) const {
	vector<string> args = {"--force", "--sign", identity};
	if (ios) args.insert(args.end(), {"--timestamp=none", "--generate-entitlement-der"});
	else if (identity == "-") args.push_back("--timestamp=none"); // Without a certificate the program couldn't load its own libraries with the hardened runtime.
	else args.insert(args.end(), {"--timestamp", "--options", "runtime"});
	if (entitlements.empty()) args.push_back("--preserve-metadata=entitlements");
	else args.insert(args.end(), {"--entitlements", entitlements});
	args.push_back(path);
	run_tool("codesign", args);
}
void apple_bundler::rcodesign_sign(const string& app, const string& entitlements) const {
	const bool pem = toLower(Path(identity).getExtension()) == "pem";
	vector<string> args = {"sign", pem ? "--pem-file" : "--p12-file", identity};
	if (!pem) args.insert(args.end(), {"--p12-password-file", get_path("build.rcodesign_password_file")});
	if (ios) args.insert(args.end(), {"--timestamp-url", "none"});
	else if (!notary_profile.empty()) args.push_back("--for-notarization");
	else args.insert(args.end(), {"--code-signature-flags", "runtime"});
	args.insert(args.end(), {"--entitlements-xml-path", "@main:" + entitlements, app}); // Without a scope, the colon in a Windows path would be taken for the end of one.
	run_tool(rcodesign, args); // Also signs everything inside of the application.
}
void apple_bundler::notarize(const string& app) const {
	set_status("waiting for notarization...");
	if (!rcodesign.empty()) {
		run_tool(rcodesign, {"notary-submit", "--api-key-path", notary_profile, "--max-wait-seconds", "3600", "--staple", app});
		return;
	}
	TemporaryFile directory;
	directory.createDirectories();
	const string archive = Path(directory.path()).append("application.zip").toString();
	run_tool("ditto", {"-c", "-k", "--keepParent", app, archive});
	const string output = run_tool("xcrun", {"notarytool", "submit", archive, "--keychain-profile", notary_profile, "--wait", "--output-format", "json"});
	string id, status;
	try {
		const JSON::Object::Ptr result = JSON::Parser().parse(output).extract<JSON::Object::Ptr>();
		id = result->optValue<string>("id", "");
		status = result->optValue<string>("status", "");
	} catch (const Exception&) {} // Reported below.
	if (status != "Accepted") { // The tool doesn't treat this as an error.
		string log;
		try {
			if (!id.empty()) log = run_tool("xcrun", {"notarytool", "log", id, "--keychain-profile", notary_profile});
		} catch (const Exception& e) { log = e.message(); }
		log = trim(log.empty() ? output : log);
		throw Exception(format("Apple didn't notarize the application, the status is %s. %s", status.empty() ? string("unknown") : status, log.size() > 4000 ? log.substr(0, 4000) + "..." : log));
	}
	run_tool("xcrun", {"stapler", "staple", app});
}
void apple_bundler::sign(const string& app, const string& executable) const {
	if (identity.empty()) return;
	set_status("signing application...");
	TemporaryFile directory;
	directory.createDirectories();
	const string entitlements = Path(directory.path()).append("entitlements.plist").toString();
	write_entitlements(app, entitlements);
	if (ios) write_file(Path(app).append("embedded.mobileprovision").toString(), read_file(provisioning_profile));
	if (!rcodesign.empty()) rcodesign_sign(app, entitlements);
	else {
		run_tool("xattr", {"-cr", app}); // codesign refuses files with information from the Finder.
		vector<string> nested;
		find_nested_code(filesystem::path(u8string(app.begin(), app.end())), filesystem::path(u8string(executable.begin(), executable.end())), nested);
		for (const string& path : nested) codesign(path, "");
		codesign(app, entitlements);
		run_tool("codesign", {"--verify", "--deep", "--strict", "--verbose=2", app});
	}
	if (!notary_profile.empty()) notarize(app);
}
#endif
