# rewind_ms
Move the cursor backward by a specified number of milliseconds.

`bool rewind_ms(int amount);`

## Arguments:
* int amount: the number of milliseconds to rewind.

## Returns:
bool: true on success, false on failure.

## Remarks:
This method works like `rewind()` but specifies the amount in milliseconds rather than beats.
