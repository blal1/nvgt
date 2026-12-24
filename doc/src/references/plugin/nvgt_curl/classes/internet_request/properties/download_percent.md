# download_percent
How much of the response has been downloaded, from 0 to 100.

`const double internet_request::download_percent;`

## Remarks:
Many servers don't say how large the response is. Then `download_size` is 0 and this value isn't a number, so check `download_size` first.

## Example:
```NVGT
#pragma plugin nvgt_curl
void main() {
	show_window("Download");
	internet_request req("https://example.com");
	while (!req.complete && !req.no_curl) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			if (req.download_size > 0) screen_reader_speak(round(req.download_percent, 0) + " percent");
			else screen_reader_speak(req.bytes_downloaded + " bytes");
		}
	}
	alert("Finished", "Status " + req.status_code);
}
```
