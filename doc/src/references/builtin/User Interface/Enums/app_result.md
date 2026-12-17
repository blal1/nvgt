# app_result
Return codes used by NVGT's modern SDL3 callback entry points (`app_init`, `app_iterate`, `app_event`, and `app_quit`).

## Values:
* `APP_CONTINUE`: Continue running the application main loop.
* `APP_SUCCESS`: Terminate the application cleanly with a zero exit status.
* `APP_FAILURE`: Terminate the application with a non-zero error exit status.

## Remarks:
Scripts using modern SDL3 callback mode define `app_result app_iterate()` (or `bool app_iterate()`), and may optionally define `app_init()`, `app_event(uint32)`, and `app_quit(app_result)`. Scripts can toggle between legacy `main()` and modern SDL callback mode via `--callbacks` / `--legacy` or `app.callback_mode` in configuration files.
