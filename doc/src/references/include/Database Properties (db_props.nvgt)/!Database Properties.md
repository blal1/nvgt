# Database Properties
This include provides a high-level object-oriented wrapper for SQLite3 databases. You describe a table as a class whose properties are the columns, and each object of the class is a row.

A property is read from the database the first time you use it, and changes are only written when you call `commit()`.

The include needs the nvgt_sqlite plugin, so your program needs both of these lines:

`#pragma plugin nvgt_sqlite`

`#include "db_props.nvgt"`

## Example

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

// Define a user class that maps to a database table
class user : database_object {
	database_int id("id", "auto");
	database_string username("username");
	database_string email("email");
	database_int score("score", 0);

	user(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "users", "id");
		postconstruct(s);
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	// Create a new user
	user u(db);

	// Create the table from the schema
	db.execute(u.schema);

	// Set properties
	u.username = "player1";
	u.email = "player1@example.com";
	u.score = 100;

	// Save to database
	if (u.commit()) {
		println("User saved with ID: " + u.id);
	}

	// Modify and save again
	u.score += 50;
	u.commit();

	println("Score is now: " + u.score);
}
```

## Property Types
* `database_string`: text or binary data
* `database_int`: integers, including an id that the database chooses
* `database_double`: floating-point numbers
* `database_bool`: boolean values (stored as INT8)
* `database_list`: string arrays (stored as one blob with a separator between the items)

## Remarks
Declare each property in the class itself, with its constructor arguments, as in `database_int score("score", 0);`. The property classes have no default constructor, so a declaration without arguments doesn't compile. Each property adds itself to the object that is being created, which is why they must not be created anywhere else.

When extending `database_object`, call `super` first in your constructor and `postconstruct(s)` last. If you pass it a statement that has just returned a row, the object is filled with the values of that row.

## Loading rows
There are 2 ways to get an object for a row that already exists:

* Run a query and pass the statement to the constructor of your class, as shown in the documentation of `postconstruct`. Do this if you want to change the row.
* Create an object, set its primary column, then read the other properties. Each one is fetched by a query of its own when you first use it. Such an object is still considered new, so `commit()` would try to insert it as another row.

The `schema` property generates a CREATE TABLE statement based on your defined properties, making it easy to set up tables that match your class structure.

The objects and the database they use aren't protected against use from several threads at once. Constructing an object uses a global variable, so create the objects in one thread or protect this with a mutex.
