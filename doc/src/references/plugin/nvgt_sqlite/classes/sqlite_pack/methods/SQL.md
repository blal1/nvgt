# exec, prepare
Run SQL on the database of the pack.

1. `dictionary@[]@ sqlite_pack::exec(const string&in sql);`
2. `sqlite3statement@ sqlite_pack::prepare(const string&in statement, const bool persistant = false);`

## Arguments:
* const string&in sql, const string&in statement: the SQL to run.
* const bool persistant = false: a hint for SQLite that you will keep the statement for a long time.

## Returns:
1. dictionary@[]@: the rows of the result. Each is a dictionary with the names of the columns as keys. All values are strings, and NULL becomes the text "NULL".
2. sqlite3statement@: a statement for which you can bind values, see the documentation of that class.

## Remarks:
Both throw an exception if the SQL contains an error.

The files are in the table pack_files, with the columns file_name and data. You can add tables of your own to store other things in the pack.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite

void main() {
	sqlite_pack pack;
	pack.create("example.pack");
	pack.add_memory("a.txt", "short", true);
	pack.add_memory("b.txt", "a longer text", true);
	dictionary@[]@ rows = pack.exec("SELECT file_name, length(data) AS size FROM pack_files ORDER BY size DESC");
	for (uint i = 0; i < rows.length(); i++)
		println(string(rows[i]["file_name"]) + " has " + string(rows[i]["size"]) + " bytes");
	pack.close();
	file_delete("example.pack");
}
```
