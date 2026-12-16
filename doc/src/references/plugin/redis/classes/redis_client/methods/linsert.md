# linsert
Insert an element before or after another element in a list.

`int64 redis_client::linsert(const string&in key, const string&in before_after, const string&in pivot, const string&in value);`

## Arguments:
* const string&in key: the key of the list.
* const string&in before_after: "BEFORE" or "AFTER".
* const string&in pivot: the element to find.
* const string&in value: the value to insert.

## Returns:
int64: the length of the list after the insert, or -1 if the pivot was not found.
