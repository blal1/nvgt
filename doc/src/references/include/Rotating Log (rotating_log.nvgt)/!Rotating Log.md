# Rotating Log (rotating_log.nvgt)
This include writes log files of a limited size. When a file is full, it is renamed and a new one begins, and the oldest is deleted. This is made for programs that run for a long time, such as game servers, and for logs that several threads write to. The logger.nvgt include has neither of these, but it can write a header and a footer.

## Example
```NVGT
#include "rotating_log.nvgt"

rotating_log server_log("server.log", 1024 * 1024, 5);

void main() {
	server_log.info("Server started");
	server_log.level = LOG_LEVEL_DEBUG;
	server_log.debug("Only written because of the level");
	if (!server_log.error("Something went wrong")) alert("Error", "Cannot write the log.");
}
```

The file then contains lines such as `2026-12-25 14:03:12.345 INFO Server started`.

## rotating_log
`rotating_log(const string&in filename, uint64 max_size = 1048576, uint old_files = 5);`

* filename: the file to write. If it exists, new entries are added to its end. It is opened with the first entry.
* max_size: the size in bytes at which a new file begins, or 0 for no limit. A single entry that is larger is still written as a whole.
* old_files: how many older files to keep. With server.log, server.log.1 is the most recent of them and server.log.5 the oldest.

### Methods
* `bool log(log_level entry_level, const string&in text);` Writes an entry. Returns false if that fails, and true if the entry was written or is not important enough.
* `bool debug(const string&in text);`, `bool info(const string&in text);`, `bool warning(const string&in text);` and `bool error(const string&in text);` do the same with a fixed level.
* `void flush();` Makes sure that all entries are on the disk.
* `void close();` Closes the file. The next entry opens it again.

### Properties
* `log_level level`: less important entries are ignored, LOG_LEVEL_INFO by default. LOG_LEVEL_NONE turns the log off.
* `log_level flush_level`: entries of at least this level are on the disk before the call returns, LOG_LEVEL_WARNING by default. The others can be lost if the program crashes. Use LOG_LEVEL_DEBUG to lose nothing, which makes each entry slower.
* `string filename` (read-only).

## log_level
From the least to the most important: `LOG_LEVEL_DEBUG`, `LOG_LEVEL_INFO`, `LOG_LEVEL_WARNING`, `LOG_LEVEL_ERROR` and `LOG_LEVEL_NONE`, which is not meant for entries.

## Remarks
All methods can be called on any thread. Use only one object for each file, as 2 of them would rename it under each other.

If the text of an entry contains line breaks, the lines that follow begin with a tab. Every line that begins with a date is therefore a real entry, even if a player sends a chat message that looks like one.

If a file can't be renamed because another program has it open, the log continues in the same file and tries again with the next entry.
