# content
The text of the message.

`const string mail_message::content;`

## Remarks:
This is the first text part of the message that isn't an attachment, whether it was added with set_content() or came from parse_email_message(). In an email that has both a plain text and an HTML version, the plain text usually comes first. For a message made with set_html_content(), it is the plain text alternative. It is an empty string if there is no text.

Use set_content() to add text, since a message can have several parts.
