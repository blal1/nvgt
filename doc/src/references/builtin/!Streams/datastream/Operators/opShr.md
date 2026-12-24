# opShr
Read a value with the `>>` operator.

`datastream& opShr(T&out value);`

## Arguments:
* T&out value: a variable that receives the value. T can be int8, uint8, int16, uint16, int, uint, int64, uint64, float, double or string.

## Returns:
datastream&: the stream itself, so that several values can be read in the same statement.

## Remarks:
This does the same thing as the read function for that type, such as read_int for an int and read_string for a string. The type of the variable decides what is read, so it must be the type that was written.

There is no version for bool. Read a uint8 and compare it with 0 instead.

Check the fail property after reading. It is enough to do it once at the end, since every read that follows a failed one fails too.

## Example:
```NVGT
void main() {
	datastream ds;
	ds << "Alex" << 75;
	ds.seek(0);
	string name;
	int health;
	ds >> name >> health;
	if (ds.fail) alert("Error", "The data is incomplete.");
	else alert("example", name + " has " + health + " health."); // Displays "Alex has 75 health."
}
```
