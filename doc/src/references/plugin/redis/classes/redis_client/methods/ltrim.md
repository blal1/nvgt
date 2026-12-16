# ltrim
Trim a list to the specified range.

`bool redis_client::ltrim(const string&in key, int64 start, int64 stop);`

## Arguments:
* const string&in key: the key of the list.
* int64 start: the starting index to keep.
* int64 stop: the ending index to keep (inclusive).

## Returns:
bool: true if successful.

## Remarks:
Elements outside the specified range are removed. This is useful for capping lists to a maximum size.
