# scan
Get some of the keys, continuing where an earlier call stopped.

`string[]@ redis_client::scan(int64 cursor, const string&in match = "", int64 count = -1);`

## Arguments:
* int64 cursor: 0 for the first call, and then the number that the previous call returned.
* const string&in match = "": a pattern that the keys must match, as with keys(). If empty, every key matches.
* int64 count = -1: roughly how many keys the server should look at in this call. If it isn't positive the server decides.

## Returns:
string[]@: the cursor for the next call as the first element, followed by the keys that were found. If the call failed, the array is empty.

## Remarks:
Unlike keys(), this lets the server do other work between the calls. Repeat it until the returned cursor is 0. A call may find no keys at all although there are more to come, and the same key can be returned more than once.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	int64 cursor = 0;
	do {
		string[]@ result = r.scan(cursor, "user:*", 100);
		if (result.length() == 0) {
			println("Error: " + r.last_error);
			break;
		}
		cursor = parse_int(result[0]);
		for (uint i = 1; i < result.length(); i++) println(result[i]);
	} while (cursor != 0);
	r.disconnect();
}
```
