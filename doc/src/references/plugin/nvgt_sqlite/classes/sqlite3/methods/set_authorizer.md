# set_authorizer
Set a callback function that decides which SQL operations are allowed.

`int sqlite3::set_authorizer(sqlite3authorizer@ callback, const string&in user_data = "");`

## Arguments:
* sqlite3authorizer@ callback: the authorizer callback function, or null to remove the authorizer.
* const string&in user_data = "": optional user data passed to the callback.

## Returns:
int: SQLITE_OK on success.

## Remarks:
You need this only if you execute SQL that comes from somebody else, for example in an administration command of a server.

The callback is called while a statement is prepared, once for each thing that it wants to do. Its signature is:

`int sqlite3authorizer(string user_data, int action, string arg1, string arg2, string arg3, string arg4);`

The action is one of the action codes in sqlite3constants.nvgt, such as SQLITE_DELETE. What the first 2 arguments mean depends on it, see "Authorization Codes" in the documentation of that include. The third is the name of the database, usually "main", and the last is the trigger or view that causes the access, if any. Arguments that don't apply are empty.

Return SQLITE_OK to allow the action, SQLITE_DENY to refuse the whole statement with the error SQLITE_AUTH, or SQLITE_IGNORE to skip only this action. A column that is ignored is read as NULL. Don't use the database inside of the callback.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

int forbid_deleting(string user_data, int action, string arg1, string arg2, string database, string source) {
	if (action != SQLITE_DELETE) return SQLITE_OK;
	println(user_data + " may not delete from " + arg1);
	return SQLITE_DENY;
}

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE players (name TEXT)");
	db.set_authorizer(forbid_deleting, "The guest");
	if (db.execute("DELETE FROM players") == SQLITE_AUTH) println(db.get_last_error_text());
}
```
