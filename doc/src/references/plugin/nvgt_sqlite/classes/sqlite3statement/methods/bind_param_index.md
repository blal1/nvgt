# bind_param_index
Get the index of a named parameter.

`int sqlite3statement::bind_param_index(const string&in name);`

## Arguments:
* const string&in name: the parameter name (including the prefix like :, @, or $).

## Returns:
int: the parameter index, or 0 if no parameter with that name exists.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE users (name TEXT, email TEXT)");
	sqlite3statement@ insert = db.prepare("INSERT INTO users (name, email) VALUES (:name, :email)");
	insert.bind_text(insert.bind_param_index(":email"), "alice@example.com");
	insert.bind_text(insert.bind_param_index(":name"), "Alice");
	println(insert.expanded_sql_statement);
}
```
