# auth_password
The password used for HTTP Basic authentication.

`const string internet_request::auth_password;`

## Remarks:
This read-only property shows the password that was set for authentication. Use `set_authentication()` to set both the username and password.

Note: Be cautious about logging or displaying this value, as it contains sensitive credential information.
