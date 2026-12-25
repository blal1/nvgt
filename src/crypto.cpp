/* crypto.cpp - encryption and decryption functions code
 * Warning, the author of this code is not an expert on encryption. While the functions here will protect your data, they have by no means been battletested by a cryptography expert and/or they may not follow standards perfectly. Please feel free to report any vulnerabilities.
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

#include "crypto.h"
#include "aes.hpp"
#include "last_error.h"
#include <cstdio>
#include <string>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <rng_get_bytes.h>
#include <obfuscate.h>
#include <Poco/SHA2Engine.h>
#include "monocypher.h"

void string_pad(std::string& str, int blocksize = 16) {
	if (str.size() == 0) return;
	int remainder = 16 - (str.size() % 16);
	if (remainder == 0) remainder = 16;
	str += std::string(remainder, (char)remainder);
}
bool string_unpad(std::string& str) {
	if (str.empty()) return true;
	// Every version of string_pad wrote between 1 and 16 bytes that all contain their count, so anything else means a wrong key or damaged data.
	size_t count = (unsigned char)str.back();
	if (count < 1 || count > 16 || count > str.size() || str.compare(str.size() - count, count, std::string(count, (char)count)) != 0) {
		str.resize(0);
		return false;
	}
	str.resize(str.size() - count);
	return true;
}
std::string string_aes_encrypt(const std::string& original_text, std::string key) {
	if (original_text.empty()) return "";
	std::string text = original_text;
	Poco::SHA2Engine hash;
	hash.update(key);
	const unsigned char* key_hash = hash.digest().data();
	key.clear();
	key.shrink_to_fit();
	unsigned char iv[16];
	for (int i = 0; i < 16; i++)
		iv[i] = key_hash[i * 2] ^ (4 * i + 1);
	AES_ctx crypt;
	AES_init_ctx_iv(&crypt, key_hash, iv);
	string_pad(text);
	AES_CBC_encrypt_buffer(&crypt, (uint8_t*)&text.front(), text.size());
	memset(iv, 0, sizeof(iv));
	memset(&crypt, 0, sizeof(AES_ctx));
	return text;
}
std::string string_aes_encrypt_r(const std::string& text, std::string& key) {
	// Sorry I know this seems pointless, ran into some sort of issue with constant strings and Angelscript function registration 2 years ago when this was implemented. I probably know enough now to get rid of this redundant function but don't want to risk breaking something at the time of writing this comment, so later.
	std::string t = text;
	string_aes_encrypt(t, key);
	return t;
}
std::string string_aes_decrypt(const std::string& original_text, std::string key) {
	if (original_text.empty()) return "";
	if (original_text.size() % 16 != 0) {
		set_last_error(LAST_ERROR_DECRYPTION, "the data is damaged or isn't encrypted");
		return "";
	}
	std::string text = original_text;
	Poco::SHA2Engine hash;
	hash.update(key);
	const unsigned char* key_hash = hash.digest().data();
	unsigned char iv[16];
	for (int i = 0; i < 16; i++)
		iv[i] = key_hash[i * 2] ^ (4 * i + 1);
	key.clear();
	key.shrink_to_fit();
	AES_ctx crypt;
	AES_init_ctx_iv(&crypt, key_hash, iv);
	AES_CBC_decrypt_buffer(&crypt, (uint8_t*)&text.front(), text.size());
	memset(iv, 0, sizeof(iv));
	memset(&crypt, 0, sizeof(AES_ctx));
	if (!string_unpad(text)) set_last_error(LAST_ERROR_DECRYPTION, "the key is wrong or the data is damaged");
	return text;
}
std::string string_aes_decrypt_r(const std::string& text, std::string& key) {
	std::string t = text;
	string_aes_decrypt(t, key);
	return t;
}

// Authenticated encryption with a key derived from a password: Argon2id, then XChaCha20-Poly1305, both from Monocypher.
// Format: 8 bytes header (the last is the version), 16 bytes salt, 24 bytes nonce, 16 bytes authentication code, encrypted text. The header and the salt are authenticated too.
// The cost of the key derivation belongs to the version rather than being stored, so that modified data can't ask for gigabytes of memory. To change it, add a version and keep reading the old one.
static const char authenticated_header[] = {'N', 'V', 'G', 'T', 'E', 'N', 'C', 1};
static const size_t authenticated_salt = sizeof(authenticated_header), authenticated_nonce = authenticated_salt + 16, authenticated_mac = authenticated_nonce + 24, authenticated_text = authenticated_mac + 16;
static void derive_authenticated_key(uint8_t output[32], const std::string& key, const uint8_t* salt) {
	crypto_argon2_config config = {CRYPTO_ARGON2_ID, 19456, 2, 1}; // 19 MiB and 2 passes, the minimum that OWASP recommends.
	crypto_argon2_inputs inputs = {(const uint8_t*)key.data(), salt, (uint32_t)key.size(), 16};
	std::vector<uint64_t> work_area(size_t(config.nb_blocks) * 1024 / sizeof(uint64_t)); // Argon2 needs an alignment of 8 bytes.
	crypto_argon2(output, 32, work_area.data(), config, inputs, crypto_argon2_no_extras);
	crypto_wipe(work_area.data(), work_area.size() * sizeof(uint64_t));
}
std::string string_encrypt_authenticated(const std::string& text, const std::string& key) {
	if (key.empty()) throw std::invalid_argument("Key must not be blank.");
	std::string result(authenticated_text + text.size(), '\0');
	uint8_t* data = (uint8_t*)&result[0];
	memcpy(data, authenticated_header, sizeof(authenticated_header));
	if (rng_get_bytes(data + authenticated_salt, 16 + 24) != 16 + 24) throw std::runtime_error("Could not obtain random bytes for the encryption.");
	uint8_t derived_key[32];
	derive_authenticated_key(derived_key, key, data + authenticated_salt);
	crypto_aead_lock(data + authenticated_text, data + authenticated_mac, derived_key, data + authenticated_nonce, data, authenticated_nonce, (const uint8_t*)text.data(), text.size());
	crypto_wipe(derived_key, sizeof(derived_key));
	return result;
}
bool string_decrypt_authenticated(const std::string& encrypted, const std::string& key, std::string& text) {
	text.clear();
	if (key.empty() || encrypted.size() < authenticated_text || memcmp(encrypted.data(), authenticated_header, sizeof(authenticated_header)) != 0) {
		if (key.empty()) set_last_error(LAST_ERROR_INVALID_ARGUMENT, "the key must not be blank");
		else set_last_error(LAST_ERROR_DECRYPTION, "the data is damaged or wasn't encrypted by this function");
		return false;
	}
	const uint8_t* data = (const uint8_t*)encrypted.data();
	std::string result(encrypted.size() - authenticated_text, '\0');
	uint8_t derived_key[32];
	derive_authenticated_key(derived_key, key, data + authenticated_salt);
	bool success = crypto_aead_unlock((uint8_t*)&result[0], data + authenticated_mac, derived_key, data + authenticated_nonce, data, authenticated_nonce, data + authenticated_text, result.size()) == 0;
	crypto_wipe(derived_key, sizeof(derived_key));
	if (success) text = std::move(result);
	else set_last_error(LAST_ERROR_DECRYPTION, "the key is wrong or the data is damaged");
	return success;
}

// Ed25519 as in RFC 8032, which is EdDSA with SHA-512. crypto_eddsa_sign from Monocypher uses Blake2b instead and isn't compatible with other software, so these are built from its parts.
static void ed25519_hash(uint8_t output[64], const uint8_t* a, size_t a_size, const uint8_t* b, size_t b_size, const std::string& message) {
	Poco::SHA2Engine512 hash;
	if (a_size > 0) hash.update(a, a_size);
	if (b_size > 0) hash.update(b, b_size);
	if (!message.empty()) hash.update(message.data(), message.size());
	const Poco::DigestEngine::Digest& digest = hash.digest();
	memcpy(output, digest.data(), 64);
}
static void ed25519_expand_key(uint8_t scalar_and_prefix[64], const std::string& private_key) {
	if (private_key.size() != 32) throw std::invalid_argument("An Ed25519 private key has 32 bytes.");
	ed25519_hash(scalar_and_prefix, (const uint8_t*)private_key.data(), 32, nullptr, 0, "");
	crypto_eddsa_trim_scalar(scalar_and_prefix, scalar_and_prefix);
}
std::string ed25519_generate_private_key() {
	std::string result(32, '\0');
	if (rng_get_bytes((uint8_t*)&result[0], 32) != 32) throw std::runtime_error("Could not obtain random bytes for the key.");
	return result;
}
std::string ed25519_get_public_key(const std::string& private_key) {
	uint8_t expanded[64];
	ed25519_expand_key(expanded, private_key);
	std::string result(32, '\0');
	crypto_eddsa_scalarbase((uint8_t*)&result[0], expanded);
	crypto_wipe(expanded, sizeof(expanded));
	return result;
}
std::string ed25519_sign(const std::string& message, const std::string& private_key) {
	uint8_t expanded[64], hash[64], nonce[32], h_ram[32], public_key[32];
	ed25519_expand_key(expanded, private_key);
	crypto_eddsa_scalarbase(public_key, expanded); // Computed rather than accepted as an argument, as signing with a public key that doesn't match reveals the private one.
	std::string signature(64, '\0');
	uint8_t* output = (uint8_t*)&signature[0];
	ed25519_hash(hash, expanded + 32, 32, nullptr, 0, message);
	crypto_eddsa_reduce(nonce, hash);
	crypto_eddsa_scalarbase(output, nonce);
	ed25519_hash(hash, output, 32, public_key, 32, message);
	crypto_eddsa_reduce(h_ram, hash);
	crypto_eddsa_mul_add(output + 32, h_ram, expanded, nonce);
	crypto_wipe(expanded, sizeof(expanded));
	crypto_wipe(hash, sizeof(hash));
	crypto_wipe(nonce, sizeof(nonce));
	return signature;
}
bool ed25519_verify(const std::string& message, const std::string& signature, const std::string& public_key) {
	if (signature.size() != 64 || public_key.size() != 32) return false;
	uint8_t hash[64], h_ram[32];
	ed25519_hash(hash, (const uint8_t*)signature.data(), 32, (const uint8_t*)public_key.data(), 32, message);
	crypto_eddsa_reduce(h_ram, hash);
	return crypto_eddsa_check_equation((const uint8_t*)signature.data(), (const uint8_t*)public_key.data(), h_ram) == 0;
}

// Argon2id for passwords. Monocypher computes lanes one after the other, so more than one only serves to verify hashes made by other software. The limits also protect a server from a stored hash that was modified to ask for all of its memory.
static const uint32_t argon2_max_memory = 1024 * 1024, argon2_max_passes = 1000;
static void argon2id(uint8_t* output, uint32_t output_size, const std::string& password, const std::string& salt, uint32_t memory, uint32_t passes, uint32_t lanes = 1) {
	crypto_argon2_config config = {CRYPTO_ARGON2_ID, memory, passes, lanes};
	crypto_argon2_inputs inputs = {(const uint8_t*)password.data(), (const uint8_t*)salt.data(), (uint32_t)password.size(), (uint32_t)salt.size()};
	std::vector<uint64_t> work_area(size_t(memory) * 1024 / sizeof(uint64_t)); // Argon2 needs an alignment of 8 bytes.
	crypto_argon2(output, output_size, work_area.data(), config, inputs, crypto_argon2_no_extras);
	crypto_wipe(work_area.data(), work_area.size() * sizeof(uint64_t));
}
static void argon2_check_cost(uint32_t memory, uint32_t passes) {
	if (memory < 8 || memory > argon2_max_memory) throw std::invalid_argument("The memory must be between 8 and 1048576 KiB.");
	if (passes < 1 || passes > argon2_max_passes) throw std::invalid_argument("The number of passes must be between 1 and 1000.");
}
std::string password_derive_key(const std::string& password, const std::string& salt, uint32_t length, uint32_t memory, uint32_t passes) {
	argon2_check_cost(memory, passes);
	if (salt.size() < 8) throw std::invalid_argument("The salt must have at least 8 bytes.");
	if (length < 4 || length > 1024) throw std::invalid_argument("The length must be between 4 and 1024.");
	std::string result(length, '\0');
	argon2id((uint8_t*)&result[0], length, password, salt, memory, passes);
	return result;
}
// The standard text form of Argon2 uses base64 without padding.
static const char base64_digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static std::string base64_encode_unpadded(const uint8_t* data, size_t size) {
	std::string result;
	uint32_t bits = 0;
	int count = 0;
	for (size_t i = 0; i < size; i++) {
		bits = (bits << 8 | data[i]) & 0xffff;
		for (count += 8; count >= 6; count -= 6) result += base64_digits[bits >> (count - 6) & 63];
	}
	if (count > 0) result += base64_digits[bits << (6 - count) & 63];
	return result;
}
static bool base64_decode_unpadded(const std::string& text, std::string& result) {
	result.clear();
	uint32_t bits = 0;
	int count = 0;
	for (char c : text) {
		const char* digit = c ? strchr(base64_digits, c) : nullptr;
		if (!digit) return false;
		bits = (bits << 6 | uint32_t(digit - base64_digits)) & 0xffff;
		count += 6;
		if (count >= 8) {
			count -= 8;
			result += char(bits >> count & 255);
		}
	}
	return count < 6 && (bits & ((1u << count) - 1)) == 0;
}
std::string password_hash(const std::string& password, uint32_t memory, uint32_t passes) {
	argon2_check_cost(memory, passes);
	std::string salt(16, '\0');
	if (rng_get_bytes((uint8_t*)&salt[0], 16) != 16) throw std::runtime_error("Could not obtain random bytes for the salt.");
	uint8_t hash[32];
	argon2id(hash, sizeof(hash), password, salt, memory, passes);
	return "$argon2id$v=19$m=" + std::to_string(memory) + ",t=" + std::to_string(passes) + ",p=1$" + base64_encode_unpadded((const uint8_t*)salt.data(), salt.size()) + "$" + base64_encode_unpadded(hash, sizeof(hash));
}
bool password_verify(const std::string& password, const std::string& hash) {
	unsigned int memory = 0, passes = 0, lanes = 0;
	int position = 0;
	if (hash.size() > 512 || sscanf(hash.c_str(), "$argon2id$v=19$m=%7u,t=%4u,p=%2u$%n", &memory, &passes, &lanes, &position) != 3 || position == 0) return false;
	if (lanes < 1 || lanes > 64 || memory < 8 * lanes || memory > argon2_max_memory || passes < 1 || passes > argon2_max_passes) return false;
	size_t separator = hash.find('$', position);
	if (separator == std::string::npos) return false;
	std::string salt, expected;
	if (!base64_decode_unpadded(hash.substr(position, separator - position), salt) || !base64_decode_unpadded(hash.substr(separator + 1), expected)) return false;
	if (salt.size() < 8 || expected.size() != 32) return false;
	uint8_t actual[32];
	argon2id(actual, sizeof(actual), password, salt, memory, passes, lanes);
	return crypto_verify32(actual, (const uint8_t*)expected.data()) == 0;
}

std::string random_bytes(uint32_t len) {
	if (len < 1) return "";
	std::string ret(len, '\0');
	if (rng_get_bytes((unsigned char *)&ret[0], len) != len) {
		set_last_error(LAST_ERROR_UNKNOWN, "the system gave no random bytes");
		return "";
	}
	return ret;
}

// Caturria's Monocypher chacha20 asset encrypting iostream implementation
static const int32_t chacha_iostream_magic = 0xAceFaded; // We prepend this to the first block of plaintext before encrypting to help identify the resource as a NVGT encrypted asset.
static const int nonce_length = 24;
chacha_ostreambuf::chacha_ostreambuf(std::ostream &sink, const std::string &key, const std::string &nonce)
	: BasicBufferedStreamBuf(64, std::ios_base::out) {

	if (key.empty())
		throw std::invalid_argument("Key must not be blank.");
	if (nonce.length() != nonce_length)
		throw std::invalid_argument("Incorrect nonce length.");
	// Blake2b is fast and thus not appropriate for passwords, but a game may load thousands of assets in seconds. Where a password is used, the caller passes a key derived from it with Argon2id, as pack::create does.
	crypto_blake2b(this->key, 32, (uint8_t *)key.data(), key.size());
	memcpy(this->nonce, nonce.data(), 24);
	keystream_pos = 0;
	// Put the nonce directly into the sink in cleartext.
	sink.write((const char *)this->nonce, nonce_length);
	sink_offset = sink.tellp();
	if (sink_offset < nonce_length) sink_offset = nonce_length; // The sink can't tell its position.
	// Encrypt the magic asset identifier:
	sputn((const char *)&chacha_iostream_magic, sizeof(chacha_iostream_magic));

	counter = 0;
	this->sink = &sink;
	owns_sink = false;
}
chacha_ostreambuf::~chacha_ostreambuf() {

	// Should explicitly destroy the contents of the internal buffers.
	crypto_wipe((void *)key, 32);
	crypto_wipe((void *)nonce, nonce_length);
	crypto_wipe((void *)keystream, 64);
	if (owns_sink)
		delete sink;
}
void chacha_ostreambuf::own_sink(bool owns) {
	this->owns_sink = owns;
}
std::streamsize chacha_ostreambuf::writeToDevice(const char *buffer, std::streamsize length) {
	for (std::streamsize i = 0; i < length; i++) {
		if (keystream_pos == 0) {
			if (length - i >= 64) {
				counter = crypto_chacha20_x(work + i, (const uint8_t *)buffer + i, 64, key, nonce, counter);
				i += 63;
				continue;
			}
			uint8_t zeros[64] = {0};
			counter = crypto_chacha20_x(keystream, zeros, 64, key, nonce, counter);
		}
		work[i] = (uint8_t)buffer[i] ^ keystream[keystream_pos];
		keystream_pos = (keystream_pos + 1) % 64;
	}
	sink->write((const char *)work, length);
	// Q: what am I expected to return here? The Poco docs don't say. A: count of bytes written... but why is the return type shorter than the length argument?
	return (int)length;
}
std::streampos chacha_ostreambuf::seekoff(std::streamoff off, std::ios_base::seekdir dir, std::ios_base::openmode which) {
	// Support 0 cur to enable tellp().
	if (dir == std::ios_base::cur && off == 0)

		return sink->tellp() + std::streampos(in_avail() - sink_offset);
	if (dir == std::ios_base::beg && off == 0)
		return seekpos(0);
	return -1;
}
std::streampos chacha_ostreambuf::seekpos(std::streampos pos, std::ios_base::openmode which) {
	// Only support returning to 0.
	if (pos != 0)
		return -1;
	this->sync();
	// Seek the sink back to just after the nonce:
	sink->seekp(sink_offset);
	// Now rewrite the magic and reset the counter.
	counter = 0;
	keystream_pos = 0;
	sputn((const char *)&chacha_iostream_magic, sizeof(chacha_iostream_magic));
	return 0;
}

chacha_istreambuf::chacha_istreambuf(std::istream &source, const std::string &key)
	: BasicBufferedStreamBuf(8192 + 4, std::ios_base::in) {

	// Note: we've added four extra bytes of buffer because Poco appears to always request four bytes fewer than what the buffer capacity is, and the source material can only be read in 64-byte blocks.
	if (key.empty())
		throw std::invalid_argument("Key cannot be blank.");

	// Blake2b is fast and thus not appropriate for passwords, but a game may load thousands of assets in seconds. Where a password is used, the caller passes a key derived from it with Argon2id, as pack::create does.
	crypto_blake2b(this->key, 32, (uint8_t *)key.data(), key.size());

	// Consume the nonce directly from the source.
	source.read((char *)nonce, 24);
	if (source.gcount() != 24)
		throw error_code_exception(LAST_ERROR_DECRYPTION, "Unexpected error or end of stream during initialization.");

	// The source is now positioned at the start of the payload. Capture this offset and use it later to calculate seek positions.
	source_offset = source.tellg();
	this->source = &source;
	counter = 0;
	// First four bytes should be the magic asset identifier.
	int32_t magic;
	sgetn((char *)&magic, 4);
	if (magic != chacha_iostream_magic) {
		this->source = NULL; // Disown.
		throw error_code_exception(LAST_ERROR_DECRYPTION, "This is not a valid asset stream.");
	}
	owns_source = false;
}
chacha_istreambuf::~chacha_istreambuf() {

	crypto_wipe(work, 64);
	crypto_wipe(key, 32);
	crypto_wipe(nonce, 24);

	if (owns_source)
		delete source;
}
void chacha_istreambuf::own_source(bool owns) {
	owns_source = owns;
}
std::streamsize chacha_istreambuf::readFromDevice(char *buffer, std::streamsize length) {

	if (length % 64 != 0) {
		return -1; // Shouldn't happen, but cross this bridge if we get there (this is better than outputting garbage).
	}
	// Sanity check: we must either be 64-byte aligned or EOF. Also our counter must be in sync with our position in the stream.
	std::streampos true_pos = source->tellg() - source_offset;
	if (true_pos % 64 != 0 || true_pos / 64 != counter)
		return -1;
	source->read((char *)buffer, length);
	length = source->gcount();
	if (length == 0) {
		return -1; // EOF.
	}
	counter = crypto_chacha20_x((uint8_t *)buffer, (const uint8_t *)buffer, length, key, nonce, counter);
	return (int)length;
}
std::streampos chacha_istreambuf::seekoff(std::streamoff off, std::ios_base::seekdir dir, std::ios_base::openmode which) {
	// Ignore 0 cur... Istream makes this call to find out where it is in the stream.
	if (off == 0 && dir == std::ios_base::cur) {
		source->clear();
		return (uint64_t)source->tellg() - source_offset - 4 - in_avail();
	}
	// Commenting this heavily because this genuinely is no picnic.
	// First, we need to clear any failure state that the underlying stream might have:
	source->clear();
	// Deal only with the end direction; beg and cur can be mapped to a regular seekpos call.
	if (dir == std::ios_base::beg)
		return seekpos(off);
	else if (dir == std::ios_base::cur) {
		// Current position in source, plus distance we want to jump, minus position in source where we started, minus size of asset header, minus number of bytes we've prepared but haven't delivered to the caller yet.
		return seekpos((uint64_t)source->tellg() + off - source_offset - 4 - in_avail());
	}
	// If we're here it means the caller has requested to seek to an offset from the end of the stream.
	// Now we naively seek the source to our target byte, because we want to convert our offset and direction into an absolute position.
	source->seekg(off, dir);
	// If the seek failed for any reason, the source will be in a failure state, in which case we want to enter a failure state ourselves.
	if (!source->good())
		return -1;
	// Now just defer to seekpos. Don't forget about the pre-stream source data and asset header here.
	return seekpos((uint64_t)source->tellg() - source_offset - 4);
}
std::streampos chacha_istreambuf::seekpos(std::streampos pos, std::ios_base::openmode which) {

	// Commenting this heavily because this genuinely is no picnic.
	// First, we need to clear any failure state that the underlying stream might have:
	source->clear();
	/*
	We now know exactly where the caller hopes to seek to.
	But ChaCha works on 64 - byte blocks, and we can't start decrypting in the middle of one.
	We also have to tell ChaCha which block number we're going back to or it won't decrypt our data correctly.
	Finally, we need to take the asset header (four bytes) into account.
	*/
	pos += 4;
	counter = (uint64_t)pos / 64;
	// Final seek to the target block boundary. Don't forget about the arbitrary source offset that needs to be taken into account as well (at least the 24-byte nonce, and maybe even another sum of arbitrary data that could have come before the start of our stream).
	source->seekg(counter * 64 + source_offset);

	if (!source->good())
		return -1;
	// Now we're at the closest byte that we can seek to. Empty the buffer of stale data:
	this->setg(NULL, NULL, NULL);
	// Then fill it up again with fresh data:
	if (underflow() == std::char_traits<char>::eof())
		return -1;
	// Finally, throw away however many bytes stand between the start of the block we just selected and the byte that was actually requested by the caller.
	int skip = (int)((uint64_t)pos % 64);
	if (skip > egptr() - gptr())
		return -1;
	gbump(skip);
	return counter * 64; // Block offset. Istream will consider its internal buffers when reporting the true position to the caller.
}

