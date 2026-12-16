# bind_param_index
Get the index of a named parameter.

`int sqlite3statement::bind_param_index(const string&in name);`

## Arguments:
* const string&in name: the parameter name (including the prefix like :, @, or $).

## Returns:
int: the parameter index, or 0 if no parameter with that name exists.

## Example:
```nvgt
sqlite3statement@ stmt = db.prepare("INSERT INTO users (name, email) VALUES (:name, :email)");
int name_idx = stmt.bind_param_index(":name");  // Returns 1
int email_idx = stmt.bind_param_index(":email"); // Returns 2
stmt.bind_text(name_idx, "Alice");
stmt.bind_text(email_idx, "alice@example.com");
```
