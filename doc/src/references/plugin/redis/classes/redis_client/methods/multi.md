# multi
Begin a Redis transaction.

`bool redis_client::multi();`

## Returns:
bool: true if successful.

## Remarks:
The commands that follow are only queued by the server, until exec() carries them all out as one step, without commands of other clients in between. Use discard() to cancel them.

As a queued command has no result yet, the return values of the methods called between multi() and exec() are meaningless, and `last_error` may report an error although everything is fine. The real results are in what exec() returns. For the same reason a value that is needed to decide what to do must be read before multi(), see watch().

If a command fails while the transaction is carried out, the others still take effect. Nothing is undone.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.multi();
	r.set("key1", "value1");
	r.set("key2", "value2");
	r.incr("counter");
	redis_value@ result = r.exec(); // Carries out everything that was queued.
	if (result is null) println("Failed: " + r.last_error);
	else if (result.is_error) println("Failed: " + result.get_string());
	else {
		redis_value@[]@ results = result.get_array();
		for (uint i = 0; i < results.length(); i++) println(results[i].get_string()); // OK, OK and the new value of the counter.
	}
	r.disconnect();
}
```
