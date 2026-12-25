# ssl_verify_certificates
Controls whether TLS/HTTPS client connections verify server certificates against the system trust store.

`bool ssl_verify_certificates;`

## Remarks:
When `true` (the default on Windows, Linux, and macOS), all TLS client connections (`http`, `url_get`, `url_post`, `https_client`, secure `web_socket`, `sound::stream_url`, and TLS `smtp_client`) reject expired, self-signed, revoked, or untrusted server certificates.

On Android and iOS, where OpenSSL does not ship a standard system CA bundle path, this property defaults to `false`.

To connect to a server of your own that uses a self-signed certificate, make this certificate known with ssl_trust_certificate() rather than setting this property to false. Without verification, anybody between the program and the server can pretend to be the server and read or change everything, so never turn it off in a game that you release.

## Example:
```nvgt
void main() {
	alert("TLS Verification", "Certificate verification enabled: " + ssl_verify_certificates);
}
```

The property is global, so it affects every connection made after it is set. Requests made with the nvgt_curl plugin don't use it. They check certificates too, unless the ssl_verify_certificates property of the internet_request object is set to false.
