# retrieve
Fetch the value from an any object and store it in a variable.

1. `bool any::retrieve(?&out result) const;`
2. `bool any::retrieve(int64&out result) const;`
3. `bool any::retrieve(double&out result) const;`

## Arguments:
* result: the variable that the value should be copied into. To retrieve a handle, put an @ before it.

## Returns:
bool: true if successful, false if the variable supplied is of the wrong type or nothing has been stored.

## Remarks:
Whole numbers and numbers with a fraction are converted into each other. A whole number can also be retrieved into a variable of an enum type, since this is how enums are stored. All other types must match exactly. After a failure, the content of the variable is undefined.

## Example:
```NVGT
void main() {
	any value = 12;
	string text;
	double number;
	if (!value.retrieve(text)) alert("String", "It isn't a string.");
	if (value.retrieve(number)) alert("Number", number); // 12
}
```
