# set_payload
Sets the request body payload for POST requests.

`void internet_request::set_payload(const string& payload);`

## Arguments:
* const string& payload: the data to send in the request body.

## Remarks:
When a payload is set, the request becomes a POST request. Use this in combination with `set_url()` and `perform()` for more control over POST requests, or use the `post()` method as a convenient alternative.

For an FTP URL the payload is the contents of the file to upload, and for a mail it is the message.

Setting an empty payload turns the request back into a GET.

This method has no effect if a request is currently in progress.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("https://httpbin.org/post");
	req.set_header("Content-Type", "application/x-www-form-urlencoded");
	req.set_payload("name=NVGT&type=game+engine");
	req.perform();
	
	while (!req.complete) wait(5);
	alert("Response", req.response_body.substr(0, 500));
}
```
