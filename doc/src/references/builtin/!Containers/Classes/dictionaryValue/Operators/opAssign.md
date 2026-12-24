# opAssign
Store a value, using the = operator.

1. `dictionaryValue& dictionaryValue::opAssign(const ?&in value);`
2. `dictionaryValue& dictionaryValue::opAssign(int64 value);`
3. `dictionaryValue& dictionaryValue::opAssign(double value);`
4. `dictionaryValue& dictionaryValue::opAssign(const dictionaryValue&in other);`

## Arguments:
* value (1 to 3): the value to store.
* const dictionaryValue&in other (4): another dictionaryValue, whose content is copied.

## Returns:
dictionaryValue&: this value.

## Remarks:
Whole numbers of every size are stored as int64, and numbers with a fraction as double. An object is copied, even if you assign a handle to it. To store a handle, use opHndlAssign.

## Example:
```NVGT
void main() {
	dictionary scores;
	scores["Ada"] = 10;
	scores["Bob"] = scores["Ada"];
	scores["Ada"] = 20; // Doesn't change Bob's score.
	alert("Scores", int(scores["Ada"]) + " and " + int(scores["Bob"])); // 20 and 10
}
```
