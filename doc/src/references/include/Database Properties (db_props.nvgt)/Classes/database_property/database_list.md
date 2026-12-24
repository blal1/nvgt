# database_list
A database property for storing string arrays.

## Constructors:

`database_list(const string& in column_name);`
`database_list(const string& in column_name, string[]@ default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial array value (marks property as modified).

## Properties:
* `delimiter`: separator character used in storage (default: "\x1f", unit separator).

## Remarks:
Stored as BLOB in the database. The array is joined with the delimiter for storage and split when retrieved.

An item must not contain the delimiter, or else it is split in 2 when the list is read again.

Supports standard array operations (insert_at, insert_last, remove_at, etc.).

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class article : database_object {
	database_int id("id", "auto");
	database_string title("title");
	database_list tags("tags");

	article(sqlite3@ db) {
		super(db, "articles", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	article a(db);
	db.execute(a.schema);

	a.title = "NVGT Tutorial";
	a.tags = {"nvgt", "tutorial", "programming"};
	a.commit();

	// Array operations
	a.tags.insert_last("beginner");
	a.commit();

	println("Tags: " + a.tags.length());
	for (uint i = 0; i < a.tags.length(); i++) {
		println("  - " + a.tags[i]);
	}
}
```
