# array
This container stores a resizable list of elements that must all be the same type. In this documentation, "T" refers to the dynamic type that a given array was instanciated with.
1. `T[]();`
2. `array<T>();`
3. `T[](uint length);`
4. `T[](uint length, const T&in value);`

## Arguments (3 and 4):
* uint length: the initial number of items in the array.
* const T&in value (4): the value that every item receives. Without it, items are set to their default value: 0 for numbers, false for booleans, null for handles, and a newly constructed object for other types.

## Remarks:
Items in an array are accessed using what's known as the indexing operator, that is, `arrayname[index]` where index is an integer specifying what item you wish to access within the array. The biggest thing to keep in mind is that unlike many functions in NVGT which will silently return a negative value or some other error form upon failure, arrays will actually throw exceptions if you try accessing data outside the array's bounds. Unless you handle such an exception with a try/catch block, this results in an unhandled exception dialog appearing where the user can choose to copy the call stack before the program exits. The easiest way to avoid this is by combining your array accesses with healthy usage of the array.length() method to make sure that you don't access out-of-bounds data in the first place.

Data in arrays is accessed using 0-based indexing. This means that if 5 items are in an array, you access the first item with `array[0]` and the last with `array[4]`. If you are a new programmer this might take you a second to get used to, but within no time your brain will be calculating this difference for you almost automatically as you write your code, it becomes second nature and is how arrays are accessed in probably 90+% of well known programming languages. A negative index counts from the end, so `array[-1]` is the last item and `array[-2]` the one before it. `array[array.length()]` on the other hand is always out of bounds.

There is a possible confusion regarding syntax ambiguity when declaring arrays which should be cleared up. What is the difference between `array<string> items` and `string[] items` and when should either one be used?

At it's lowest level, an array is a template class, meaning it's a class that can accept a dynamic type `(array<T>)`. This concept also exists with the grid, async, and other classes in NVGT.

However, AngelScript provides a convenience feature called the default array type. This allows us to choose just one template class out of all the template classes in the entire engine, and to make that 1 class much easier to declare than all the others using the bracket syntax `(T[])`, and this array class happens to be our chozen default array type in NVGT.

Therefore, in reality `array<T>` and `T[]` do the exact same thing, it's just that the first one is the semantically correct method of declaring a templated class while the latter is a highly useful AngelScript shortcut. So now when you're looking at someone's code and you see a weird instance of `array<T>`, you can rest easy knowing that you didn't misunderstand the code and no you don't need to go learning some other crazy array type, that code author just opted to avoid using the AngelScript default array type shortcut for one reason or another.

You can also create an array using braces, like this:

`T[] a = {item1, item2, item3};`

Where the compiler can't know the type, for example when storing an array in a dictionary, write the type before the braces: `data["steps"] = int[] = {1, 2, 3};`

Assigning an array to another one copies all items, while a handle, `T[]@`, refers to the same array. Pass arrays to functions by handle unless you want a copy.

While the array compares its own items or copies them, for example during sort, find or an assignment, code of your classes may run, such as opCmp, opEquals or opAssign. This code can read the array but not add or remove items. An attempt throws the exception "The array can't be changed while its elements are being compared or copied".

An array can also hold arrays, as in `int[][] board(8, int[](8));`. If you need a rectangular field, the grid class may be more convenient.

Classes stored in an array by value need a constructor without parameters, since the array creates the objects itself. Arrays of handles, such as `enemy@[]`, don't have this requirement, and their items can be null.

BGT programmers will find the same methods as before. Negative indexes, the second form of the constructor with a value, foreach loops, and the short method names such as size and push_back are additions.

## Example:
```NVGT
void main() {
	int[] scores = {30, 10, 20};
	scores.insert_last(50);
	scores.sort_descending();
	string text;
	foreach (int score : scores) text += score + " ";
	alert("Scores", text); // 50 30 20 10
	alert("Best and worst", scores[0] + " and " + scores[-1]);
	int[] lives(4, 3); // Four items, each of them 3.
	alert("Lives of the last player", lives[3]);
}
```
