# mail
Sends an email via SMTP.

`bool internet_request::mail(const string& url, const string& from, const string& to, const string& payload);`

## Arguments:
* const string& url: the SMTP server URL (e.g., `smtps://smtp.gmail.com:465`).
* const string& from: the sender's email address.
* const string& to: the recipient's email address.
* const string& payload: the email content including headers (From, To, Subject) and body.

## Returns:
True if the request was successfully started, false otherwise.

## Remarks:
The payload should be a properly formatted email message including headers. The connection is always encrypted, and the certificate of the server is checked unless `ssl_verify_certificates` is false. If the server doesn't support encryption, the request fails. You'll need to set authentication credentials using `set_authentication()` before calling this method.

Lines must end with `\r\n`. Only a single recipient is supported. If part of the message comes from a user, remove line breaks from it before putting it into a header, as otherwise the user can add headers of their own.

Never put the password of an email account into a program that you give to others.

Note: Many email providers require app-specific passwords or have additional security requirements for SMTP access.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	
	// Set SMTP authentication
	req.set_authentication("your.email@gmail.com", "your-app-password");
	
	// Compose email with headers
	string email = "From: your.email@gmail.com\r\n";
	email += "To: recipient@example.com\r\n";
	email += "Subject: Hello from NVGT\r\n";
	email += "\r\n"; // Empty line separates headers from body
	email += "This email was sent using NVGT's nvgt_curl plugin!\r\n";
	
	// Send via Gmail's SMTP
	req.mail("smtps://smtp.gmail.com:465", "your.email@gmail.com", "recipient@example.com", email);
	
	while (!req.complete) wait(5);
	
	if (req.status_code == 250) {
		alert("Success", "Email sent successfully!");
	} else {
		alert("Error", "Failed to send email. Status: " + req.status_code);
	}
}
```
