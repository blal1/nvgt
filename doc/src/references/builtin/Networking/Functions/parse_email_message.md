# parse_email_message
Parse an email from its raw text, as stored in a .eml file.

`mail_message@ parse_email_message(const string&in data);`

## Arguments:
* const string&in data: the raw text of the message, its headers followed by its content.

## Returns:
mail_message@: a new mail_message with the sender, recipients, subject, content and threading headers of the email. If the email can't be parsed, the message is empty.

## Remarks:
The `content` property of the returned message is its text, also if the email has several parts, such as an HTML version or attachments. The other parts are kept, so they are included if you send the message, but there is no way to read them.

## Example:
```NVGT
void main() {
	mail_message@ message = parse_email_message("From: sam@example.com\r\nTo: kim@example.com\r\nSubject: Scores\r\n\r\nI reached level 5!");
	alert(message.subject + " from " + message.sender, message.content); // Scores from sam@example.com, I reached level 5!
}
```