chacha_istream::chacha_istream(std::istream &source, const std::string &key)
	: buf(source, key),
	  basic_istream(&buf)

{
}
chacha_istream::~chacha_istream() {
	// delete rdbuf();
}
std::istream &chacha_istream::own_source(bool owns) {
	chacha_istreambuf *buf = static_cast<chacha_istreambuf *>(rdbuf());
	if (buf != nullptr)
		buf->own_source(owns);
	return *this;
}
std::string chacha_ostream::generate_nonce() {
	unsigned char nonce[24];
	unsigned long result = rng_get_bytes(nonce, 24);
	if (result != 24)
		throw new std::runtime_error("Could not obtain required number of bytes for nonce.");
	return std::string((const char *)nonce, 24);
}
chacha_ostream::chacha_ostream(std::ostream &sink, const std::string &key, const std::string &nonce)
	: basic_ostream(new chacha_ostreambuf(sink, key, nonce)) {
}
chacha_ostream::chacha_ostream(std::ostream &sink, const std::string &key)
	: basic_ostream(new chacha_ostreambuf(sink, key, generate_nonce())) {
}
chacha_ostream::~chacha_ostream() {
	flush();
	delete rdbuf();
}
std::ostream &chacha_ostream::own_sink(bool owns) {
	chacha_ostreambuf *buf = static_cast<chacha_ostreambuf *>(rdbuf());
	if (buf != nullptr)
		buf->own_sink(owns);
	return *this;
}


