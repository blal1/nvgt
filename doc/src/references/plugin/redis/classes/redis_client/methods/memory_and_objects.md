# Memory and objects
Find out how the server stores keys and how much memory they take.

1. `dictionary@ redis_client::object(const string&in subcommand, const string&in key);`
2. `int64 redis_client::memory_usage(const string&in key, int samples = -1);`
3. `string redis_client::memory_doctor();`
4. `dictionary@ redis_client::memory_stats();`

## Arguments:
* const string&in subcommand (1): what to find out, in lowercase. `encoding` is the internal format, `idletime` the number of seconds since the key was last used, `refcount` the number of references, and `freq` how often the key is used.
* const string&in key (1, 2): the key to examine.
* int samples = -1 (2): how many elements of a list, set or hash to measure in order to estimate the total. If it isn't positive the server decides.

## Returns:
* object: a dictionary with a single entry, whose name is the subcommand. It is a string for `encoding` and an int64 for the others. The dictionary is empty if the command failed or the subcommand isn't one of these four.
* memory_usage: the number of bytes that the key and its value take. If the key doesn't exist the number is meaningless, and `last_error` isn't empty.
* memory_doctor: advice from the server on its use of memory, as text.
* memory_stats: figures on the memory of the server, int64 or string. Entries that contain further entries are left out.

## Remarks:
`freq` only works if the server is set to remove the least frequently used keys when its memory is full, and `idletime` only if it isn't.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("score", "1500");
	dictionary@ info = r.object("encoding", "score");
	string encoding;
	if (info.get("encoding", encoding)) println("Encoding: " + encoding); // int
	println("Bytes: " + r.memory_usage("score"));
	println(r.memory_doctor());
	r.del("score");
	r.disconnect();
}
```
