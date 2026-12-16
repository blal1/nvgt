# set_authorizer
Set a callback function to authorize SQL operations.

`int sqlite3::set_authorizer(sqlite3authorizer@ callback, const string&in user_data = "");`

## Arguments:
* sqlite3authorizer@ callback: the authorizer callback function, or null to remove the authorizer.
* const string&in user_data = "": optional user data passed to the callback.

## Returns:
int: SQLITE_OK on success.

## Remarks:
The authorizer callback is invoked for each attempt to access a column of a table in the database. It can return SQLITE_OK to allow the action, SQLITE_DENY to reject with an error, or SQLITE_IGNORE to treat the column as NULL.

The callback signature is:
`int sqlite3authorizer(string user_data, int action, string arg1, string arg2, string arg3, string arg4)`

Action codes are defined in sqlite3constants.nvgt (SQLITE_CREATE_TABLE, SQLITE_DELETE, etc.).
