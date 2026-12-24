# http_credentials_is_digest
Find out whether an authentication header, or the Authorization header of a request, holds Digest credentials.

1. `bool http_credentials_is_digest(const string&in header);`
2. `bool http_credentials_is_digest(const http_request&in request);`

## Arguments:
* const string&in header (1): the value of a WWW-Authenticate or Authorization header.
* const http_request&in request (2): a request whose Authorization header to check.

## Returns:
bool: true if the credentials use the Digest scheme.

## Example:
```NVGT
void main() {
	string header = "Digest realm=\"Members\", nonce=\"dcd98b7102dd2f0e\"";
	if (http_credentials_is_digest(header)) alert("Login", "The password won't be sent in readable form.");
	else if (http_credentials_is_basic(header)) alert("Login", "The password would be readable without HTTPS.");
}
```
