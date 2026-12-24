# app_result
Return codes used by NVGT's modern SDL3 callback entry points (`app_init`, `app_iterate`, `app_event`, and `app_quit`).

## Values:
* `APP_CONTINUE`: Continue running the application main loop.
* `APP_SUCCESS`: Terminate the application cleanly with a zero exit status.
* `APP_FAILURE`: Terminate the application with a non-zero error exit status.

## Remarks:
Scripts using modern SDL3 callback mode define `app_result app_iterate()` (or `bool app_iterate()`), and may optionally define `app_init()`, `app_event(uint32)`, and `app_quit(app_result)`. Scripts can toggle between legacy `main()` and modern SDL callback mode via `--callbacks` / `--legacy` or `app.callback_mode` in configuration files.

Calling `exit()` in one of these functions stops it immediately, after which `app_quit` is called with `APP_SUCCESS` if the exit code is 0 and `APP_FAILURE` otherwise. There is no need to call `wait()` to process events, NVGT does so before each call to `app_iterate`. 

Coroutines can be created with `create_coroutine()` from any of these functions. Each one runs before every call to `app_iterate`, until it calls `yield()` or finishes, and those that are left are stopped when the app ends. Calling `yield()` in one of the functions above gives every coroutine one more turn right away, then carries on, so there is usually no need for it. The `sleep()` function only works in a coroutine, which then gets no turns until the time is over. An exception that a coroutine doesn't catch is reported and ends the app with `APP_FAILURE`, as does one in any of the functions above.
