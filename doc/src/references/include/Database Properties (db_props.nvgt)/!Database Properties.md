# Database Properties
This include provides a high-level object-oriented wrapper for SQLite3 databases. It allows you to define database objects as classes with typed properties that automatically sync with database tables.

The system uses lazy loading - properties are only retrieved from the database when accessed, and changes are only written when you call `commit()`.

`#include "db_props.nvgt"`

## Example

```NVGT
#include "db_props.nvgt"

// Define a user class that maps to a database table
class user : database_object {
	database_int id;
	database_string username;
	database_string email;
	database_int score;
	
	user(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "users", "id");
		id = database_int("id", "auto");
		username = database_string("username");
		email = database_string("email");
		score = database_int("score", 0);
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
* `database_string`: Text or blob data
* `database_int`: 64-bit integers (supports auto-increment)
* `database_double`: Floating-point numbers
* `database_bool`: Boolean values (stored as INT8)
* `database_list`: String arrays (stored as delimited blob)

## Remarks
When extending `database_object`, always call `postconstruct(s)` at the end of your constructor. This initializes the property tracking system and optionally loads values from a query result.

The `schema` property generates a CREATE TABLE statement based on your defined properties, making it easy to set up tables that match your class structure.
