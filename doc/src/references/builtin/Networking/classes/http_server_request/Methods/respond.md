# respond
Answer the request.

`bool http_server_request::respond(const string&in body, int status = 200, const string&in content_type = "text/plain; charset=utf-8");`

## Arguments:
* const string&in body: the content of the answer, which can be binary data.
* int status = 200: the status, from 200 to 599, such as a value of the http_status enum.
* const string&in content_type = "text/plain; charset=utf-8": the type of the body, such as `text/html; charset=utf-8` or `application/json`. No Content-Type header is sent if this is empty.

## Returns:
bool: true if the answer is being sent, false if the request was answered already, took too long or its server has stopped.

## Remarks:
The answer is sent in the background, so true doesn't mean that the client received it. The body isn't sent in response to a HEAD request or with the statuses 204 and 304.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
