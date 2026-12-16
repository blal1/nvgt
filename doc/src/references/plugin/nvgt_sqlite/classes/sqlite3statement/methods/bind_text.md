# bind_text
Bind a text (string) value to a parameter.

`int sqlite3statement::bind_text(int index, const string&in value, bool transient = true);`

## Arguments:
* int index: the parameter index (1-based).
* const string&in value: the string value to bind.
* bool transient = true: if true, SQLite makes a private copy of the string. If false, the string must remain valid until the statement is finalized.

## Returns:
int: SQLITE_OK on success, or SQLITE_RANGE if the index is out of range.

## Example:
```nvgt
sqlite3statement@ stmt = db.prepare("INSERT INTO users (name) VALUES (?)");
stmt.bind_text(1, "Alice");
stmt.step();
```
