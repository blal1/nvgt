# rest_ms
Insert a rest or pause into the music for a specified number of milliseconds.

`bool rest_ms(int ms);`

## Arguments:
* int ms: the number of milliseconds to rest.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `rest()` but specifies the duration in milliseconds rather than beats.
