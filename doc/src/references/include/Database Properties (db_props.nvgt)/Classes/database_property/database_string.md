# database_string
A database property for storing text or binary data.

## Constructors:

`database_string(const string& in column_name);`
`database_string(const string& in column_name, const string& in default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).

## Properties:
* `blob`: if true, stores as BLOB instead of TEXT (must set before first commit/retrieve).

## Remarks:
Provides all standard string methods (find, replace, substr, etc.) which automatically trigger lazy loading when called.

Supports implicit conversion to string.

## Example:

```NVGT
#include "db_props.nvgt"

class document : database_object {
	database_int id;
	database_string title;
	database_string content;
	
	document(sqlite3@ db) {
		super(db, "documents", "id");
		id = database_int("id", "auto");
		title = database_string("title", "Untitled");
		content = database_string("content");
		content.blob = true; // Store as binary
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	
	document d(db);
	db.execute(d.schema);
	
	d.title = "My Document";
	d.content = "Hello, World!";
	d.commit();
	
	// String methods work directly
	println("Title length: " + d.title.length());
	println("Upper: " + d.title.upper());
}
```
