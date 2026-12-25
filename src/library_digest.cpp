/* library_digest.cpp - the digest that identifies a shared library whether or not it has been signed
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

#include <cstdint>
#include <cstring>
#include <monocypher.h>
#include "library_digest.h"

using namespace std::string_view_literals;

namespace {
	class hasher {
		crypto_blake2b_ctx ctx;
	public:
		hasher() { crypto_blake2b_init(&ctx, 32); }
		void update(std::string_view data) { crypto_blake2b_update(&ctx, reinterpret_cast<const uint8_t*>(data.data()), data.size()); }
		void pad(uint64_t size, unsigned int alignment) { // Signing tools fill the file with zeros up to this alignment before they append a signature.
			static const char zeros[16] = {};
			if (size % alignment) update(std::string_view(zeros, alignment - size % alignment));
		}
		std::string finish() {
			std::string result(32, '\0');
			crypto_blake2b_final(&ctx, reinterpret_cast<uint8_t*>(result.data()));
			return result;
		}
	};
	// The callers check that these are within the data.
	uint32_t read_le(std::string_view data, size_t pos) {
		const unsigned char* p = reinterpret_cast<const unsigned char*>(data.data()) + pos;
		return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24;
	}
	uint32_t read_be(std::string_view data, size_t pos) {
		const unsigned char* p = reinterpret_cast<const unsigned char*>(data.data()) + pos;
		return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3];
	}
	void write_le(std::string& data, size_t pos, uint32_t value) {
		for (int i = 0; i < 4; i++) data[pos + i] = char(value >> i * 8);
	}

	// The following functions return false without having hashed anything if the data isn't in their format.
	bool digest_pe(hasher& h, std::string_view data) { // Covers the same as an Authenticode digest: everything but the checksum, the location of the signatures and the signatures themselves.
		if (data.size() < 64 || !data.starts_with("MZ")) return false;
		const uint64_t header = read_le(data, 60), optional_header = header + 24;
		if (optional_header + 2 > data.size() || data.substr(header, 4) != "PE\0\0"sv) return false;
		const std::string_view magic = data.substr(optional_header, 2);
		if (magic != "\x0b\x01" && magic != "\x0b\x02") return false;
		const uint64_t checksum = optional_header + 64, directories = optional_header + (magic == "\x0b\x02" ? 112 : 96), security = directories + 32;
		if (security + 8 > data.size() || read_le(data, directories - 4) < 5) return false;
		const uint64_t signatures = read_le(data, security), signatures_size = read_le(data, security + 4);
		uint64_t end = data.size();
		if (signatures || signatures_size) {
			// Nothing may follow the signatures, as it would not be covered.
			if (signatures % 8 || signatures < security + 8 || signatures + signatures_size > data.size() || data.size() - signatures - signatures_size >= 8) return false;
			end = signatures;
		}
		h.update("PE");
		h.update(data.substr(0, checksum));
		h.update(data.substr(checksum + 4, security - checksum - 4));
		h.update(data.substr(security + 8, end - security - 8));
		h.pad(end, 8);
		return true;
	}
	bool digest_macho(hasher& h, std::string_view data) { // A 64 bit library for one architecture.
		const size_t header_size = 32;
		if (data.size() < header_size || read_le(data, 0) != 0xfeedfacf) return false;
		const uint32_t count = read_le(data, 16), commands_size = read_le(data, 20);
		if (header_size + uint64_t(commands_size) > data.size()) return false;
		std::string commands(data.substr(0, header_size + commands_size));
		uint64_t end = data.size();
		size_t pos = header_size;
		for (uint32_t i = 0; i < count; i++) {
			if (pos + 8 > commands.size()) return false;
			const uint32_t command = read_le(commands, pos), size = read_le(commands, pos + 4);
			if (size < 8 || size > commands.size() - pos) return false;
			if (command == 0x19 && size >= 72 && std::string_view(commands).substr(pos + 8, 16) == "__LINKEDIT\0\0\0\0\0\0"sv) {
				// This segment has no code, and grows as the signature is a part of it. Clear its size in memory and in the file.
				memset(&commands[pos + 32], 0, 8);
				memset(&commands[pos + 48], 0, 8);
			} else if (command == 0x1d) { // LC_CODE_SIGNATURE
				if (size != 16 || end != data.size()) return false;
				end = read_le(commands, pos + 8);
				if (end % 16 || end < commands.size() || end > data.size()) return false;
				if (i == count - 1 && pos + size == commands.size()) { // Signing added the command in the free space after the others, which is filled with zeros.
					memset(&commands[pos], 0, size);
					write_le(commands, 16, count - 1);
					write_le(commands, 20, commands_size - size);
				} else memset(&commands[pos + 12], 0, 4);
			}
			pos += size;
		}
		h.update("Mach-O");
		h.update(commands);
		h.update(data.substr(commands.size(), end - commands.size()));
		h.pad(end, 16);
		return true;
	}
	bool digest_universal(hasher& h, std::string_view data) { // Libraries for several architectures in one file, which move when the size of a signature changes.
		if (data.size() < 8 || read_be(data, 0) != 0xcafebabe) return false;
		const uint32_t count = read_be(data, 4);
		if (count < 1 || count > 16 || 8 + count * 20 > data.size()) return false;
		std::string digests;
		for (uint32_t i = 0; i < count; i++) {
			const size_t arch = 8 + i * 20;
			const uint64_t offset = read_be(data, arch + 8), size = read_be(data, arch + 12);
			if (offset + size > data.size()) return false;
			hasher slice;
			if (!digest_macho(slice, data.substr(offset, size))) return false;
			digests += data.substr(arch, 8); // The architecture.
			digests += slice.finish();
		}
		h.update("universal");
		h.update(digests);
		return true;
	}
}

std::string library_digest(std::string_view data) {
	hasher h;
	if (!digest_pe(h, data) && !digest_macho(h, data) && !digest_universal(h, data)) {
		h.update("file");
		h.update(data);
	}
	return h.finish();
}
