# instant_save
Whether the file is saved each time you write a value. The default is true.

`bool settings::instant_save;`

## Remarks:
If you set this to false, call `dump()` or `close()` to save the data. This is useful if you write many values at once.
