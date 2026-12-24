# http_credentials_is_proxy_ntlm
Find out whether a request's Proxy-Authorization header holds NTLM credentials.

`bool http_credentials_is_proxy_ntlm(const http_request&in request);`

## Arguments:
* const http_request&in request: the request to check.

## Returns:
bool: true if the proxy credentials use the NTLM scheme.

## Example:
```NVGT
void main() {
	http_request request("GET", "http://example.com/");
	alert("Without credentials", http_credentials_is_proxy_ntlm(request)); // false
	request.set("Proxy-Authorization", "NTLM TlRMTVNTUAABAAAA");
	alert("With credentials", http_credentials_is_proxy_ntlm(request)); // true
}
```
