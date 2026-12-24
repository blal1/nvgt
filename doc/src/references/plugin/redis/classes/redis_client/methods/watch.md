# watch
Watch keys for changes during a transaction.

1. `bool redis_client::watch(const string&in key);`
2. `bool redis_client::watch(string[]@ keys);`

## Arguments:
* const string&in key (1): a key to watch.
* string[]@ keys (2): the keys to watch.

## Returns:
bool: true if successful.

## Remarks:
This is for changes that depend on a value that must be read first. Watch the key, read it, and then make the change with multi() and exec(). If another client has changed the key in the meantime, exec() does nothing, and you can start again. See exec() for how to recognize that.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	// Takes 50 coins from a player, but only if there are enough.
	r.set("player:1:coins", "120");
	bool done = false;
	for (int attempt = 0; attempt < 5 && !done; attempt++) {
		r.watch("player:1:coins");
		int64 coins = parse_int(r.get("player:1:coins"));
		if (coins < 50) {
			r.unwatch();
			println("Not enough coins.");
			break;
		}
		r.multi();
		r.set("player:1:coins", coins - 50);
		redis_value@ result = r.exec();
		if (result is null || result.is_error) break;
		try {
			done = result.get_array().length() == 1;
		} catch {
			println("Somebody else has changed the coins, trying again.");
		}
	}
	println(done ? "Paid." : "Not paid.");
	r.disconnect();
}
```
