# ssl_verify_certificates
Controls whether TLS/HTTPS client connections verify server certificates against the system trust store.

`bool ssl_verify_certificates;`

## Remarks:
When `true` (the default on Windows, Linux, and macOS), all TLS client connections (`http`, `url_get`, `url_post`, `https_client`, secure `web_socket`, `sound::stream_url`, and TLS `smtp_client`) reject expired, self-signed, revoked, or untrusted server certificates.

On Android and iOS, where OpenSSL does not ship a standard system CA bundle path, this property defaults to `false`.

Set `ssl_verify_certificates = false;` only temporarily when connecting to local development servers that use self-signed certificates, and avoid disabling verification in production releases.

## Example:
```nvgt
void main() {
	alert("TLS Verification", "Certificate verification enabled: " + ssl_verify_certificates);
}
```

The property is global, so it affects every connection made after it is set. Requests made with the nvgt_curl plugin don't use it. They check certificates too, unless the ssl_verify_certificates property of the internet_request object is set to false.
