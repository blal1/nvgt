# clear
Removes all values.

`bool settings::clear(bool completely = true);`

## Arguments:
* bool completely = true: true to delete the file as well, false to only empty the data in memory.

## Returns:
bool: true on success, false if the object isn't active or there was no file to delete.

## Remarks:
The object stays active, so you can write new values right away.
