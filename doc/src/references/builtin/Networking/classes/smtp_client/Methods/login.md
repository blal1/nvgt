# login
Log in to the server.

`bool smtp_client::login(const string&in username, const string&in password, smtp_auth_method method = SMTP_AUTH_LOGIN);`

## Arguments:
* const string&in username: the username, usually the email address.
* const string&in password: the password, which for many providers must be an app password.
* smtp_auth_method method = SMTP_AUTH_LOGIN: how to authenticate, a value of the smtp_auth_method enum. The server must support the method chosen, which query_server_capabilities() can show.

## Returns:
bool: true if the server accepted the login, false otherwise, with the reason in last_error.

## Remarks:
If use_ssl is false the username and password are sent without encryption, and anybody on the way can read them. Always set use_ssl to true before connecting to a server that needs a login.

Don't put the password of an email account into a game that is given to players, as it can be extracted from the game. Let the game contact a server of your own, and send the email from there.
