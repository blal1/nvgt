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

A row whose column is empty results in an empty list.

## Methods:
The list is read from the database first if needed. These behave like the methods of an array, and those that change the list mark the property as modified.

* `uint length()`: the number of items.
* `bool is_empty()`: true if there are no items.
* `void insert_at(uint pos, const string&in v)`: inserts an item at a position.
* `void insert_last(const string&in v)`: adds an item to the end.
* `void remove_at(uint pos)`: removes the item at a position.
* `void remove_last()`: removes the last item.
* `void remove_range(uint start, uint count)`: removes several items.
* `void resize(uint count)`: changes the number of items. New ones are empty.
* `void reserve(uint count)`: prepares memory for this number of items without changing the list.
* `void reverse()`: puts the items in the opposite order.
* `int find(const string&in v)` and `int find(int start, const string&in v)`: the position of the first item with this text, or -1. The second form begins at a position.
* `string text()`: the items in one string, for display. This isn't the form that is stored.

The `[]` operator reads or replaces an item, `=` assigns a whole array and `==` compares with one. To use another method of arrays, convert the property to the array itself with `string[]@ items = tags;`. Changes to that array aren't noticed, so set `tags.modified = true` after making some.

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
