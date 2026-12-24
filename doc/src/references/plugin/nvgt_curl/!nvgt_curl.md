# nvgt_curl
The nvgt_curl plugin makes web requests, transfers files over FTP and sends email using the libcurl library.

To activate it, add the following line to your script:

`#pragma plugin nvgt_curl`

## Security
Unlike the http class that is built into NVGT, this plugin doesn't check the certificate of the web servers it connects to, and the ssl_verify_certificates property has no effect on it. An https connection is encrypted, but nothing proves that the other end is really the server that was asked for, so somebody in between can read and change everything. The same goes for ftps. Only the mail methods check the certificate.

Because of this, don't use the plugin for passwords, tokens or personal data, nor to download programs or updates. Use the http class for those. The built-in http, ftp_client and smtp_client classes cover most of what this plugin does and need no plugin, so new scripts should prefer them.

## Features
* **HTTP/HTTPS requests:** GET and POST
* **File downloads:** Download files directly to disk with progress tracking
* **FTP support:** Upload and download files via FTP/FTPS
* **Email:** Send emails via SMTP
* **Authentication:** Basic authentication for protected resources, and FTP and SMTP logins
* **Custom headers:** Set any HTTP headers for your requests
* **Progress tracking:** Monitor the progress of a request while it runs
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
	
	if (req.status_code == 200) alert("Done", "Download complete!");
	else alert("Error", "The download failed with status " + req.status_code); // The file may contain an error page now.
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
