# opEquals
Tests whether two strings are equal, which allows the operators == and !=.

`bool string::opEquals(const string&in other) const;`

## Arguments:
* const string&in other: the string to compare with.

## Returns:
bool: true if both strings contain exactly the same bytes.

## Remarks:
The comparison is case-sensitive.

## Example:
```NVGT
void main() {
	string answer = input_box("Password", "Speak, friend, and enter:");
	if (answer.lower() == "friend") alert("Gate", "The gate opens.");
	else alert("Gate", "Nothing happens.");
}
```
