# ssl_trust_certificate
Accept servers with a certificate that the system doesn't know, such as your own test server.

`void ssl_trust_certificate(const string&in certificate);`

## Arguments:
* const string&in certificate: the path of a file in PEM format, or its contents. If it contains several certificates, all of them are trusted.

## Remarks:
The certificate can be that of a server itself, such as one that you have signed yourself, or that of an authority, in which case all servers with a certificate from this authority are trusted. Everything else is still checked: the certificate must not have expired, and it must be made out for the name that the client connects to.

This applies to all TLS connections of the program that ssl_verify_certificates applies to, from when it is called until the program ends. It is added to what the system trusts, so it doesn't prevent connections to other servers, and nothing is changed on the system itself.

On Android and iOS, ssl_verify_certificates is false by default, so set it to true as well. Only servers with a certificate that was made known in this way are then accepted there.

Only the certificate is needed, never the private key, so it can be included in a game that you release. If your server uses a certificate that you have signed yourself, this makes the connection as safe as one from a known authority. However, when that certificate expires, all copies of the game need the new one.

An exception is thrown if the file can't be read or doesn't contain a certificate.

## Example:
```nvgt
void main() {
	if (file_exists("certificate.pem")) ssl_trust_certificate("certificate.pem");
	string answer = url_get("https://localhost:8443/");
	alert("Test server", answer.empty() ? "It can't be reached, or its certificate isn't accepted." : answer);
}
```
