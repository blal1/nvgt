# set_path
Sets the file path to save the response body to.

`void internet_request.set_path(const string& path);`

## Arguments:
* const string& path: the file path where the response body will be saved.

## Remarks:
When a path is set, the response body will be written directly to the specified file instead of being stored in the `response_body` property. This is essential for downloading large files to avoid holding them entirely in memory. The `response_headers` property will still be populated.

This method has no effect if a request is currently in progress.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("https://example.com/largefile.zip");
	req.set_path("downloaded.zip");
	req.perform();
	
	while (!req.complete) {
		if (req.download_size > 0) {
			screen_reader_speak(round(req.download_percent, 1) + "%", true);
		}
		wait(500);
	}
	
	alert("Done", "File saved to downloaded.zip");
}
```
