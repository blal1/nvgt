# wait
Wait for the current request to finish.

`void http::wait();`

## Remarks:
This blocks the script until the request completes, which is simple but stops the game from doing anything else meanwhile. To keep the game running, check the complete property in the game loop instead.

If the request got no response, `get_last_error()` and `get_last_error_text()` tell you why after this.
