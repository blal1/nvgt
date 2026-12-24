# redis_type
Constants for the types of data that a Redis key can hold.

## Values:
* REDIS_TYPE_NONE (0): no type, or unknown.
* REDIS_TYPE_STRING (1): a string.
* REDIS_TYPE_LIST (2): a list.
* REDIS_TYPE_SET (3): a set.
* REDIS_TYPE_ZSET (4): a sorted set.
* REDIS_TYPE_HASH (5): a hash.

## Remarks:
No method of the plugin currently returns or takes these values. redis_client::type() returns the name of the type as a string.
