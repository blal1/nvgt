# nvgt_sqlite
The nvgt_sqlite plugin provides a wrapper for SQLite, a lightweight, file-based relational database engine. It allows NVGT scripts to create, query, and manage SQLite databases with full support for prepared statements, transactions, and parameterized queries.

SQLite is an excellent choice for storing game data like high scores, player progress, item inventories, settings, and more. It's self-contained, serverless, and requires no configuration.

To activate it, add the following line to your script:

`#pragma plugin nvgt_sqlite`

You'll also want to include the constants file for SQLite return codes:

`#include "sqlite3constants.nvgt"`

The plugin adds these to the script engine:
* The `sqlite3` class for database connections
* The `sqlite3statement` class for prepared statements
* The `sqlite3authorizer` function delegate for authorization callbacks

## Example:
```nvgt
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"
void main() {
	// Create or open a database
	sqlite3@ db = sqlite3("game_data.db");
	if (!db.active) {
		println("Failed to open database: " + db.get_last_error_text());
		return;
	}
	// Create a table
	db.execute("CREATE TABLE IF NOT EXISTS players (id INTEGER PRIMARY KEY, name TEXT NOT NULL, score INTEGER DEFAULT 0)");
	// Insert data using prepared statements (safe from SQL injection)
	sqlite3statement@ stmt = db.prepare("INSERT INTO players (name, score) VALUES (?, ?)");
	if (@stmt != null) {
		stmt.bind_text(1, "Alice");
		stmt.bind_int(2, 1500);
		if (stmt.step() != SQLITE_DONE)
			println("Insert failed: " + db.get_last_error_text());
		stmt.reset();
		stmt.clear_bindings();
		stmt.bind_text(1, "Bob");
		stmt.bind_int(2, 2300);
		stmt.step();
	}
	// Query data
	@stmt = db.prepare("SELECT name, score FROM players ORDER BY score DESC");
	if (@stmt != null) {
		println("Leaderboard:");
		while (stmt.step() == SQLITE_ROW)
			println("  " + stmt.column_text(0) + ": " + stmt.column_int(1));
	}
	// Execute with result array
	string[][] results;
	db.execute("SELECT * FROM players", results);
	println("Found " + results.length() + " players");
	// Clean up
	db.close();
	println("Done!");
}
```
