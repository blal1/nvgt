# create_coroutine
Create a coroutine, a function that takes turns with the rest of your code.

`void create_coroutine(coroutine@ func, dictionary@ args);`

## Arguments:
* coroutine@ func: the function to run, which must have the signature `void name(dictionary@ args)`. If it is null, nothing happens.
* dictionary@ args: passed to the function. It can be null if the function needs no arguments.

## Remarks:
The function doesn't start right away. It joins the other coroutines, and runs for the first time when its turn comes after a call to `yield()`. From then on it runs until it calls `yield()` itself, or until it returns, at which point the coroutine is finished.

Coroutines that have not finished when main returns continue to run until they have.

An exception that isn't caught ends the coroutine without any message, while the rest of the program continues. If a coroutine seems to stop for no reason, put its code in a try block and output `get_exception_info()` in the catch block.

Coroutines run one at a time, so unlike threads they need no locks. The concurrency tutorial compares the two and explains when to use which.

## Example:
```NVGT
#pragma console
void count(dictionary@ args) {
	string name = string(args["name"]);
	for (int i = 1; i <= 3; i++) {
		println(name + " counts " + i);
		yield();
	}
}

void main() {
	create_coroutine(count, {{"name", "Alice"}});
	create_coroutine(count, {{"name", "Bob"}});
	for (int i = 0; i < 4; i++) yield(); // Alice and Bob take turns.
	println("Both are done.");
}
```
