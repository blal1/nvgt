/* internet.cpp - libcurl wrapper plugin code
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

#include <sstream>
#include <cerrno>
#include <cstring>
#ifdef __ANDROID__
	#include <filesystem>
	#include <fstream>
#elif defined(__linux__)
	#include <unistd.h>
#endif
#include "internet.h"
#ifndef NVGT_PLUGIN_STATIC
	#define THREAD_IMPLEMENTATION
#endif
#include <thread.h>

static asIScriptEngine* g_script_engine = nullptr;

// Everything that ends a request without a complete response. A response such as 404 isn't an error.
static int code_from_curl(CURLcode result) {
	switch (result) {
		case CURLE_UNSUPPORTED_PROTOCOL: case CURLE_NOT_BUILT_IN: case CURLE_UNKNOWN_OPTION: return LAST_ERROR_NOT_SUPPORTED;
		case CURLE_URL_MALFORMAT: case CURLE_BAD_FUNCTION_ARGUMENT: return LAST_ERROR_INVALID_ARGUMENT;
		case CURLE_COULDNT_RESOLVE_PROXY: case CURLE_COULDNT_RESOLVE_HOST: case CURLE_FTP_CANT_GET_HOST: return LAST_ERROR_HOST_NOT_FOUND;
		case CURLE_COULDNT_CONNECT: case CURLE_INTERFACE_FAILED: case CURLE_PROXY: case CURLE_QUIC_CONNECT_ERROR: return LAST_ERROR_CONNECTION_FAILED;
		case CURLE_PARTIAL_FILE: case CURLE_GOT_NOTHING: case CURLE_SEND_ERROR: case CURLE_RECV_ERROR: return LAST_ERROR_CONNECTION_LOST;
		case CURLE_OPERATION_TIMEDOUT: case CURLE_FTP_ACCEPT_TIMEOUT: return LAST_ERROR_TIMEOUT;
		case CURLE_SSL_CONNECT_ERROR: case CURLE_SSL_CERTPROBLEM: case CURLE_SSL_CIPHER: case CURLE_PEER_FAILED_VERIFICATION: case CURLE_USE_SSL_FAILED: case CURLE_SSL_ENGINE_NOTFOUND: case CURLE_SSL_ENGINE_SETFAILED: case CURLE_SSL_ENGINE_INITFAILED: case CURLE_SSL_CACERT_BADFILE: case CURLE_SSL_SHUTDOWN_FAILED: case CURLE_SSL_CRL_BADFILE: case CURLE_SSL_ISSUER_ERROR: case CURLE_SSL_PINNEDPUBKEYNOTMATCH: case CURLE_SSL_INVALIDCERTSTATUS: case CURLE_SSL_CLIENTCERT: return LAST_ERROR_TLS;
		case CURLE_REMOTE_ACCESS_DENIED: case CURLE_LOGIN_DENIED: case CURLE_AUTH_ERROR: case CURLE_TFTP_PERM: return LAST_ERROR_ACCESS_DENIED;
		case CURLE_REMOTE_FILE_NOT_FOUND: case CURLE_TFTP_NOTFOUND: return LAST_ERROR_NOT_FOUND;
		case CURLE_REMOTE_FILE_EXISTS: return LAST_ERROR_ALREADY_EXISTS;
		case CURLE_REMOTE_DISK_FULL: return LAST_ERROR_DISK_FULL;
		case CURLE_WRITE_ERROR: return LAST_ERROR_WRITE;
		case CURLE_READ_ERROR: case CURLE_FILE_COULDNT_READ_FILE: return LAST_ERROR_READ;
		case CURLE_OUT_OF_MEMORY: return LAST_ERROR_OUT_OF_MEMORY;
		case CURLE_ABORTED_BY_CALLBACK: return LAST_ERROR_CANCELED;
		case CURLE_WEIRD_SERVER_REPLY: case CURLE_BAD_CONTENT_ENCODING: return LAST_ERROR_INVALID_DATA;
		default: return LAST_ERROR_NETWORK;
	}
}
// Keeps the reason why the downloaded file can't be written, as curl only knows that it can't.
static void file_failed(internet_request* req) {
	const int error = errno;
	switch (error) {
		case ENOENT: req->error_code = LAST_ERROR_NOT_FOUND; break;
		case EACCES: case EPERM: case EROFS: req->error_code = LAST_ERROR_ACCESS_DENIED; break;
		case EINVAL: case EISDIR: case ENOTDIR: case ENAMETOOLONG: req->error_code = LAST_ERROR_INVALID_PATH; break;
		case ENOSPC: req->error_code = LAST_ERROR_DISK_FULL; break;
		default: req->error_code = LAST_ERROR_WRITE;
	}
	req->error_text = req->path + ": " + (error ? strerror(error) : "the file can't be written");
}

std::string url_encode(const std::string& url) {
	std::stringstream r;
	for (int i = 0; i < url.size(); i++) {
		if (isalnum((unsigned char)url[i]) || url[i] == '-' || url[i] == '.' || url[i] == '_' || url[i] == '~')
			r << url[i];
		else if (url[i] == ' ')
			r << "+";
		else {
			char tmp[4];
			snprintf(tmp, 4, "%%%02X", (unsigned char)url[i]);
			r << tmp;
		}
	}
	return r.str();
}
std::string url_decode(const std::string& url) {
	std::stringstream r;
	for (int i = 0; i < url.size(); i++) {
		if (url[i] == '+') r << " ";
		else if (url[i] == '%' && i + 2 < url.size()) {
			char ch = strtol(url.substr(i + 1, 2).c_str(), NULL, 16);
			r << ch;
			i += 2;
		} else r << url[i];
	}
	return r.str();
}


int internet_request_curl_debug(CURL* handle, curl_infotype type, char* data, size_t size, std::string* filename) {
	FILE* f = fopen(filename->c_str(), "ab");
	if (!f) return 0;
	fwrite(data, 1, size, f);
	fputs("\r\n", f);
	fclose(f);
	return 0;
}
size_t internet_request_curl_progress(internet_request* req, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
	if (req->abort_request) return 1;
	if (dlnow == 0x150 || dltotal == 0x150) return 0;
	req->bytes_downloaded = (double)dlnow;
	req->download_size = (double)dltotal;
	req->download_percent = (req->bytes_downloaded / req->download_size) * 100.0;
	req->bytes_uploaded = (double)ulnow;
	req->upload_size = (double)ultotal;
	req->download_percent = (req->bytes_downloaded / req->download_size) * 100.0;
	return 0;
}
size_t internet_request_curl_write(void* ptr, size_t size, size_t nmemb, std::string* data) {
	data->append((char*) ptr, size * nmemb);
	return size * nmemb;
}
size_t internet_request_curl_fwrite(void* ptr, size_t size, size_t nmemb, internet_request* req) {
	if (!req)
		return 0;
	if (!req->download_stream) {
		if (req->path == "") {
			req->response_body.append((char*) ptr, size * nmemb);
			return size * nmemb;
		}
		errno = 0;
		req->download_stream = fopen(req->path.c_str(), "wb");
		if (!req->download_stream) {
			file_failed(req);
			return 0;
		}
	}
	errno = 0;
	size_t res = fwrite(ptr, size, nmemb, req->download_stream);
	if (fflush(req->download_stream) != 0 || res != nmemb) {
		file_failed(req);
		return 0;
	}
	return res;
}
size_t internet_request_curl_read(void* ptr, size_t isize, size_t nmemb, internet_request* req) {
	if (!req)
		return 0;
	size_t size = isize * nmemb;
	if (req->payload_cursor + size >= req->payload.size())
		size = req->payload.size() - req->payload_cursor;
	memcpy(ptr, &(req->payload[req->payload_cursor]), size);
	req->payload_cursor += size;
	return size;
}
// Verification is on by default in curl, this only makes sure that it finds the system's trusted certificates. On Windows that is Schannel's certificate store, on Apple systems SecTrust.
static void set_trusted_certificates(CURL* curl) {
	#ifdef _WIN32
	curl_easy_setopt(curl, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_REVOKE_BEST_EFFORT); // Still rejects revoked certificates, but not those whose revocation list can't be reached.
	#elif defined(__ANDROID__)
	// OpenSSL can't look certificates up in Android's folder because the file names use an older hash, so hand it all of them.
	static const std::string certificates = []() {
		std::stringstream all;
		for (const char* path : {"/apex/com.android.conscrypt/cacerts", "/system/etc/security/cacerts"}) {
			std::error_code error;
			for (std::filesystem::directory_iterator it(path, error), end; !error && it != end; it.increment(error)) {
				std::ifstream f(it->path(), std::ios::binary);
				if (f.peek() != EOF) all << f.rdbuf() << "\n";
			}
			if (all.tellp() > 0) break;
		}
		return all.str();
	}();
	curl_blob blob = {(void*)certificates.data(), certificates.size(), CURL_BLOB_NOCOPY};
	if (!certificates.empty()) curl_easy_setopt(curl, CURLOPT_CAINFO_BLOB, &blob);
	#elif defined(__linux__)
	// Curl remembers where the computer that built it keeps this file, but distributions differ.
	const char* built_in = curl_version_info(CURLVERSION_NOW)->cainfo;
	for (const char* path : {built_in, "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", "/etc/ssl/ca-bundle.pem", "/etc/ssl/cert.pem"}) {
		if (!path || access(path, R_OK) != 0) continue;
		curl_easy_setopt(curl, CURLOPT_CAINFO, path);
		break;
	}
	#endif
}
int internet_request_thread(void* raw_request) {
	if (!raw_request)
		return 0;
	internet_request* request = (internet_request*)raw_request;
	CURL* curl = curl_easy_init();
	if (curl) {
		curl_slist* headers = NULL;
		if (request->ssl_verify_certificates) set_trusted_certificates(curl);
		else {
			curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
			curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
		}
		if (request->debug_file != "") {
			curl_easy_setopt(curl, CURLOPT_VERBOSE, 1);
			curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, internet_request_curl_debug);
			curl_easy_setopt(curl, CURLOPT_DEBUGDATA, &request->debug_file);
		}
		curl_easy_setopt(curl, CURLOPT_URL, request->url.c_str());
		bool ftp = request->url.substr(0, 6) == "ftp://" || request->url.substr(0, 7) == "ftps://";
		if (request->auth_username != "")
			curl_easy_setopt(curl, CURLOPT_USERNAME, request->auth_username.c_str());
		if (request->auth_password != "")
			curl_easy_setopt(curl, CURLOPT_PASSWORD, request->auth_password.c_str());
		curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
		if (!ftp) {
			curl_easy_setopt(curl, CURLOPT_USERAGENT, request->user_agent.c_str());
			curl_easy_setopt(curl, CURLOPT_MAXREDIRS, request->max_redirects);
			if (request->follow_redirects)
				curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
			else
				curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
			curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
		}
		curl_easy_setopt(curl, CURLOPT_TCP_KEEPALIVE, 1L);
		if (request->path == "") {
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, internet_request_curl_write);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, &request->response_body);
		} else {
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, internet_request_curl_fwrite);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, request);
		}
		curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, internet_request_curl_write);
		curl_easy_setopt(curl, CURLOPT_HEADERDATA, &request->response_headers);
		curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, internet_request_curl_progress);
		curl_easy_setopt(curl, CURLOPT_XFERINFODATA, request);
		curl_slist* mail_rcpt = NULL;
		if (request->payload != "") {
			if (request->mail_from == "" && request->mail_to == "" && !ftp) {
				curl_easy_setopt(curl, CURLOPT_POST, 1L);
				curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)request->payload.size());
				headers = curl_slist_append(headers, "Expect:");
			}
			if (request->mail_from != "")
				curl_easy_setopt(curl, CURLOPT_MAIL_FROM, request->mail_from.c_str());
			if (request->mail_to != "") {
				mail_rcpt = curl_slist_append(mail_rcpt, request->mail_to.c_str());
				curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, mail_rcpt);
				curl_easy_setopt(curl, CURLOPT_UPLOAD, 1);
				curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
			}
			curl_easy_setopt(curl, CURLOPT_READFUNCTION, internet_request_curl_read);
			curl_easy_setopt(curl, CURLOPT_READDATA, request);
			if (ftp) {
				curl_easy_setopt(curl, CURLOPT_UPLOAD, 1);
				curl_easy_setopt(curl, CURLOPT_INFILESIZE, request->payload.size());
			}
		}
		for (auto h : request->headers) {
			std::string header = h.first;
			header += ": ";
			header += h.second;
			headers = curl_slist_append(headers, header.c_str());
		}
		if (request->mail_to == "" && !ftp)
			curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
		else if (ftp && request->url.substr(request->url.size() - 1, 1) == "/")
			curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "MLSD");
		char* url = NULL;
		long status = 0; // Curl writes a long, which can be larger than status_code.
		char reason[CURL_ERROR_SIZE] = "";
		curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, reason);
		const CURLcode result = curl_easy_perform(curl);
		if (result != CURLE_OK && request->error_code == LAST_ERROR_NONE) {
			request->error_code = code_from_curl(result);
			request->error_text = request->url + ": " + (reason[0] ? reason : curl_easy_strerror(result));
		}
		curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
		request->status_code = (int)status;
		curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &request->total_time);
		curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &url);
		if (url)
			request->final_url = url;
		curl_slist_free_all(headers);
		if (mail_rcpt)
			curl_slist_free_all(mail_rcpt);
		curl_easy_cleanup(curl);
		curl = NULL;
		if (request->download_stream) {
			fclose(request->download_stream);
			request->download_stream = NULL;
		}
	} else {
		request->no_curl = true;
		request->error_code = LAST_ERROR_UNKNOWN;
		request->error_text = "curl can't be initialized";
	}
	// From here on the request belongs to the script again and must not be touched, unless the script released it meanwhile.
	if (request->state.exchange(request->no_curl ? internet_request::IDLE : internet_request::COMPLETE) == internet_request::RELEASED) delete request;
	return 0;
}

void internet_request::initial_setup() {
	curl = NULL;
	no_curl = false;
	state = IDLE;
	error_code = LAST_ERROR_NONE;
	error_text = "";
	abort_request = false;
	bytes_downloaded = 0;
	download_size = 0;
	download_percent = 0;
	bytes_uploaded = 0;
	upload_size = 0;
	upload_percent = 0;
	follow_redirects = true;
	ssl_verify_certificates = true;
	keepalive = false;
	max_redirects = 50;
	status_code = 0;
	total_time = 0.0;
	url = "";
	final_url = "";
	if (path != "" && download_stream)
		fclose(download_stream);
	download_stream = NULL;
	path = "";
	auth_username = "";
	auth_password = "";
	mail_from = "";
	mail_to = "";
	headers.clear();
	payload = "";
	payload_cursor = 0;
	response_body = "";
	response_headers = "";
	debug_file = "";
	user_agent = "curl/7.81.0 (gzip)";
}
internet_request::internet_request(const std::string& url, bool autoperform) {
	RefCount = 1;
	initial_setup();
	this->url = url;
	if (autoperform && !perform())
		no_curl = true;
}
internet_request::internet_request(const std::string& url, const std::string& path, bool autoperform) {
	initial_setup();
	this->url = url;
	this->path = path;
	if (autoperform && !perform())
		no_curl = true;
	RefCount = 1;
}
internet_request::internet_request(const std::string& url, const std::string& username, const std::string& password, bool autoperform) {
	initial_setup();
	this->url = url;
	this->auth_username = username;
	this->auth_password = password;
	if (autoperform && !perform())
		no_curl = true;
	RefCount = 1;
}
void internet_request::AddRef() {
	asAtomicInc(RefCount);
}
void internet_request::Release() {
	if (asAtomicDec(RefCount) < 1) {
		abort_request = true;
		if (state.exchange(RELEASED) != RUNNING) delete this; // Otherwise the request's thread still uses it and deletes it when done.
	}
}
// Records the error of a request that has ended, once and in the thread of the script, as the thread of the request can't.
void internet_request::report_error() {
	if (state == RUNNING || error_code == LAST_ERROR_NONE) return;
	nvgt_set_last_error(g_script_engine, error_code, error_text);
	error_code = LAST_ERROR_NONE;
}
bool internet_request::is_busy() const {
	if (state == RUNNING) nvgt_set_last_error(g_script_engine, LAST_ERROR_INVALID_STATE, url + ": the previous request of this object is still running");
	return state == RUNNING;
}
bool internet_request::get_complete() {
	const bool complete = state == COMPLETE;
	report_error();
	return complete;
}
bool internet_request::get_in_progress() {
	const bool running = state == RUNNING;
	report_error();
	return running;
}
bool internet_request::perform() {
	if (is_busy())
		return false;
	if (state == COMPLETE) {
		response_headers = "";
		response_body = "";
		payload_cursor = 0;
	}
	no_curl = false;
	error_code = LAST_ERROR_NONE;
	error_text = "";
	state = RUNNING;
	thread_ptr_t thread = thread_create(internet_request_thread, this, THREAD_STACK_SIZE_DEFAULT);
	if (thread == NULL) {
		state = IDLE;
		nvgt_set_last_error(g_script_engine, LAST_ERROR_UNKNOWN, "the thread of the request can't be started");
		return false;
	}
	thread_detach(thread);
	return true;
}
bool internet_request::perform(const std::string& URL) {
	if (is_busy())
		return false;
	this->url = URL;
	return perform();
}
bool internet_request::perform(const std::string& URL, const std::string& path) {
	if (is_busy())
		return false;
	this->url = URL;
	this->path = path;
	return perform();
}
bool internet_request::post(const std::string& URL, const std::string& payload, const std::string& path) {
	if (is_busy())
		return false;
	this->url = URL;
	this->payload = payload;
	if (path != "")
		this->path = path;
	return perform();
}
bool internet_request::mail(const std::string& URL, const std::string& from, const std::string& to, const std::string& payload) {
	if (is_busy())
		return false;
	this->url = URL;
	this->mail_from = from;
	this->mail_to = to;
	this->payload = payload;
	return perform();
}
void internet_request::set_url(const std::string& url) {
	if (state == RUNNING) return;
	this->url = url;
}
void internet_request::set_path(const std::string& path) {
	if (state == RUNNING) return;
	this->path = path;
}
void internet_request::set_authentication(std::string username, std::string password) {
	if (state == RUNNING) return;
	this->auth_username.resize(0);
	this->auth_username += username;
	this->auth_password.resize(0);
	this->auth_password += password;
}
void internet_request::set_payload(const std::string& payload) {
	if (state == RUNNING) return;
	this->payload = payload;
}
void internet_request::set_mail(const std::string& from, const std::string& to) {
	if (state == RUNNING) return;
	this->mail_from = from;
	this->mail_to = to;
}
void internet_request::reset() {
	if (state == RUNNING) return; // Temporary until implimentation of graceful thread shutdown mechonism.
	initial_setup();
}

internet_request* Script_internet_request_Factory() {
	return new internet_request();
}
internet_request* Script_internet_request_Factory_u(const std::string& url, bool autoperform) {
	return new internet_request(url, autoperform);
}
internet_request* Script_internet_request_Factory_u_p(const std::string& url, const std::string& path, bool autoperform) {
	return new internet_request(url, path, autoperform);
}
internet_request* Script_internet_request_Factory_u_u_p(const std::string& url, const std::string& username, const std::string& password, bool autoperform) {
	return new internet_request(url, username, password, autoperform);
}

void RegisterInternetPlugin(asIScriptEngine* engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_NET);
	engine->RegisterGlobalFunction("string curl_url_encode(const string& in)", asFUNCTION(url_encode), asCALL_CDECL);
	engine->RegisterGlobalFunction("string curl_url_decode(const string& in)", asFUNCTION(url_decode), asCALL_CDECL);
	engine->RegisterObjectType("internet_request", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_FACTORY, "internet_request @i()", asFUNCTION(Script_internet_request_Factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_FACTORY, "internet_request @i(const string &in, bool = true)", asFUNCTION(Script_internet_request_Factory_u), asCALL_CDECL);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_FACTORY, "internet_request @i(const string &in, const string &in, bool = true)", asFUNCTION(Script_internet_request_Factory_u_p), asCALL_CDECL);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_FACTORY, "internet_request @i(const string &in, const string &in, const string &in, bool = true)", asFUNCTION(Script_internet_request_Factory_u_u_p), asCALL_CDECL);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_ADDREF, "void f()", asMETHOD(internet_request, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("internet_request", asBEHAVE_RELEASE, "void f()", asMETHOD(internet_request, Release), asCALL_THISCALL);
	engine->RegisterObjectProperty("internet_request", "const bool no_curl", asOFFSET(internet_request, no_curl));
	engine->RegisterObjectMethod("internet_request", "bool get_complete() const property", asMETHOD(internet_request, get_complete), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "bool get_in_progress() const property", asMETHOD(internet_request, get_in_progress), asCALL_THISCALL);
	engine->RegisterObjectProperty("internet_request", "bool follow_redirects", asOFFSET(internet_request, follow_redirects));
	engine->RegisterObjectProperty("internet_request", "bool ssl_verify_certificates", asOFFSET(internet_request, ssl_verify_certificates));
	engine->RegisterObjectProperty("internet_request", "int max_redirects", asOFFSET(internet_request, max_redirects));
	engine->RegisterObjectProperty("internet_request", "const double bytes_downloaded", asOFFSET(internet_request, bytes_downloaded));
	engine->RegisterObjectProperty("internet_request", "const double download_size", asOFFSET(internet_request, download_size));
	engine->RegisterObjectProperty("internet_request", "const double download_percent", asOFFSET(internet_request, download_percent));
	engine->RegisterObjectProperty("internet_request", "const double bytes_uploaded", asOFFSET(internet_request, bytes_uploaded));
	engine->RegisterObjectProperty("internet_request", "const double upload_size", asOFFSET(internet_request, upload_size));
	engine->RegisterObjectProperty("internet_request", "const double upload_percent", asOFFSET(internet_request, upload_percent));
	engine->RegisterObjectProperty("internet_request", "const int status_code", asOFFSET(internet_request, status_code));
	engine->RegisterObjectProperty("internet_request", "const double total_time", asOFFSET(internet_request, total_time));
	engine->RegisterObjectProperty("internet_request", "const string url", asOFFSET(internet_request, url));
	engine->RegisterObjectProperty("internet_request", "const string final_url", asOFFSET(internet_request, final_url));
	engine->RegisterObjectProperty("internet_request", "const string response_body", asOFFSET(internet_request, response_body));
	engine->RegisterObjectProperty("internet_request", "const string response_headers", asOFFSET(internet_request, response_headers));
	engine->RegisterObjectProperty("internet_request", "string debug_file", asOFFSET(internet_request, debug_file));
	engine->RegisterObjectProperty("internet_request", "string user_agent", asOFFSET(internet_request, user_agent));
	engine->RegisterObjectProperty("internet_request", "const string path", asOFFSET(internet_request, path));
	engine->RegisterObjectProperty("internet_request", "const string auth_username", asOFFSET(internet_request, auth_username));
	engine->RegisterObjectProperty("internet_request", "const string auth_password", asOFFSET(internet_request, auth_password));
	engine->RegisterObjectMethod("internet_request", "bool perform()", asMETHODPR(internet_request, perform, (), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "bool perform(const string &in)", asMETHODPR(internet_request, perform, (const std::string&), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "bool post(const string &in, const string &in, const string &in = '')", asMETHODPR(internet_request, post, (const std::string&, const std::string&, const std::string&), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "bool mail(const string &in, const string &in, const string &in, const string &in) const", asMETHODPR(internet_request, mail, (const std::string&, const std::string&, const std::string&, const std::string&), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_url(const string &in) const", asMETHODPR(internet_request, set_url, (const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_path(const string &in) const", asMETHODPR(internet_request, set_path, (const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_authentication(string, string)", asMETHODPR(internet_request, set_authentication, (std::string, std::string), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_payload(const string &in) const", asMETHODPR(internet_request, set_payload, (const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_mail(const string &in, const string &in) const", asMETHODPR(internet_request, set_mail, (const std::string&, const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void set_header(const string &in, const string& in) const", asMETHODPR(internet_request, set_header, (const std::string&, const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("internet_request", "void reset() const", asMETHODPR(internet_request, reset, (), void), asCALL_THISCALL);
}

plugin_main(nvgt_plugin_shared* shared) {
	prepare_plugin(shared);
	g_script_engine = shared->script_engine;
	RegisterInternetPlugin(shared->script_engine);
	return true;
}