void RegisterScriptCrypto(asIScriptEngine* engine) {
	engine->RegisterGlobalFunction(_O("string string_aes_encrypt(const string&in plaintext, string key)"), asFUNCTION(string_aes_encrypt), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string string_aes_decrypt(const string&in ciphertext, string key)"), asFUNCTION(string_aes_decrypt), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string string_encrypt_authenticated(const string&in plaintext, const string&in key)"), asFUNCTION(string_encrypt_authenticated), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool string_decrypt_authenticated(const string&in ciphertext, const string&in key, string&out plaintext)"), asFUNCTION(string_decrypt_authenticated), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string ed25519_generate_private_key()"), asFUNCTION(ed25519_generate_private_key), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string ed25519_get_public_key(const string&in private_key)"), asFUNCTION(ed25519_get_public_key), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string ed25519_sign(const string&in message, const string&in private_key)"), asFUNCTION(ed25519_sign), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool ed25519_verify(const string&in message, const string&in signature, const string&in public_key)"), asFUNCTION(ed25519_verify), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string password_hash(const string&in password, uint memory = 19456, uint passes = 2)"), asFUNCTION(password_hash), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool password_verify(const string&in password, const string&in hash)"), asFUNCTION(password_verify), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string password_derive_key(const string&in password, const string&in salt, uint length = 32, uint memory = 19456, uint passes = 2)"), asFUNCTION(password_derive_key), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string random_bytes(uint count)"), asFUNCTION(random_bytes), asCALL_CDECL);
}
