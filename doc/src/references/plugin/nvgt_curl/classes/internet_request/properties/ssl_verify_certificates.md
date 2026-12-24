# ssl_verify_certificates
Whether the certificate of the server is checked when the connection is encrypted. The default is true.

`bool internet_request::ssl_verify_certificates;`

## Remarks:
The certificate proves that the other end really is the server that was asked for. It must be valid, made out for the name of the server, and issued by an authority that the operating system trusts. If it is rejected, the request fails before your data or credentials are sent. For https this means that it completes with a `status_code` of 0.

This applies to https, ftps and mail. Set it before starting the request, so if you use a constructor that takes a URL, pass false for autoperform. `reset()` sets it back to true.

If this is false, the connection is still encrypted, but somebody in between can pretend to be the server, and read and change everything. Only turn the check off to test with a server of your own that has a self-signed certificate, never in a program that you give to others.

The global `ssl_verify_certificates` property has no effect on this class.

## Example:
```NVGT
#pragma plugin nvgt_curl
void main() {
	internet_request req("https://localhost:8443/test", false);
	req.ssl_verify_certificates = false; // This test server has a self-signed certificate.
	req.perform();
	while (!req.complete && !req.no_curl) wait(5);
	alert("Result", "Status: " + req.status_code);
}
```
