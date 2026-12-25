# auto_decode
Whether header values encoded as described by RFC 2047, such as `=?UTF-8?B?...?=`, are decoded automatically as they are read.

`bool internet_message_header::auto_decode;`

## Remarks:
This defaults to true, and applies to headers that read() and the HTTP classes read from then on. Headers that you set yourself are kept as they are. If it is false, use get_decoded() to decode a single header.
