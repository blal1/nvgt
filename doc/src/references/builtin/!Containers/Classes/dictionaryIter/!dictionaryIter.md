# dictionaryIter
Remembers a position in a dictionary while a foreach loop runs through it.

## Remarks:
Objects of this class are created by dictionary::opForBegin. The class has no methods or properties of its own and can't be created directly. Its only purpose is to be passed to the other methods that a foreach loop uses, see opFor in the dictionary class. Unless you want to run through a dictionary step by step without a foreach loop, you don't need it.

When keys are added to or deleted from the dictionary, the iterator loses its position, and opForEnd returns true from then on. The same goes for a dictionary that the iterator doesn't belong to. In these cases and at the end of the dictionary, opForValue0 and opForValue1 throw an exception and opForNext does nothing.

## Example:
```NVGT
// Go through the dictionary step by step, and stop after two entries.
void main() {
	dictionary d = {{"a", 1}, {"b", 2}, {"c", 3}};
	dictionaryIter@ position = d.opForBegin();
	int fetched = 0;
	while (fetched < 2 and !d.opForEnd(position)) {
		alert(d.opForValue1(position), int(d.opForValue0(position)));
		@position = d.opForNext(position);
		fetched++;
	}
}
```
