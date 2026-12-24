# content
The content of a message that consists of a single part, such as one returned by parse_email_message().

`const string mail_message::content;`

## Remarks:
This is currently an empty string for text given to `set_content()` and for messages returned by `parse_email_message()`, because both store the text as a part of the message.
