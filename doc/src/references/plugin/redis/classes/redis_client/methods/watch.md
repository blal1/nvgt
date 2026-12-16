# watch
Watch keys for changes during a transaction.

```nvgt
bool redis_client::watch(const string&in key);
bool redis_client::watch(string[]@ keys);
```

## Arguments:
* const string&in key: a key to watch (single key overload).
* string[]@ keys: an array of keys to watch (multiple keys overload).

## Returns:
bool: true if successful.

## Remarks:
If any watched key is modified by another client before EXEC is called, the transaction will be aborted (exec() returns null). Use unwatch() to clear all watched keys.
