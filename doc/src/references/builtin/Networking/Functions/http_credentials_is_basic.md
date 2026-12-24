# http_credentials_is_basic
Find out whether an authentication header, or the Authorization header of a request, holds Basic credentials.

1. `bool http_credentials_is_basic(const string&in header);`
2. `bool http_credentials_is_basic(const http_request&in request);`

## Arguments:
* const string&in header (1): the value of a WWW-Authenticate or Authorization header.
* const http_request&in request (2): a request whose Authorization header to check.

## Returns:
bool: true if the credentials use the Basic scheme.

## Example:
```NVGT
void main() {
	string header = "Basic realm=\"Members\""; // As sent by a server in WWW-Authenticate.
	alert("Basic", http_credentials_is_basic(header)); // true
	alert("Digest", http_credentials_is_digest(header)); // false
}
```
