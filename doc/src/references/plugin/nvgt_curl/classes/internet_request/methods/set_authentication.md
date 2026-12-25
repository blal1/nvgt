# set_authentication
Sets credentials for HTTP Basic authentication or FTP/SMTP login.

`void internet_request::set_authentication(string username, string password);`

## Arguments:
* string username: the username for authentication.
* string password: the password for authentication.

## Remarks:
This method sets the credentials that will be sent with the request for authentication. It supports HTTP Basic authentication, FTP login, and SMTP authentication.

HTTP Basic authentication doesn't encrypt the password. With an `http://` or `ftp://` URL anybody on the way can read it. With `https://` it is encrypted, and the certificate of the server is checked before the password is sent. Don't set ssl_verify_certificates to false in a request with a real password, because it could then end up with a false server.

This method has no effect if a request is currently in progress.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("https://api.example.com/protected/data");
	req.set_authentication("api_user", "api_secret");
	req.perform();
	
	while (!req.complete) wait(5);
	
	if (req.status_code == 200) {
		alert("Success", "Authenticated request successful!");
	} else if (req.status_code == 401) {
		alert("Error", "Authentication failed!");
	}
}
```
