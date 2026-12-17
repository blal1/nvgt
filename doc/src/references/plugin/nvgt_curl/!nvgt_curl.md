# nvgt_curl
The nvgt_curl plugin provides HTTP/HTTPS networking capabilities for NVGT using libcurl, one of the most widely used and battle-tested HTTP libraries. It allows you to make web requests, download files, upload data, and even send emails.

To activate it, add the following line to your script:

`#pragma plugin nvgt_curl`

## Features
* **HTTP/HTTPS requests:** GET, POST, and other HTTP methods
* **File downloads:** Download files directly to disk with progress tracking
* **FTP support:** Upload and download files via FTP/FTPS
* **Email:** Send emails via SMTP
* **Authentication:** Basic authentication for protected resources
* **Custom headers:** Set any HTTP headers for your requests
* **Progress tracking:** Monitor download/upload progress in real-time
* **Automatic redirects:** Follow HTTP redirects automatically

## Classes
* `internet_request`: The main class for making HTTP requests

## Global Functions
* `curl_url_encode()`: URL-encode a string
* `curl_url_decode()`: Decode a URL-encoded string

## Example
```nvgt
#pragma plugin nvgt_curl
void main() {
	// Simple GET request
	internet_request@ req = internet_request("https://httpbin.org/get");
	
	// Wait for request to complete
	while (!req.complete) {
		wait(5);
	}
	
	if (req.status_code == 200) {
		alert("Success", "Response received!\n\nStatus: " + req.status_code + "\nBody length: " + req.response_body.length() + " bytes");
	} else {
		alert("Error", "Request failed with status: " + req.status_code);
	}
}
```

## Download Example
```nvgt
#pragma plugin nvgt_curl
void main() {
	// Download a file to disk
	internet_request@ req = internet_request("https://example.com/file.zip", "downloaded_file.zip");
	
	// Show progress while downloading
	while (!req.complete) {
		if (req.download_size > 0) {
			screen_reader_speak(round(req.download_percent, 1) + "% downloaded", true);
		}
		wait(500);
	}
	
	alert("Done", "Download complete! Status: " + req.status_code);
}
```

## POST Example
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_header("Content-Type", "application/json");
	req.post("https://httpbin.org/post", "{\"name\": \"NVGT\", \"version\": \"1.0\"}");
	
	while (!req.complete) {
		wait(5);
	}
	
	alert("Response", "Status: " + req.status_code + "\n\n" + req.response_body.substr(0, 500));
}
```
