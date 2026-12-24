# progress
How much of the response has been downloaded, from 0.0 to 1.0.

`const float http::progress;`

## Remarks:
This is 0 until the response headers arrive, and -1 if the progress can't be known, such as when the server doesn't send a Content-Length header. If the response is empty, it is 1 as soon as the headers have arrived. Use the complete property rather than this one to find out whether the request has finished.

In BGT the progress was a percentage from 0 to 100. Multiply this value by 100 to get the same.
