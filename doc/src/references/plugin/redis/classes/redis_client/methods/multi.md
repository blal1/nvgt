# multi
Begin a Redis transaction.

`bool redis_client::multi();`

## Returns:
bool: true if successful.

## Remarks:
After calling multi(), subsequent commands are queued until exec() is called. Use discard() to cancel the transaction.

## Example:
```nvgt
r.multi();
r.set("key1", "value1");
r.set("key2", "value2");
r.incr("counter");
redis_value@ result = r.exec();  // Execute all queued commands
```
