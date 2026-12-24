# user_agent
The User-Agent header string sent with the request.

`string internet_request::user_agent;`

## Remarks:
This property controls the User-Agent HTTP header, which identifies the client making the request. Some servers may behave differently or block requests based on this value.

The default value is `"curl/7.81.0 (gzip)"`. Set this before performing the request to customize the User-Agent.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.user_agent = "My NVGT Game/1.0";
	req.perform("https://httpbin.org/user-agent");
	
	while (!req.complete) wait(5);
	
	alert("Response", req.response_body); // Shows the user agent the server saw
}
```
