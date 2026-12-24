# add_header
Add a header to the message.

`void mail_message::add_header(const string&in name, const string&in value);`

## Arguments:
* const string&in name: the name of the header, such as `X-Game-Version`.
* const string&in value: the value of the header.

## Remarks:
Text that isn't plain English is encoded when the message is sent, as email requires.
