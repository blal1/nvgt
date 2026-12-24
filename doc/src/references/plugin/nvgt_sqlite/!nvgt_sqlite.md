# nvgt_sqlite
The nvgt_sqlite plugin lets your scripts use SQLite, a database engine that keeps a whole database in a single file and needs no server. It suits data that is too much, or too connected, for a settings file, such as the accounts and items of an online game.

To activate it, add the following line to your script:

`#pragma plugin nvgt_sqlite`

The plugin provides 2 things that you can use separately:

* The `sqlite3` class is a connection to a database, and `sqlite3statement` is a prepared SQL statement. Include `sqlite3constants.nvgt` for the names of result codes and flags. You need to know the SQL language to use these. The db_props.nvgt include builds upon them and avoids most of the SQL.
* The `sqlite_pack` class is a pack file, a container for the sounds and other files of your game, that is stored as an SQLite database. It needs no SQL.

## Requirements
A compiled game contains one library, nvgt_sqlite, which includes SQLite. On computers with an Intel or AMD processor, the processor must support AVX instructions, and on Linux and macOS also AES. This is true of nearly all computers made since 2012, except for some very cheap ones.

All methods wait until the database has done its work. If a query takes long, run it in another thread so that your game doesn't stop. Open a separate `sqlite3` object in each thread. Sharing one mixes up results such as `get_last_error_text()`.

SQLite is in the public domain. For encryption the plugin uses SQLite3 Multiple Ciphers by Ulrich Telle, which is under the MIT license. This license requires that you include its copyright notice and text with your game. It's in the file 3rd_party_licenses.html that comes with NVGT, as are the notices of the code that SQLite3 Multiple Ciphers contains.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	// ":memory:" is a database that only exists in memory. Use a filename to keep the data.
	if (db.open(":memory:") != SQLITE_OK) {
		println("Failed to open the database: " + db.get_last_error_text());
		return;
	}
	db.execute("CREATE TABLE IF NOT EXISTS players (id INTEGER PRIMARY KEY, name TEXT NOT NULL, score INTEGER DEFAULT 0)");
	// Use a statement with parameters for values, never build SQL out of text that a player typed.
	sqlite3statement@ insert = db.prepare("INSERT INTO players (name, score) VALUES (?, ?)");
	string[] names = {"Alice", "Bob"};
	int[] scores = {1500, 2300};
	for (uint i = 0; i < names.length(); i++) {
		insert.bind_text(1, names[i]);
		insert.bind_int(2, scores[i]);
		if (insert.step() != SQLITE_DONE) println("Insert failed: " + db.get_last_error_text());
		insert.reset();
	}
	sqlite3statement@ query = db.prepare("SELECT name, score FROM players ORDER BY score DESC");
	while (query.step() == SQLITE_ROW)
		println(query.column_text(0) + ": " + query.column_int(1));
	db.close();
}
```
