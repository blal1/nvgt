# set_mail
Sets the sender and recipient for an SMTP email request.

`void internet_request::set_mail(const string& from, const string& to);`

## Arguments:
* const string& from: the sender's email address.
* const string& to: the recipient's email address.

## Remarks:
This method configures the envelope sender and recipient for SMTP email sending. Use this together with `set_url()`, `set_payload()`, `set_authentication()`, and `perform()` for detailed control over email sending, or use the `mail()` method as a convenient alternative.

This method has no effect if a request is currently in progress.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("smtps://smtp.gmail.com:465");
	req.set_authentication("sender@gmail.com", "app-password");
	req.set_mail("sender@gmail.com", "recipient@example.com");
	
	string email = "From: sender@gmail.com\r\n";
	email += "To: recipient@example.com\r\n";
	email += "Subject: Test Email\r\n\r\n";
	email += "Hello from NVGT!";
	req.set_payload(email);
	
	req.perform();
	while (!req.complete) wait(5);
	alert("Result", "Status: " + req.status_code);
}
```
