/* apple_bundling.h - icons, property lists and signatures of the application bundles made for macOS and iOS
 * Nothing in here needs a Mac except the tools of Apple that make asset catalogs and signatures.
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

#pragma once
#include <functional>
#include <istream>
#include <memory>
#include <string>
#include <plist/plist.h>
#include <Poco/Util/LayeredConfiguration.h>

// Everything here throws an exception on failure.

// A property list that is freed with its last reference.
using plist_ptr = std::shared_ptr<void>;
plist_ptr make_plist_dict();
// Text from the user must go through this, because libplist writes characters that aren't allowed in XML without a complaint.
plist_t make_plist_string(const std::string& text);
void write_plist(plist_t plist, const std::string& path);

// The versions in the header of a 64 bit Mach-O program, such as 16.0. They are empty if it doesn't contain them.
struct macho_versions { std::string minimum, sdk; };
macho_versions read_macho_versions(std::istream& program);

// Paths in the configuration are relative to script_directory.
class apple_bundler {
	Poco::Util::LayeredConfiguration& config;
	const std::string script_directory;
	const bool ios;
	const std::string prefix; // Of the options for this platform.
	std::function<void(const std::string&)> set_status;
	std::string identity, notary_profile, provisioning_profile, rcodesign, tool_directory;
	std::string get_path(const std::string& option) const;
	bool has_tools() const;
	std::string run_tool(const std::string& name, const std::vector<std::string>& args) const;
	void codesign(const std::string& path, const std::string& entitlements) const;
	void rcodesign_sign(const std::string& app, const std::string& entitlements) const;
	void notarize(const std::string& app) const;
	void write_entitlements(const std::string& app, const std::string& path) const;
	void add_asset_catalog(plist_t primary_icon, const std::string& app, const std::string& icon, const std::string& minimum_version) const;
	void add_icon(plist_t info, const std::string& app, const std::string& minimum_version) const;
public:
	apple_bundler(Poco::Util::LayeredConfiguration& config, const std::string& script_directory, bool ios, std::function<void(const std::string&)> set_status);
	// Reports mistakes in the configuration that would otherwise only stop the compilation near its end.
	void check(bool bundle) const;
	// Completes Info.plist with what the configuration asks for, and writes it and the icon to the application.
	void write_info(plist_t info, const std::string& app, const macho_versions& versions) const;
	// Signs the finished application if an identity is configured. Nothing in it may be changed afterwards.
	void sign(const std::string& app, const std::string& executable) const;
};
