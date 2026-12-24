# set_user_agent
Set the User-Agent header for HTTP requests.

`void http::set_user_agent(const string&in agent = "") property;`

## Arguments:
* const string&in agent = "": the User-Agent string to use, or empty string to reset to default.

## Remarks:
This property sets the User-Agent header that will be sent with all subsequent HTTP requests. If set to an empty string (the default), the User-Agent will be reset to "nvgt" followed by the NVGT version number.

The User-Agent header identifies your application to web servers and may affect how they respond to your requests. Some servers may block requests with certain user agents or require specific ones.

## Example:
```nvgt
void main() {
	http h;
	h.user_agent = "MyApp/1.0";
	h.get("https://httpbin.org/user-agent");
	h.wait();
	alert("Response", h.response_body);
	// Reset to default:
	h.user_agent = "";
}
```
