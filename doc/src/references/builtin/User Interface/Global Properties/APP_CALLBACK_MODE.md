# APP_CALLBACK_MODE
Indicates whether the current script is executing in modern SDL3 callback mode (`true`) or legacy `main()` mode (`false`).

`const bool APP_CALLBACK_MODE;`

## Remarks:
When a script defines `app_iterate()` without `main()`, or when `--callbacks` or `app.callback_mode = true` is set, NVGT runs the script through SDL3's `SDL_EnterAppMainCallbacks` lifecycle and sets `APP_CALLBACK_MODE` to `true`.
