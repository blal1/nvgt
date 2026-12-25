/* tls.cpp - certificates and encrypted connections for the servers of NVGT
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

#ifdef _WIN32
	#define SCHANNEL_USE_BLACKLISTS // For SCH_CREDENTIALS, without which there is no TLS 1.3.
#endif
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <Poco/Base64Decoder.h>
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/FileStream.h>
#include <Poco/String.h>
#include <Poco/Timestamp.h>
#include <Poco/UnicodeConverter.h>
#include <Poco/UUIDGenerator.h>
#include <Poco/Net/Context.h>
#include <Poco/Net/NetException.h>
#include <Poco/Net/SSLException.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Net/Utility.h>
#include <Poco/Net/X509Certificate.h>
#ifdef _WIN32
	#include <Poco/Net/SecureSocketImpl.h>
	#include <ncrypt.h>
	#ifndef SCH_CRED_MEMORY_STORE_CERT
		#define SCH_CRED_MEMORY_STORE_CERT 0x00010000
	#endif
#else
	#include <poll.h>
	#include <openssl/err.h>
	#include <openssl/pem.h>
	#include <openssl/ssl.h>
	#include <openssl/x509.h>
#endif
#include "last_error.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h" // angelscript_refcounted
#include "tls.h"

using namespace std;
using namespace Poco;
using namespace Poco::Net;

// Overwrites private keys and passwords once they are no longer needed.
static void wipe(void* data, size_t size) {
	volatile char* p = (volatile char*)data;
	while (size--) *p++ = 0;
}
struct secret_string : string {
	using string::string;
	secret_string(string&& other) : string(std::move(other)) {}
	secret_string(const secret_string&) = delete;
	~secret_string() { wipe(data(), size()); }
};
struct pem_block {
	string type;
	secret_string data;
	bool encrypted_headers = false;
};

// No message contains the text it's about, as this could be a private key that was given in the wrong place.
static void load_pem(const string& source, const string& what, vector<unique_ptr<pem_block>>& blocks) {
	secret_string text;
	if (source.find("-----BEGIN ") != string::npos) text.assign(source);
	else {
		try {
			FileInputStream file(source);
			char buffer[4096];
			while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
				text.append(buffer, file.gcount());
				if (text.size() > 1024 * 1024) break;
			}
			wipe(buffer, sizeof(buffer));
		} catch (Exception&) {
			throw error_code_exception(File(source).exists() ? LAST_ERROR_ACCESS_DENIED : LAST_ERROR_NOT_FOUND, "The file of the " + what + " doesn't exist or can't be read.");
		}
	}
	size_t pos = 0;
	while ((pos = text.find("-----BEGIN ", pos)) != string::npos) {
		size_t type_end = text.find("-----", pos + 11);
		if (type_end == string::npos) break;
		auto block = make_unique<pem_block>();
		block->type = text.substr(pos + 11, type_end - pos - 11);
		size_t end = text.find("-----END " + block->type + "-----", type_end);
		if (end == string::npos) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The PEM data of the " + what + " is incomplete.");
		secret_string body(text.substr(type_end + 5, end - type_end - 5));
		block->encrypted_headers = body.find("Proc-Type:") != string::npos;
		if (!block->encrypted_headers) {
			istringstream encoded(body);
			Base64Decoder decoder(encoded);
			char c;
			block->data.reserve(body.size()); // So that growing leaves no copies behind.
			try {
				while (decoder.get(c)) block->data.push_back(c);
			} catch (Exception&) {
				block->data.clear();
			}
			if (block->data.empty()) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The PEM data of the " + what + " is damaged.");
		}
		blocks.push_back(std::move(block));
		pos = end;
	}
	if (blocks.empty()) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The " + what + " isn't in PEM format.");
}
static const pem_block* find_private_key(const vector<unique_ptr<pem_block>>& blocks) {
	for (const auto& b : blocks) {
		if (b->type.ends_with("PRIVATE KEY")) return b.get();
	}
	return nullptr;
}
[[noreturn]] static void key_unsupported() { throw error_code_exception(LAST_ERROR_INVALID_DATA, "The private key is damaged or of a kind that isn't supported. It must be an RSA key or an ECDSA key such as P-256."); }
[[noreturn]] static void key_wrong_password() { throw error_code_exception(LAST_ERROR_DECRYPTION, "The password of the private key is wrong, or the key is encrypted in a way that isn't supported."); }
[[noreturn]] static void key_mismatch() { throw invalid_argument("The private key doesn't belong to the certificate. The certificate of the server must be the first one in its file."); }

#ifdef _WIN32

static string status_text(SECURITY_STATUS status) { return Poco::Net::Utility::formatError(status); }

// Schannel works in another process and can only use private keys that are stored under a name. This stores one for the short time until Schannel has loaded it.
class temporary_key {
	NCRYPT_PROV_HANDLE _provider = 0;
	NCRYPT_KEY_HANDLE _key = 0;
	wstring _name;
	temporary_key(const temporary_key&) = delete;
public:
	temporary_key(secret_string& pkcs8, bool encrypted, const string& password) {
		UnicodeConverter::convert("NVGT TLS " + UUIDGenerator::defaultGenerator().createRandom().toString(), _name);
		wstring secret;
		UnicodeConverter::convert(password, secret);
		if (NCryptOpenStorageProvider(&_provider, MS_KEY_STORAGE_PROVIDER, 0)) throw error_code_exception(LAST_ERROR_TLS, "Windows can't open its storage for private keys.");
		NCryptBuffer buffers[2] = {
			{ULONG((_name.size() + 1) * sizeof(wchar_t)), NCRYPTBUFFER_PKCS_KEY_NAME, _name.data()},
			{ULONG((secret.size() + 1) * sizeof(wchar_t)), NCRYPTBUFFER_PKCS_SECRET, secret.data()}
		};
		NCryptBufferDesc parameters = {NCRYPTBUFFER_VERSION, encrypted ? 2ul : 1ul, buffers};
		SECURITY_STATUS status = NCryptImportKey(_provider, 0, NCRYPT_PKCS8_PRIVATE_KEY_BLOB, &parameters, &_key, (BYTE*)pkcs8.data(), (DWORD)pkcs8.size(), NCRYPT_SILENT_FLAG);
		wipe(secret.data(), secret.size() * sizeof(wchar_t));
		if (!status) return;
		_key = 0;
		NCryptFreeObject(_provider);
		if (encrypted) key_wrong_password();
		key_unsupported();
	}
	~temporary_key() {
		if (NCryptDeleteKey(_key, NCRYPT_SILENT_FLAG)) NCryptFreeObject(_key);
		NCryptFreeObject(_provider);
	}
	NCRYPT_KEY_HANDLE handle() const { return _key; }
	wchar_t* name() { return _name.data(); }
};

struct tls_certificate::credentials {
	CredHandle handle;
	HCERTSTORE store = nullptr; // In memory, with the certificate and those that lead to its authority.
	PCCERT_CONTEXT certificate = nullptr;
	DateTime get_expires() const { return Poco::Net::X509Certificate(certificate, true).expiresOn(); }
	credentials() { SecInvalidateHandle(&handle); }
	~credentials() {
		if (SecIsValidHandle(&handle)) ::FreeCredentialsHandle(&handle);
		if (certificate) CertFreeCertificateContext(certificate);
		if (store) CertCloseStore(store, 0);
	}
	void load(const vector<const string*>& certificates, const pem_block& key, const string& password) {
		store = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, nullptr);
		if (!store) throw error_code_exception(LAST_ERROR_TLS, "Can't create a certificate store in memory.");
		for (const string* c : certificates) {
			if (!CertAddEncodedCertificateToStore(store, X509_ASN_ENCODING, (const BYTE*)c->data(), (DWORD)c->size(), CERT_STORE_ADD_USE_EXISTING, certificate ? nullptr : &certificate)) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The certificate is damaged.");
		}
		secret_string pkcs8;
		if (key.type == "RSA PRIVATE KEY") {
			BYTE null_parameter[] = {5, 0};
			wrap_key(szOID_RSA_RSA, null_parameter, 2, key.data, pkcs8);
		} else if (key.type == "EC PRIVATE KEY") {
			CRYPT_ECC_PRIVATE_KEY_INFO* info = nullptr;
			DWORD size = 0;
			if (!CryptDecodeObjectEx(X509_ASN_ENCODING, X509_ECC_PRIVATE_KEY, (const BYTE*)key.data.data(), (DWORD)key.data.size(), CRYPT_DECODE_ALLOC_FLAG, nullptr, &info, &size)) key_unsupported();
			BYTE curve[64];
			DWORD curve_size = sizeof(curve);
			bool known = info->szCurveOid && CryptEncodeObjectEx(X509_ASN_ENCODING, X509_OBJECT_IDENTIFIER, &info->szCurveOid, 0, nullptr, curve, &curve_size);
			wipe(info, size);
			LocalFree(info);
			if (!known) key_unsupported();
			wrap_key(szOID_ECC_PUBLIC_KEY, curve, curve_size, key.data, pkcs8);
		} else pkcs8.assign(key.data);
		temporary_key stored(pkcs8, key.type == "ENCRYPTED PRIVATE KEY", password);
		DWORD size = 0;
		if (!CryptExportPublicKeyInfo(stored.handle(), 0, X509_ASN_ENCODING, nullptr, &size)) key_unsupported();
		vector<BYTE> public_key(size);
		if (!CryptExportPublicKeyInfo(stored.handle(), 0, X509_ASN_ENCODING, (CERT_PUBLIC_KEY_INFO*)public_key.data(), &size)) key_unsupported();
		if (!CertComparePublicKeyInfo(X509_ASN_ENCODING, (CERT_PUBLIC_KEY_INFO*)public_key.data(), &certificate->pCertInfo->SubjectPublicKeyInfo)) key_mismatch();
		CRYPT_KEY_PROV_INFO location = {};
		location.pwszContainerName = stored.name();
		location.pwszProvName = const_cast<wchar_t*>(MS_KEY_STORAGE_PROVIDER);
		location.dwFlags = CRYPT_SILENT;
		if (!CertSetCertificateContextProperty(certificate, CERT_KEY_PROV_INFO_PROP_ID, 0, &location)) throw error_code_exception(LAST_ERROR_TLS, "Windows can't use the private key.");
		SECURITY_STATUS status = acquire();
		if (status != SEC_E_OK) {
			SecInvalidateHandle(&handle);
			throw error_code_exception(LAST_ERROR_TLS, "Windows can't use the certificate: " + status_text(status));
		}
	}
private:
	static void wrap_key(const char* algorithm, BYTE* parameters, DWORD parameters_size, const string& key, secret_string& pkcs8) {
		CRYPT_PRIVATE_KEY_INFO info = {};
		info.Algorithm.pszObjId = const_cast<char*>(algorithm);
		info.Algorithm.Parameters.pbData = parameters;
		info.Algorithm.Parameters.cbData = parameters_size;
		info.PrivateKey.pbData = (BYTE*)key.data();
		info.PrivateKey.cbData = (DWORD)key.size();
		DWORD size = 0;
		if (!CryptEncodeObjectEx(X509_ASN_ENCODING, PKCS_PRIVATE_KEY_INFO, &info, 0, nullptr, nullptr, &size)) key_unsupported();
		pkcs8.resize(size);
		if (!CryptEncodeObjectEx(X509_ASN_ENCODING, PKCS_PRIVATE_KEY_INFO, &info, 0, nullptr, pkcs8.data(), &size)) key_unsupported();
		pkcs8.resize(size);
	}
	SECURITY_STATUS acquire() {
		// Without the memory store flag, clients wouldn't receive the certificates between that of the server and that of its authority. Without reconnects, no session tickets are sent, which some clients mistake for the start of a response.
		const DWORD flags = SCH_USE_STRONG_CRYPTO | SCH_CRED_MEMORY_STORE_CERT | SCH_CRED_DISABLE_RECONNECTS | SCH_CRED_NO_SYSTEM_MAPPER;
		wchar_t package[] = UNISP_NAME_W;
		TimeStamp expiry;
		TLS_PARAMETERS parameters = {};
		parameters.grbitDisabledProtocols = SP_PROT_SSL2_SERVER | SP_PROT_SSL3_SERVER | SP_PROT_TLS1_SERVER | SP_PROT_TLS1_1_SERVER;
		// Only leave ciphers with forward secrecy and authenticated encryption, as with OpenSSL. TLS 1.3 has no others anyway.
		wchar_t rsa[] = BCRYPT_RSA_ALGORITHM, aes[] = BCRYPT_AES_ALGORITHM, cbc[] = BCRYPT_CHAIN_MODE_CBC;
		auto counted = [](wchar_t* text) { return UNICODE_STRING{USHORT(wcslen(text) * sizeof(wchar_t)), USHORT((wcslen(text) + 1) * sizeof(wchar_t)), text}; };
		UNICODE_STRING cbc_mode = counted(cbc);
		CRYPTO_SETTINGS disabled[2] = {};
		disabled[0].eAlgorithmUsage = TlsParametersCngAlgUsageKeyExchange;
		disabled[0].strCngAlgId = counted(rsa);
		disabled[1].eAlgorithmUsage = TlsParametersCngAlgUsageCipher;
		disabled[1].strCngAlgId = counted(aes);
		disabled[1].cChainingModes = 1;
		disabled[1].rgstrChainingModes = &cbc_mode;
		parameters.cDisabledCrypto = 2;
		parameters.pDisabledCrypto = disabled;
		SCH_CREDENTIALS settings = {};
		settings.dwVersion = SCH_CREDENTIALS_VERSION;
		settings.cCreds = 1;
		settings.paCred = &certificate;
		settings.dwFlags = flags;
		settings.cTlsParameters = 1;
		settings.pTlsParameters = &parameters;
		SECURITY_STATUS status = ::AcquireCredentialsHandleW(nullptr, package, SECPKG_CRED_INBOUND, nullptr, &settings, nullptr, nullptr, &handle, &expiry);
		if (status != SEC_E_UNKNOWN_CREDENTIALS && status != SEC_E_UNSUPPORTED_FUNCTION) return status;
		SCHANNEL_CRED old_settings = {}; // For versions of Windows before 10 1809.
		old_settings.dwVersion = SCHANNEL_CRED_VERSION;
		old_settings.cCreds = 1;
		old_settings.paCred = &certificate;
		old_settings.grbitEnabledProtocols = SP_PROT_TLS1_2_SERVER;
		old_settings.dwFlags = flags;
		return ::AcquireCredentialsHandleW(nullptr, package, SECPKG_CRED_INBOUND, nullptr, &old_settings, nullptr, nullptr, &handle, &expiry);
	}
};

class schannel_engine : public tls_engine {
	static const DWORD FLAGS = ASC_REQ_SEQUENCE_DETECT | ASC_REQ_REPLAY_DETECT | ASC_REQ_CONFIDENTIALITY | ASC_REQ_EXTENDED_ERROR | ASC_REQ_ALLOCATE_MEMORY | ASC_REQ_STREAM;
	CredHandle& _credentials;
	CtxtHandle _context;
	SecPkgContext_StreamSizes _sizes = {};
	string _input;
	// Gives size bytes of the input to Schannel and removes those it has used.
	SECURITY_STATUS accept(size_t size, string& output) {
		SecBuffer in[2] = {{(ULONG)size, SECBUFFER_TOKEN, _input.data()}, {0, SECBUFFER_EMPTY, nullptr}};
		SecBuffer out = {0, SECBUFFER_TOKEN, nullptr};
		SecBufferDesc in_desc = {SECBUFFER_VERSION, 2, in}, out_desc = {SECBUFFER_VERSION, 1, &out};
		const bool first = !SecIsValidHandle(&_context);
		CtxtHandle created;
		SecInvalidateHandle(&created);
		ULONG attributes = 0;
		TimeStamp expiry;
		SECURITY_STATUS status = ::AcceptSecurityContext(&_credentials, first ? nullptr : &_context, &in_desc, FLAGS, 0, first ? &created : nullptr, &out_desc, &attributes, &expiry);
		if (first && SecIsValidHandle(&created) && (status == SEC_E_OK || status == SEC_I_CONTINUE_NEEDED)) _context = created;
		take_output(out, output);
		if (status != SEC_E_INCOMPLETE_MESSAGE) _input.erase(0, size - (in[1].BufferType == SECBUFFER_EXTRA ? min<size_t>(in[1].cbBuffer, size) : 0));
		return status;
	}
	static void take_output(SecBuffer& out, string& output) {
		if (!out.pvBuffer) return;
		output.append((const char*)out.pvBuffer, out.cbBuffer);
		::FreeContextBuffer(out.pvBuffer);
	}
	bool is_tls13() {
		SecPkgContext_ConnectionInfo info = {};
		return ::QueryContextAttributesW(&_context, SECPKG_ATTR_CONNECTION_INFO, &info) == SEC_E_OK && (info.dwProtocol & SP_PROT_TLS1_3_SERVER);
	}
public:
	schannel_engine(CredHandle& credentials) : _credentials(credentials) { SecInvalidateHandle(&_context); }
	~schannel_engine() {
		if (SecIsValidHandle(&_context)) ::DeleteSecurityContext(&_context);
	}
	void feed(const char* data, int size) override { _input.append(data, size); }
	bool handshake(string& output) override {
		while (!_input.empty()) {
			if (!SecIsValidHandle(&_context) && _input[0] != 22) throw SSLException("The client doesn't use TLS");
			SECURITY_STATUS status = accept(_input.size(), output);
			if (status == SEC_E_INCOMPLETE_MESSAGE) {
				if (_input.size() > 65536) throw SSLException("The TLS handshake is too long");
				return false;
			}
			if (status == SEC_E_OK) {
				status = ::QueryContextAttributesW(&_context, SECPKG_ATTR_STREAM_SIZES, &_sizes);
				if (status != SEC_E_OK) throw SSLException("TLS handshake failed", status_text(status));
				return true;
			}
			if (status != SEC_I_CONTINUE_NEEDED) throw SSLException("TLS handshake failed", status_text(status));
		}
		return false;
	}
	bool decrypt(string& data, string& output) override {
		while (!_input.empty()) {
			SecBuffer buffers[4] = {{(ULONG)_input.size(), SECBUFFER_DATA, _input.data()}, {0, SECBUFFER_EMPTY, nullptr}, {0, SECBUFFER_EMPTY, nullptr}, {0, SECBUFFER_EMPTY, nullptr}};
			SecBufferDesc desc = {SECBUFFER_VERSION, 4, buffers};
			SECURITY_STATUS status = ::DecryptMessage(&_context, &desc, 0, nullptr);
			if (status == SEC_E_INCOMPLETE_MESSAGE) break;
			if (status == SEC_I_CONTEXT_EXPIRED) return false;
			if (status != SEC_E_OK && status != SEC_I_RENEGOTIATE) throw SSLException("Can't decrypt what the client has sent", status_text(status));
			size_t extra = 0;
			for (int i = 1; i < 4; i++) {
				if (buffers[i].BufferType == SECBUFFER_DATA) data.append((const char*)buffers[i].pvBuffer, buffers[i].cbBuffer);
				else if (buffers[i].BufferType == SECBUFFER_EXTRA) extra = buffers[i].cbBuffer;
			}
			_input.erase(0, _input.size() - extra);
			if (status == SEC_E_OK) continue;
			// In TLS 1.3 this is a message such as an update of the keys, which Schannel wants to be given back alone. In older versions it's a second handshake, which nothing needs and which has a history of attacks.
			if (!is_tls13() || _input.size() < 5) throw SSLException("The client wants to renegotiate");
			size_t length = min<size_t>(_input.size(), 5 + ((unsigned char)_input[3] << 8 | (unsigned char)_input[4]));
			status = accept(length, output);
			if (status != SEC_E_OK && status != SEC_I_CONTINUE_NEEDED) throw SSLException("The TLS connection has failed", status_text(status));
		}
		return true;
	}
	void encrypt(const char* data, int size, string& output) override {
		while (size > 0) {
			const DWORD part = min<DWORD>(size, _sizes.cbMaximumMessage);
			const size_t start = output.size();
			output.resize(start + _sizes.cbHeader + part + _sizes.cbTrailer);
			char* p = output.data() + start;
			memcpy(p + _sizes.cbHeader, data, part);
			SecBuffer buffers[4] = {{_sizes.cbHeader, SECBUFFER_STREAM_HEADER, p}, {part, SECBUFFER_DATA, p + _sizes.cbHeader}, {_sizes.cbTrailer, SECBUFFER_STREAM_TRAILER, p + _sizes.cbHeader + part}, {0, SECBUFFER_EMPTY, nullptr}};
			SecBufferDesc desc = {SECBUFFER_VERSION, 4, buffers};
			SECURITY_STATUS status = ::EncryptMessage(&_context, 0, &desc, 0);
			if (status != SEC_E_OK) {
				output.resize(start); // Still holds the unencrypted data.
				throw SSLException("Can't encrypt", status_text(status));
			}
			output.resize(start + buffers[0].cbBuffer + buffers[1].cbBuffer + buffers[2].cbBuffer);
			data += part;
			size -= part;
		}
	}
	void shutdown(string& output) override {
		DWORD type = SCHANNEL_SHUTDOWN;
		SecBuffer token = {sizeof(type), SECBUFFER_TOKEN, &type}, out = {0, SECBUFFER_TOKEN, nullptr};
		SecBufferDesc token_desc = {SECBUFFER_VERSION, 1, &token}, out_desc = {SECBUFFER_VERSION, 1, &out};
		if (::ApplyControlToken(&_context, &token_desc) != SEC_E_OK) return;
		ULONG attributes = 0;
		TimeStamp expiry;
		::AcceptSecurityContext(&_credentials, &_context, nullptr, FLAGS, 0, nullptr, &out_desc, &attributes, &expiry);
		take_output(out, output);
	}
};
unique_ptr<tls_engine> tls_certificate::create_engine() { return make_unique<schannel_engine>(_credentials->handle); }

#else

struct tls_certificate::credentials {
	SSL_CTX* context = nullptr;
	DateTime get_expires() const { return Crypto::X509Certificate(SSL_CTX_get0_certificate(context), true).expiresOn(); }
	~credentials() { SSL_CTX_free(context); }
	void load(const vector<const string*>& certificates, const pem_block& key, const string& password) {
		ERR_clear_error();
		context = SSL_CTX_new(TLS_server_method());
		if (!context || !SSL_CTX_set_min_proto_version(context, TLS1_2_VERSION) || !SSL_CTX_set_cipher_list(context, "ECDHE+AESGCM:ECDHE+CHACHA20")) throw error_code_exception(LAST_ERROR_TLS, "OpenSSL can't be set up.");
		SSL_CTX_set_options(context, SSL_OP_NO_COMPRESSION | SSL_OP_NO_RENEGOTIATION | SSL_OP_NO_TICKET);
		SSL_CTX_set_session_cache_mode(context, SSL_SESS_CACHE_OFF);
		SSL_CTX_set_num_tickets(context, 0); // Some clients mistake a session ticket for the start of a response.
		bool first = true;
		for (const string* c : certificates) {
			const unsigned char* p = (const unsigned char*)c->data();
			unique_ptr<X509, decltype(&X509_free)> certificate(d2i_X509(nullptr, &p, (long)c->size()), X509_free);
			if (!certificate) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The certificate is damaged.");
			if (!(first ? SSL_CTX_use_certificate(context, certificate.get()) : SSL_CTX_add1_chain_cert(context, certificate.get()))) throw error_code_exception(LAST_ERROR_TLS, "OpenSSL doesn't accept the certificate: " + error_text());
			first = false;
		}
		unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> private_key(nullptr, EVP_PKEY_free);
		if (key.type == "ENCRYPTED PRIVATE KEY") {
			unique_ptr<BIO, decltype(&BIO_free)> bio(BIO_new_mem_buf(key.data.data(), (int)key.data.size()), BIO_free);
			private_key.reset(d2i_PKCS8PrivateKey_bio(bio.get(), nullptr, [](char* buffer, int size, int, void* password) {
				const string& text = *(const string*)password;
				if (text.size() > size) return -1;
				memcpy(buffer, text.data(), text.size());
				return (int)text.size();
			}, (void*)&password));
			if (!private_key) key_wrong_password();
		} else {
			const unsigned char* p = (const unsigned char*)key.data.data();
			private_key.reset(d2i_AutoPrivateKey(nullptr, &p, (long)key.data.size()));
			if (!private_key || EVP_PKEY_base_id(private_key.get()) != EVP_PKEY_RSA && EVP_PKEY_base_id(private_key.get()) != EVP_PKEY_EC) key_unsupported(); // Others wouldn't work on Windows.
		}
		if (!X509_check_private_key(SSL_CTX_get0_certificate(context), private_key.get())) {
			ERR_clear_error();
			key_mismatch();
		}
		if (!SSL_CTX_use_PrivateKey(context, private_key.get())) throw error_code_exception(LAST_ERROR_TLS, "OpenSSL doesn't accept the private key: " + error_text());
	}
	static string error_text() {
		const char* reason = ERR_reason_error_string(ERR_peek_last_error());
		ERR_clear_error();
		return reason ? reason : "unknown error";
	}
};

class openssl_engine : public tls_engine {
	SSL* _ssl;
	BIO* _input, *_output; // They belong to _ssl.
	void take_output(string& output) {
		char buffer[8192];
		int size;
		while ((size = BIO_read(_output, buffer, sizeof(buffer))) > 0) output.append(buffer, size);
	}
	[[noreturn]] void fail(const string& text) { throw SSLException(text, error_text()); }
	static string error_text() {
		const char* reason = ERR_reason_error_string(ERR_peek_last_error());
		ERR_clear_error();
		return reason ? reason : "unknown error";
	}
public:
	openssl_engine(SSL_CTX* context) : _ssl(SSL_new(context)), _input(BIO_new(BIO_s_mem())), _output(BIO_new(BIO_s_mem())) {
		if (!_ssl || !_input || !_output) {
			SSL_free(_ssl);
			BIO_free(_input);
			BIO_free(_output);
			throw SSLException("OpenSSL can't be set up");
		}
		SSL_set_bio(_ssl, _input, _output);
		SSL_set_accept_state(_ssl);
	}
	~openssl_engine() { SSL_free(_ssl); }
	void feed(const char* data, int size) override { BIO_write(_input, data, size); }
	bool handshake(string& output) override {
		ERR_clear_error();
		int result = SSL_do_handshake(_ssl);
		int error = SSL_get_error(_ssl, result);
		take_output(output);
		if (result == 1) return true;
		if (error != SSL_ERROR_WANT_READ) fail("TLS handshake failed");
		return false;
	}
	bool decrypt(string& data, string& output) override {
		char buffer[16384];
		for (;;) {
			ERR_clear_error();
			int size = SSL_read(_ssl, buffer, sizeof(buffer));
			int error = SSL_get_error(_ssl, size);
			take_output(output);
			if (size > 0) data.append(buffer, size);
			else if (error == SSL_ERROR_WANT_READ) return true;
			else if (error == SSL_ERROR_ZERO_RETURN) return false;
			else fail("Can't decrypt what the client has sent");
		}
	}
	void encrypt(const char* data, int size, string& output) override {
		if (size <= 0) return;
		ERR_clear_error();
		int written = SSL_write(_ssl, data, size); // Memory always takes everything.
		take_output(output);
		if (written != size) fail("Can't encrypt");
	}
	void shutdown(string& output) override {
		ERR_clear_error();
		SSL_shutdown(_ssl);
		take_output(output);
		ERR_clear_error();
	}
};
unique_ptr<tls_engine> tls_certificate::create_engine() { return make_unique<openssl_engine>(_credentials->context); }

#endif

tls_certificate::tls_certificate(const string& certificate, const string& private_key, const string& password) : _credentials(make_unique<credentials>()) {
	vector<unique_ptr<pem_block>> blocks, key_blocks;
	load_pem(certificate, "certificate", blocks);
	if (!private_key.empty()) load_pem(private_key, "private key", key_blocks);
	vector<const string*> certificates;
	for (const auto& b : blocks) {
		if (b->type == "CERTIFICATE") certificates.push_back(&b->data);
	}
	if (certificates.empty()) throw error_code_exception(LAST_ERROR_INVALID_DATA, "There is no certificate in the PEM data of the certificate.");
	const pem_block* key = find_private_key(private_key.empty() ? blocks : key_blocks);
	if (!key) throw error_code_exception(private_key.empty() ? LAST_ERROR_INVALID_ARGUMENT : LAST_ERROR_INVALID_DATA, private_key.empty() ? "There is no private key next to the certificate, and no other one was given." : "There is no private key in the PEM data of the private key.");
	if (key->encrypted_headers) throw error_code_exception(LAST_ERROR_NOT_SUPPORTED, "The private key is encrypted in an old format. Convert it with: openssl pkcs8 -topk8");
	if (key->type != "PRIVATE KEY" && key->type != "ENCRYPTED PRIVATE KEY" && key->type != "RSA PRIVATE KEY" && key->type != "EC PRIVATE KEY") key_unsupported();
	if (key->type == "ENCRYPTED PRIVATE KEY" && password.empty()) throw error_code_exception(LAST_ERROR_DECRYPTION, "The private key is encrypted, so its password is needed.");
	_credentials->load(certificates, *key, password);
	_expires = _credentials->get_expires();
}
tls_certificate::~tls_certificate() {}

tls_socket_impl::tls_socket_impl(const StreamSocket& socket, tls_certificate* certificate) : _socket(socket), _certificate(certificate, true), _engine(certificate->create_engine()) {
	reset(_socket.impl()->sockfd());
	setBlocking(true); // On Windows, a connection inherits this from the server socket.
}
tls_socket_impl::~tls_socket_impl() {
	try {
		if (initialized()) send_shutdown();
	} catch (Exception&) {}
	reset(); // Closed by _socket.
}
void tls_socket_impl::check() const {
	if (_failed) throw SSLException("The TLS connection has failed");
	if (!_ready) throw SSLException("The TLS handshake isn't complete");
}
// Reads once from the network. Returns false if nothing has arrived, which with wait only happens on a socket that doesn't block.
bool tls_socket_impl::fill(bool wait) {
	if (!wait && !SocketImpl::poll(Timespan(0), SELECT_READ)) return false;
	char buffer[16384];
	int size = SocketImpl::receiveBytes(buffer, sizeof(buffer), 0);
	if (size < 0) return false;
	if (size == 0) _ended = true;
	else {
		lock_guard<mutex> lock(_engine_mutex);
		_engine->feed(buffer, size);
	}
	return true;
}
// Lets the engine work on what has arrived.
void tls_socket_impl::advance() {
	exception_ptr error;
	{
		lock_guard<mutex> lock(_engine_mutex);
		try {
			if (!_ready && _engine->handshake(_output)) _ready = true;
			if (_ready && !_engine->decrypt(_received, _output)) _ended = true;
		} catch (Exception&) {
			_failed = true;
			error = current_exception();
		}
	}
	try {
		flush(false); // After an error, this tells the client the reason.
	} catch (Exception&) {} // If the connection is broken, the next attempt to receive finds out as well.
	if (error) rethrow_exception(error);
}
// Sends what the engine has produced. Without wait, this is left to another thread that is already sending.
void tls_socket_impl::flush(bool wait) {
	unique_lock<mutex> sending(_send_mutex, defer_lock);
	if (wait) sending.lock();
	else if (!sending.try_lock()) return;
	for (;;) {
		string data;
		{
			lock_guard<mutex> lock(_engine_mutex);
			data.swap(_output);
		}
		if (data.empty()) return;
		int sent = !wait && !SocketImpl::poll(Timespan(0), SELECT_WRITE) ? 0 : StreamSocketImpl::sendBytes(data.data(), (int)data.size(), 0);
		if (sent == (int)data.size()) continue;
		lock_guard<mutex> lock(_engine_mutex);
		_output.insert(0, data, max(sent, 0));
		return;
	}
}
// Takes in what has already arrived until there is something for the script. Errors are left for the next call that can throw them.
void tls_socket_impl::pump() {
	try {
		while (!_failed && !_ended && _received.empty() && fill(false)) advance();
	} catch (Exception&) {
		_failed = true;
	}
}
void tls_socket_impl::send_shutdown() {
	{
		lock_guard<mutex> lock(_engine_mutex);
		if (!_ready || _failed || _shutdown_sent) return;
		_shutdown_sent = true;
		_engine->shutdown(_output);
	}
	flush(false);
}
bool tls_socket_impl::handshake_step() {
	lock_guard<mutex> lock(_receive_mutex);
	while (!_ready && fill(false)) {
		if (_ended) throw ConnectionResetException("The client has gone during the TLS handshake");
		advance();
	}
	return _ready;
}
void tls_socket_impl::handshake(const Timespan& timeout, const function<bool()>& running) {
	for (Timestamp start; !handshake_step();) {
		if (!running()) throw ConnectionAbortedException();
		if (start.elapsed() >= timeout.totalMicroseconds()) throw TimeoutException("The client doesn't complete the TLS handshake");
		SocketImpl::poll(Timespan(100000), SELECT_READ);
	}
}
int tls_socket_impl::sendBytes(const void* buffer, int length, int) {
	const int part = 262144;
	const char* data = (const char*)buffer;
	const bool blocking = getBlocking();
	int sent = 0;
	do {
		check();
		if (!blocking) {
			flush(true);
			lock_guard<mutex> lock(_engine_mutex);
			if (!_output.empty()) return -1; // As with other sockets that would have to wait.
		}
		const int size = min(length - sent, part);
		{
			lock_guard<mutex> lock(_engine_mutex);
			_engine->encrypt(data + sent, size, _output);
		}
		flush(true);
		sent += size;
	} while (blocking && sent < length);
	return sent;
}
int tls_socket_impl::receiveBytes(void* buffer, int length, int flags) {
	lock_guard<mutex> lock(_receive_mutex);
	while (_received.empty()) {
		if (_ended) return 0;
		check();
		if (!fill(true)) return -1;
		if (!_ended) advance();
	}
	int size = min<int>(length, (int)_received.size());
	memcpy(buffer, _received.data(), size);
	if (!(flags & MSG_PEEK)) _received.erase(0, size);
	return size;
}
int tls_socket_impl::receiveBytes(Buffer<char>& buffer, int flags, const Timespan& timeout) {
	if (!poll(timeout, SELECT_READ)) return 0;
	int size = available();
	if (buffer.size() < size || buffer.empty()) buffer.resize(max(size, 1));
	size = receiveBytes(buffer.begin(), (int)buffer.size(), flags);
	if (size >= 0 && size < buffer.size()) buffer.resize(size);
	return size;
}
// The variants of these functions in the base class would send and receive without encryption.
int tls_socket_impl::sendBytes(const SocketBufVec&, int) { throw InvalidAccessException("Not possible on a TLS connection"); }
int tls_socket_impl::receiveBytes(SocketBufVec&, int) { throw InvalidAccessException("Not possible on a TLS connection"); }
void tls_socket_impl::sendUrgent(unsigned char) { throw InvalidAccessException("Not possible on a TLS connection"); }
streamsize tls_socket_impl::sendFile(FileInputStream&, streamoff, streamsize) { throw InvalidAccessException("Not possible on a TLS connection"); }
int tls_socket_impl::available() {
	unique_lock<mutex> lock(_receive_mutex, try_to_lock);
	if (!lock) return 0; // Another thread is waiting for data.
	pump();
	return (int)_received.size();
}
// What has arrived may be only part of a record, or nothing that is meant for the script, so the system's answer isn't enough.
bool tls_socket_impl::poll(const Timespan& timeout, int mode) {
	if (!(mode & SELECT_READ)) return SocketImpl::poll(timeout, mode);
	Timestamp start;
	Timespan remaining = timeout;
	for (;;) {
		{
			unique_lock<mutex> lock(_receive_mutex, try_to_lock);
			if (!lock) return SocketImpl::poll(remaining, mode);
			pump();
			if (!_received.empty() || _ended || _failed) return true;
		}
		if (!SocketImpl::poll(remaining, mode)) return false;
		if (mode != SELECT_READ && SocketImpl::poll(Timespan(0), mode & ~SELECT_READ)) return true;
		remaining = max<Timespan::TimeDiff>(timeout.totalMicroseconds() - start.elapsed(), 0);
	}
}
int tls_socket_impl::shutdownSend() {
	send_shutdown();
	return SocketImpl::shutdownSend();
}
int tls_socket_impl::shutdown() {
	send_shutdown();
	return SocketImpl::shutdown();
}
void tls_socket_impl::close() {
	if (!initialized()) return;
	try {
		send_shutdown();
	} catch (Exception&) {}
	reset();
	_socket.close();
}

void tls_server_socket_impl::set_certificate(tls_certificate* certificate) {
	lock_guard<mutex> lock(_certificate_mutex);
	_certificate = AutoPtr<tls_certificate>(certificate, true);
}
tls_certificate* tls_server_socket_impl::get_certificate() const {
	lock_guard<mutex> lock(_certificate_mutex);
	AutoPtr<tls_certificate> certificate = _certificate;
	return certificate.duplicate();
}
void tls_server_socket_impl::accept_new() {
	while (_finished.empty() && _pending.size() < MAX_PENDING && SocketImpl::poll(Timespan(0), SELECT_READ)) {
		SocketAddress address;
		try {
			accepted_socket socket(ServerSocketImpl::acceptConnection(address));
			AutoPtr<tls_certificate> certificate(get_certificate());
			if (certificate) _pending.push_back({tls_socket(socket, certificate), Timestamp()});
			else _finished.push_back(socket);
		} catch (ConnectionAbortedException&) {
		} catch (ConnectionResetException&) {} // The client has already gone.
	}
}
// Continues every handshake as far as is possible without waiting.
void tls_server_socket_impl::advance() {
	for (auto i = _pending.begin(); i != _pending.end();) {
		bool finished = false, failed = false;
		try {
			finished = static_cast<tls_socket_impl*>(i->socket.impl())->handshake_step();
			failed = !finished && i->start.isElapsed(TLS_HANDSHAKE_TIMEOUT);
		} catch (Exception&) {
			failed = true;
		}
		if (finished) _finished.push_back(i->socket);
		if (finished || failed) i = _pending.erase(i);
		else i++;
	}
}
bool tls_server_socket_impl::wait(const Timespan& timeout) {
	for (Timestamp start;;) {
		accept_new();
		advance();
		if (!_finished.empty()) return true;
		const Timespan::TimeDiff remaining = timeout.totalMicroseconds() - start.elapsed();
		if (remaining <= 0) return false;
		if (_pending.empty()) {
			if (!SocketImpl::poll(Timespan(remaining), SELECT_READ)) return false;
			continue;
		}
		vector<pollfd> sockets;
		if (_pending.size() < MAX_PENDING) sockets.push_back({sockfd(), POLLIN, 0});
		for (const pending& p : _pending) sockets.push_back({p.socket.impl()->sockfd(), POLLIN, 0});
		const int milliseconds = (int)min<Timespan::TimeDiff>(remaining / 1000 + 1, 100); // The timeouts of the handshakes also have to be checked.
		#ifdef _WIN32
			WSAPoll(sockets.data(), (ULONG)sockets.size(), milliseconds);
		#else
			::poll(sockets.data(), sockets.size(), milliseconds);
		#endif
	}
}
bool tls_server_socket_impl::poll(const Timespan& timeout, int mode) {
	if (!(mode & SELECT_READ)) return SocketImpl::poll(timeout, mode);
	lock_guard<mutex> lock(_accept_mutex);
	return wait(timeout);
}
bool tls_server_socket_impl::accept(const Timespan& timeout, StreamSocket& socket) {
	lock_guard<mutex> lock(_accept_mutex);
	if (!wait(timeout)) return false;
	socket = _finished.front();
	_finished.pop_front();
	return true;
}
void tls_server_socket_impl::close() {
	ServerSocketImpl::close();
	lock_guard<mutex> lock(_accept_mutex);
	_pending.clear();
	_finished.clear();
}

#ifdef _WIN32
static mutex g_trusted_mutex;
static HCERTSTORE g_trusted = nullptr; // Poco's Context::addTrustedCert isn't used, because Poco then only compares the name of the authority, which anybody can put into a certificate.
static void trust_certificate(const string& certificate) {
	lock_guard<mutex> lock(g_trusted_mutex);
	if (!g_trusted) g_trusted = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, nullptr);
	if (!CertAddEncodedCertificateToStore(g_trusted, X509_ASN_ENCODING, (const BYTE*)certificate.data(), (DWORD)certificate.size(), CERT_STORE_ADD_USE_EXISTING, nullptr)) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The certificate is damaged.");
}
bool tls_is_trusted_by_script(const void* sender, const VerificationErrorArgs& args) {
	lock_guard<mutex> lock(g_trusted_mutex);
	PCCERT_CONTEXT certificate = args.certificate().system();
	if (!g_trusted || !sender || !certificate) return false;
	wstring host;
	UnicodeConverter::convert(((const SecureSocketImpl*)sender)->getPeerHostName(), host);
	// Poco reports one error at a time and skips the remaining checks when it's ignored, so everything is checked here.
	PCCERT_CONTEXT known = CertFindCertificateInStore(g_trusted, X509_ASN_ENCODING, 0, CERT_FIND_EXISTING, certificate, nullptr);
	const bool itself = known != nullptr;
	if (known) CertFreeCertificateContext(known);
	CERT_CHAIN_ENGINE_CONFIG config = {};
	config.cbSize = sizeof(config);
	config.hExclusiveRoot = g_trusted;
	config.dwExclusiveFlags = CERT_CHAIN_EXCLUSIVE_ENABLE_CA_FLAG;
	HCERTCHAINENGINE engine = nullptr;
	if (!itself && !CertCreateCertificateChainEngine(&config, &engine)) return false;
	char server_auth[] = szOID_PKIX_KP_SERVER_AUTH;
	char* usages[] = {server_auth};
	CERT_CHAIN_PARA parameters = {};
	parameters.cbSize = sizeof(parameters);
	parameters.RequestedUsage.dwType = USAGE_MATCH_TYPE_AND;
	parameters.RequestedUsage.Usage.cUsageIdentifier = 1;
	parameters.RequestedUsage.Usage.rgpszUsageIdentifier = usages;
	PCCERT_CHAIN_CONTEXT chain = nullptr;
	bool trusted = false;
	if (CertGetCertificateChain(engine, certificate, nullptr, certificate->hCertStore, &parameters, CERT_CHAIN_CACHE_ONLY_URL_RETRIEVAL, nullptr, &chain)) {
		HTTPSPolicyCallbackData https = {};
		https.cbStruct = sizeof(https);
		https.dwAuthType = AUTHTYPE_SERVER;
		https.fdwChecks = itself ? 0x100 : 0; // SECURITY_FLAG_IGNORE_UNKNOWN_CA. Nobody but the script has to vouch for a certificate that it knows.
		https.pwszServerName = host.data();
		CERT_CHAIN_POLICY_PARA policy = {};
		policy.cbSize = sizeof(policy);
		policy.pvExtraPolicyPara = &https;
		CERT_CHAIN_POLICY_STATUS status = {};
		status.cbSize = sizeof(status);
		trusted = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) && !status.dwError;
		CertFreeCertificateChain(chain);
	}
	if (engine) CertFreeCertificateChainEngine(engine);
	return trusted;
}
#else
static void trust_certificate(const string& certificate) {
	const unsigned char* p = (const unsigned char*)certificate.data();
	unique_ptr<X509, decltype(&X509_free)> parsed(d2i_X509(nullptr, &p, (long)certificate.size()), X509_free);
	if (!parsed) throw error_code_exception(LAST_ERROR_INVALID_DATA, "The certificate is damaged.");
	X509_STORE* store = SSL_CTX_get_cert_store(SSLManager::instance().defaultClientContext()->sslContext());
	X509_STORE_set_flags(store, X509_V_FLAG_PARTIAL_CHAIN); // Also trust certificates that aren't those of an authority.
	if (!X509_STORE_add_cert(store, parsed.get())) throw error_code_exception(LAST_ERROR_TLS, "OpenSSL doesn't accept the certificate.");
}
bool tls_is_trusted_by_script(const void*, const VerificationErrorArgs&) { return false; } // OpenSSL has already considered them.
#endif
static void ssl_trust_certificate(const string& certificate) {
	vector<unique_ptr<pem_block>> blocks;
	load_pem(certificate, "certificate", blocks);
	bool found = false;
	for (const auto& b : blocks) {
		if (b->type != "CERTIFICATE") continue;
		trust_certificate(b->data);
		found = true;
	}
	if (!found) throw error_code_exception(LAST_ERROR_INVALID_DATA, "There is no certificate in the PEM data of the certificate.");
}

static tls_certificate* tls_certificate_factory(const string& certificate, const string& private_key, const string& password) { return new tls_certificate(certificate, private_key, password); }
static DateTime* tls_certificate_get_expires(const tls_certificate& certificate) { return angelscript_refcounted_factory<DateTime, const DateTime&>(certificate.get_expires()); }
void RegisterTLS(asIScriptEngine* engine) {
	engine->RegisterObjectType("tls_certificate", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("tls_certificate", asBEHAVE_FACTORY, "tls_certificate@ f(const string&in certificate, const string&in private_key = \"\", const string&in password = \"\")", asFUNCTION(tls_certificate_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("tls_certificate", asBEHAVE_ADDREF, "void f()", asMETHODPR(tls_certificate, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("tls_certificate", asBEHAVE_RELEASE, "void f()", asMETHODPR(tls_certificate, release, () const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod("tls_certificate", "datetime@ get_expires() const property", asFUNCTION(tls_certificate_get_expires), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("tls_certificate", "bool get_expired() const property", asMETHOD(tls_certificate, get_expired), asCALL_THISCALL);
	engine->RegisterGlobalFunction("void ssl_trust_certificate(const string&in certificate)", asFUNCTION(ssl_trust_certificate), asCALL_CDECL);
}
