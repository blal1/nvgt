# upload_percent
The percentage uploaded. This currently always stays 0.

`const double internet_request::upload_percent;`

## Remarks:
Calculate the value from `bytes_uploaded` and `upload_size` instead.

## Example:
```NVGT
#pragma plugin nvgt_curl
double get_upload_percent(internet_request@ req) {
	if (req.upload_size <= 0) return 0;
	return req.bytes_uploaded / req.upload_size * 100;
}
void main() {
	string data;
	for (uint i = 0; i < 100000; i++) data += "0123456789";
	internet_request req;
	req.post("https://httpbin.org/post", data);
	while (!req.complete && !req.no_curl) {
		wait(500);
		screen_reader_speak(round(get_upload_percent(req), 0) + " percent");
	}
	alert("Finished", "Status " + req.status_code);
}
```
