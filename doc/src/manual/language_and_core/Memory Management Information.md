# Memory Management Information
What is a handle? What are references? What is the difference between the stack and the heap and when/why should I care? What is a value typed object? What is a primitive datatype, and when should or shouldn't one use the @ character in their code? When should I worry about garbage collection and what even is that? How much is it wise to bother with all this stuff anyway?

If you've been having any such questions or similar, you've come to the right place. This tutorial will attempt to unravel and demystify all of the jargon behind various memory management techniques and structures as well as advice about when/how to use them. The goal is that by the end of this reading, you will have the knowledge to begin developing confidence particularly in the usage of handles and references in your games, while also learning a lot of interesting stuff about memory management along the way.

## It's automatic, mostly
One thing to keep in mind when developing games in NVGT is that most of the memory management is done for you automatically. If you are just getting into game creation, you don't need to worry about memorising everything you read in this tutorial from the beginning because NVGT will make as many wise memory management decisions for you as it reasonably can, mostly with the use of reference counting (described below). There are certainly times when you specifically need to direct the compiler especially if you notice your game running slowly or being more abusive to RAM usage than you would like, but truly you can code even a pretty advanced game in NVGT while only knowing a fraction of the knowledge contained in this tutorial.

## Reference counting
Since it's a pretty simple concept though admittedly with a potentially intimidating name and since it's the backbone to most of NVGT's memory management, we'll start by describing the concept of a reference counter.

The problem: If an object instance is created, how do we know when it is safe to destroy it? We don't want to delete the object before the programmer is done using it, after all.

The solution: An integer variable within the class called the reference counter stores the number of references your script maintains to an object. When a new variable is created in your script that references an object, its reference counter increases by 1. When that variable goes out of scope or in some other way gets destroyed/reset, the counter decreases by 1. If the reference counter reaches 0, the object gets destroyed.

As you may have surmised, this does mean that it is possible to create 2 or more variables that actually point to the same object in memory so long as that object uses the reference counting model. For each variable that exists that points to the same object, the reference counter for that object increases. Such variables in NVGT/AngelScript are called handles, and we'll talk about those below in another section of this tutorial.

All AngelScript classes created by the NVGT programmer automatically use reference counting based memory management. As in most cases, the internal reference counter is hidden from the user.

Reference counting is pretty great and simple in many cases, but it has its drawbacks which cause it to not be viable in all situations, particularly with some of the builtin core types NVGT provides. To understand why, let's define a couple of other low level concepts first.

## The stack
Memory allocation can be expensive and slow, and all functions usually require at least a few bytes of memory to do their work, such as to store local variables and other bookkeeping information required for the computer to return to the previous function. If a program were to allocate memory from the system every time a function was called, programs would execute very slowly and RAM modules may meet their end just a bit more quickly. So, how do we execute functions without allocating memory for each call?

The stack is the name for a chunk of memory allocated on program startup intended specifically to keep track of and manage function calls. Rather than allocating 32 bytes of memory from the system needed by a function every time that function is called, we instead use 32 bytes of the already allocated stack to store data for the function call. The only time the operating system actually needs to perform extra memory allocation is if the stack grows larger than what the system initially allocated to the process, in which case more memory is allocated to make it larger.

The stack used by your script functions belongs to the script engine, and by default NVGT sets no limit to its size. A function that calls itself forever therefore keeps using more memory until the program fails. If you suspect such an error, set `scripting.max_call_stack_size` in a configuration file or with `#pragma config` (see Toolkit Configuration): when that many calls are nested, you get the exception "Stack overflow" with the place where it happened.

Though various platforms could have slightly different rules to the following, it works something like this. An integer called the stack pointer keeps track of where on the stack data should next be written, a little like the seekable position pointer of a file object. When a function requiring 32 bytes of memory is called, the stack pointer is subtracted by 32 and any byte between the new position of the stack pointer and the old one from before the function call is designated as safe space for the function to store the data it needs to execute. When the function returns, 32 gets added to the stack pointer thus restoring it to its previous position from before the function call, and any following calls will thus overwrite the stack based memory used by the previous function because instead of reallocating memory over and over from the system per call, we just keep reusing the same already allocated memory over again, which is absolutely spades more efficient. 32 is of course an arbitrary number, all of this magical stack management including determining how much space a function will need on the stack is all done internally for you by the compiler and you rarely to never need to think about these internals, not unless you are, as in this case, trying to learn when reference counted objects and thus handles in AngelScript can and cannot be used.

## The heap
Did you notice one of the major drawbacks to the stack mentioned above? As soon as a function that uses the stack to store a variable returns, that memory is, for all intents and purposes, erased / inaccessible. It may be overwritten at any time. So even though the stack is great for avoiding many small memory allocations when performing calculations and calling functions, it can't actually store any long-term data. As you may see, it's only half the puzzle. So how do we solve this problem and establish long-term data storage?

Enter the heap. It's a memory area like the stack, but with vastly different characteristics. The heap is where most generic in-memory application data is stored. This is because with the heap, the programmer can ask the system to allocate any amount of memory at any time, and then to free/deallocate it at any later time. While it provides a vastly higher amount of flexibility as opposed to the stack (the data you stored on the heap won't disappear as soon as the function that stored it stops executing), it also means that now the programmer is responsible for managing how much memory they allocate and how well they use it. Unless you are very careful, misuse of the heap can make your program run slower than you'd like, or even introduce memory leaks because unless explicitly told, the system will not free any memory allocated on the heap until the entire program exits.

Remember though that memory allocation, especially in a way where the intricate low level internals of it are hidden from the programmer, is slow. If it wasn't, we might not need structures like the stack to perform fast calculations. Internally it's a complicated, clever and extensive system that manages the heap. A programmer can ask the system to allocate 30MB of memory on the heap and appear to get a nice, contiguous 30MB buffer that they can do what they like with. But internally, the system has potentially done a lot of magic to allocate that 30MB of RAM. Maybe it checked recently freed memory to see if an equal or larger sized block had been recently discarded and could be reused, it might have to locate enough free memory pages to construct a buffer of the given size, on some operating systems compression might even become involved as portions of the 30MB of data remain unaccessed for increasingly longer periods of time. This author certainly does not claim to be an expert on the subject. It's enough to know that because memory allocation onto the heap is actually quite complicated internally, overuse or misuse of it can be slow.

## Combining the stack and the heap
So on one hand, we can get really fast access to some memory on the stack, but it's limited and temporary as the memory a function uses is rendered unsafe the moment that the function returns. On the other hand we can get easy access to any amount of memory within reason at any time, but it can be significantly slower and involves mechanisms like reference counting or other techniques to make sure that there are neither memory leaks nor objects getting freed before they should be. There is no perfect solution, thus the existence of both.

We can use a somewhat flawed analogy to describe these systems. When thinking of the stack, you could imagine a container of disks or books or other flat items, with each item stacked neatly on top of the other. You can either place a new item on the top, or take one off, both of which are very quick operations. That's all you can do though, the container is too tight for you to magically grab the third item down in the stack without upending the entire container, or program as it were. Where as the heap, you could imagine either as a messy room for simplicity or as the most organized library you have ever seen for technicality. While you can both add and retrieve any item at any time, you first need to either sort through the mess on the floor or follow the organization system to the correct shelf to find it, and you never know when less frequently accessed parts of the library might be packed away into boxes to save space.

So in the end, the stack is where you should perform many small calculations, it's where numbers, vectors and handles are placed, as well as the arguments of functions. The heap on the other hand is where the instances of your classes live, along with either any large hunks of data should be stored, and/or any data where you might need more control over the memory management than what the stack allows for. Both the stack and the heap are very important, but for different reasons.

## Value typed objects
So now that we've taken a short jaunt through one of computing's proverbial low level sewer systems that few people want to think about in depth, let's get some badly needed fresh air and return to a much more comfortable higher level armed with some of that acquired knowledge. We'll make the transition by defining one more term.

AngelScript (the scripting engine NVGT uses) allows the definition/registration of 2 main types of objects internally, or in other words, allows builtin objects to be registered with 1 of 2 memory models. Those are reference typed objects, and value typed objects. A reference typed object is described in various sections regarding reference counting, so for now we'll focus on value typed objects.

Value typed objects are any type of object which is usually created with memory directly on the stack within a function call, or else directly inlined in memory as part of a class. They are always automatically destroyed as soon as the memory containing them is erased, such as when a function is returned or when a class instance containing them is destroyed. New value types cannot be defined by an NVGT script, only in NVGT's own source code: every class that you write is a reference type. Generally we try to avoid registering value typed objects due to the fact that you cannot make a handle to one of them, but for small objects that are created often it saves a memory allocation each time. Generally it's best for an object to be a value type if it is likely to exist for a very short period of time. The biggest takeaway here is that you cannot create handles to certain builtin classes, and the reason is because they are value types that will get destroyed as soon as the memory containing them is freed. You can create handles to reference counted objects containing value typed properties, however.

The value types you are most likely to meet are `string`, `vector`, `quaternion`, `timespan`, `timestamp`, `ref`, `weakref`, `path`, `uri`, `uuid`, `regexp`, `memory_buffer` and the atomic types. Everything you define yourself, as well as arrays, dictionaries, grids, sounds, timers, files, and the random number generators, are reference types and support handles. If you write `string@ s;`, the compiler tells you that the type doesn't support handles, so you don't need to learn the list by heart.

## Handles
A handle, in short, is a variable that points to any reference counted object instance that has been allocated on the heap. A handle itself is not really an object per se (though it may exist as such on some internal level), it is only a variable that points to one. You can have as many handles to the same object as you want, and every time a handle is created, the reference counter for that object increases. When a handle is destroyed, the reference counter for the object it points to decreases by 1. If the object's reference counter reaches 0, the object is destroyed. Handles themselves behave like value types, meaning they exist directly on the stack or inlined within the memory of a class. So that means when a class instance containing a handle as a property gets destroyed, that handle contained therein automatically gets destroyed at the same time, causing the reference counter of any object it pointed to to be consequently decremented. Similarly any handles created as variables in a function are destroyed when that function returns, as the handles themselves exist on the stack even though the object the handle points to does not.

A handle is declared using the @ character following a class type. For example if I want to create a handle to a sound object, I can create a variable like this.
```
sound@ snd = null;
```
And can then do @snd = sound(); to assign the handle to point to a new sound object at any time or @snd = existing_sound; to similarly cause the handle to point to an existing sound object.

Hold up though, let's talk about this = null part, because that is important. Remember, a handle is not an object, it is only a pointer to an object. This means that the handle can actually point at nothing, or null, when it is waiting to be assigned to. This is also what a new handle contains if you don't give it a value. It can be set to null at any time, which will decrement the reference counter of the object it used to point to while keeping the handle around, now not pointing to anything, waiting for reassignment. Why is this important? Well, what happens if we try executing the following code while the snd handle is set to null?
```
snd.load("test.ogg");
```
We get the exception "Null pointer access"! The engine does not know what to do in this case because you have instructed it to call the load method on a theoretical sound object, but without giving the engine an actual sound object to call the method on! For this reason, it is always important to ensure that an object handle you are about to access is not null. This is particularly important when functions return handles to objects, as the function could decide to return null.
```
if (snd is null) alert("oops", "no sound object associated with this handle");
else snd.load("test.ogg");
```

### Comparing and assigning handles
A handle can be used in two ways: sometimes you mean the handle itself, and sometimes the object it points to. To see the difference, consider this program.
```NVGT
#pragma console

class example {
	int number;
	example(int number = 0) { this.number = number; }
	bool opEquals(const example &in other) const { return number == other.number; }
}

void main() {
	example@ a = example(5);
	example@ b = example(5);
	println(a == b); // true: opEquals says that the objects have equal contents.
	println(a is b); // false: they are two different objects.
	b = example(7); // Copies the contents of the new object into the one b points to.
	println(b.number); // 7
	@b = a; // Now b points to the same object as a.
	println(a is b); // true
	b.number = 9;
	println(a.number); // 9
}
```

In short:

* `a = b` works on the objects: the contents of b are copied into the object that a points to, by calling `opAssign` if the class has it. If a is null, you get a null pointer exception.
* `@a = b` works on the handle: a now points to the same object as b, and nothing is copied.
* `a == b` compares the objects by calling `opEquals`. If the class doesn't have that method, this doesn't compile. If a is null, you get a null pointer exception.
* `a is b` compares the handles: it is true if both point to the same object. `a !is b` is the opposite. `@a == @b` means the same as `a is b`.

To find out whether a handle is null, write `a is null` or `a !is null`. You will also often see `@a == null` and `@a != null` in existing code, which do the same. Even `a == null` is safe, because the compiler knows that comparing with null can only be about the handle.

When you declare a handle with a value, as in `example@ a = b;`, the handle itself is always meant, so no second `@` is needed. The same goes for arguments passed to a function that expects a handle, and for `return`.

## References
While handles are for pointing to objects on the heap, references are a different concept primarily used in function parameters. References allow you to pass data to a function in a way that lets the function either read from, write to, or both read and write to the original variable without making a copy of it.

AngelScript provides three reference modifiers for function parameters: `&in`, `&out`, and `&inout`.

### &in References
An `&in` reference passes data into a function. Together with `const`, the function promises not to change the value, and can therefore work directly with the caller's data instead of making a copy. This is useful for large objects like strings.
```NVGT
void greet(const string&in name) {
	screen_reader_speak("Hello, " + name + "!", false);
}

void main() {
	string player_name = "Alice";
	greet(player_name); // No copy of the string is made.
}
```

The `const` matters. With `string&in name` alone, the function is allowed to change its parameter, so it has to receive its own copy, and you gain nothing over a normal `string name` parameter. Changes to that copy never reach the caller. For primitive types like int or float there is no benefit in using `&in` at all.

### &out References
An `&out` reference is used when a function needs to give back a value through a parameter. The value that the caller's variable had before isn't passed in. For numbers and booleans the parameter contains garbage at first, so make sure that the function assigns it in every case.
```NVGT
bool parse_coordinate(const string&in text, int&out x, int&out y) {
	x = 0;
	y = 0;
	string[] parts = text.split(",");
	if (parts.length() != 2) return false;
	x = parse_int(parts[0]);
	y = parse_int(parts[1]);
	return true;
}

void main() {
	int player_x, player_y;
	if (parse_coordinate("5,10", player_x, player_y)) {
		screen_reader_speak("Position: " + player_x + ", " + player_y, false);
	}
}
```

This pattern is common when a function needs to return multiple values or when the return value is used for success/failure indication. If you aren't interested in one of the outputs, pass the word `void` in its place.

### &inout References
An `&inout` reference allows the function to both read the initial value and modify it. A plain `&` means the same. The caller must supply a variable, an array element or a property, and not a fixed value such as 50.
```NVGT
void double_score(int&inout score) {
	score = score * 2;
}

void main() {
	int player_score = 50;
	double_score(player_score);
	screen_reader_speak("Score: " + player_score, false); // 100
}
```

NVGT accepts this for numbers and strings too, while plain AngelScript, and BGT, allow it only for objects. The price is that you must not destroy the original in the meantime. If you pass an array element by reference, don't let the function resize that array.

### Handles vs References: When to Use Which
* Use **handles** when you need to store a reference to an object that persists beyond a function call, when you need nullable references (pointing to nothing), or when storing objects in arrays or class properties.
* Use **references** in function parameters when you want to avoid copying data, need to modify the caller's variable, or need to return multiple values from a function.

## Weak References
Sometimes you need to reference an object without keeping it alive. This is where weak references come in. A weak reference allows you to observe an object without increasing its reference count, meaning the object can still be destroyed even while weak references to it exist.

NVGT provides `weakref<T>` and `const_weakref<T>` for this purpose.
```NVGT
#pragma console

class enemy {
	string name;
	enemy(string name) { this.name = name; }
}

void report(weakref<enemy> &in observer) {
	enemy@ e = observer.get(); // A normal handle, for as long as this function runs.
	if (e is null) println("The enemy no longer exists.");
	else println("The enemy is called " + e.name + ".");
}

void main() {
	enemy@ goblin = enemy("Goblin");
	weakref<enemy> observer(goblin);
	report(observer); // The enemy is called Goblin.
	@goblin = null; // This was the only real handle, so the object is destroyed.
	report(observer); // The enemy no longer exists.
}
```

The `get()` method returns a handle to the object if it still exists, or null if the object has been destroyed. Always check for null before using the returned handle! Remember also that the handle you receive is a normal one: as long as you keep it in a variable, it keeps the object alive.

Weak references are particularly useful for:
* Observer patterns where observers shouldn't keep observed objects alive
* Caches that shouldn't prevent cached objects from being freed
* Breaking circular references (see next section)

## Circular References and the Garbage Collector
Reference counting has one major weakness: circular references. A circular reference occurs when two or more objects reference each other, forming a cycle. Even when no external code references these objects, their reference counts never reach zero because they keep each other alive.
```NVGT
class node {
	string name;
	node@ next;  // Points to the next node
	node@ prev;  // Points to the previous node (creates a cycle!)
	
	node(string n) { name = n; }
}

void create_cycle() {
	node@ a = node("A");
	node@ b = node("B");
	
	// Create a circular reference
	@a.next = b;
	@b.prev = a;
	
	// When this function ends:
	// - 'a' goes out of scope, but node A still has refcount 1 (from b.prev)
	// - 'b' goes out of scope, but node B still has refcount 1 (from a.next)
	// Reference counting alone will never free them.
}
```

For this reason AngelScript includes a garbage collector, which looks for groups of objects that only refer to each other and destroys them.

This has a consequence for all classes that could take part in such a group. These are the classes with a property that can refer to other objects of your script: a handle to a class or an interface, a function handle, a dictionary, an `any`, or an array or another class that contains one of these. The collector keeps track of each object of such a class, so it isn't destroyed at the moment when its last handle disappears, but shortly after, when the collector notices. That happens at the latest during `garbage_collect()`, and otherwise when the collector works by itself or when the script creates another object of this kind. Until then, a weak reference still returns the object, and its destructor hasn't run.

Objects of other classes, for example with only numbers, strings, sounds and arrays of numbers, are destroyed immediately. The same is true if the handles of a class only refer to classes that are marked `final` and have no such properties themselves.

If something must happen at a certain moment, such as a sound that must stop, don't leave it to the destructor of a class with such properties, but write a method for it and call that.

The `garbage_collect_mode` property controls when it works:

* Mode 1: only when you call `garbage_collect()`
* Mode 2: a little at a time while your script is inside `wait()`. This is the default.
* Mode 3: in a background thread

In mode 2 this only happens while your game has a window. A script without one, such as a console program, must call `garbage_collect()` itself if it creates circular references. In all modes, a few objects are also examined each time the script creates an object that the collector must keep track of.

In modes 2 and 3 the collector takes very small steps, so it can take many of them until a particular group of objects is found and destroyed. It never does a full cycle on its own. The property `garbage_collect_auto_frequency` only controls how often it does one step more than usual: every 300000 milliseconds (5 minutes) by default. Values below 2000 or above 86400000 (one day) are ignored.

You can also start it yourself:
```
garbage_collect(false); // Do one small step.
garbage_collect(); // Do a full cycle. The same as garbage_collect(true).
```

In modes 1 and 2 the call returns when the full cycle is done, which can take a noticeable moment if there are very many objects. A good time for it is therefore between two levels, when nothing is moving.

In mode 3 there is no full cycle. `garbage_collect()` then only makes the background thread do its next additional step early, and `garbage_collect(false)` does nothing. To force a full cycle, set `garbage_collect_mode` to 1 or 2 first.

For most games, the default mode works well.

### Avoiding Circular References
The best solution to circular references is to design your data structures to avoid them when possible:

1. **Use weak references for back-pointers**: If object A strongly references B, have B use a weak reference back to A.
```NVGT
class child {
	weakref<parent> my_parent;  // Weak reference prevents cycle
}
class parent {
	child@ my_child;  // Strong reference is fine
}
```

2. **Clear references explicitly**: Before destroying a structure with cycles, manually set the circular references to null.
```
void destroy_linked_list(node@ head) {
	while (head !is null) {
		node@ next = head.next;
		@head.prev = null;  // Break the cycle
		@head.next = null;
		@head = next;
	}
}
```

3. **Use arrays instead of linked structures**: For many use cases, a simple array is cleaner and has no cycle issues.

## Destructors
When an object is destroyed (either because its reference count reached 0 or the garbage collector cleaned it up), its destructor is called. A destructor is a special method that runs cleanup code before the object's memory is reclaimed.

Destructors are declared with a tilde (~) followed by the class name:
```NVGT
#pragma console

class level {
	string name;
	level(string name) {
		this.name = name;
		println(name + " begins.");
	}
	~level() { println(name + " is cleaned up."); }
}

void main() {
	level@ current = level("The cave");
	@current = null; // The last handle is gone: "The cave is cleaned up."
	level forest("The forest");
	println("End of main.");
} // Here the forest is cleaned up.
```

You need a destructor less often than you might think. The properties of an object are released together with it, so a sound stops being used and a file is closed without any code from you, provided that nothing else holds a handle to them.

Important notes about destructors:
* Destructors cannot take parameters
* You cannot call a destructor manually; it's called automatically
* If an exception leaves a destructor, the rest of the destructor doesn't run, and the program goes on without any message. If the code in it could fail, put it into a `try` block, so that you can find out about the problem.
* When an object is collected by the garbage collector (not regular reference counting), there's no guarantee when the destructor will run. This concerns all classes that could be part of a circular reference, as described above.
* If a destructor changes an array that the object is just being removed from, it already sees the array without the object
* Use a destructor when destroying the object must have an effect elsewhere, for example to remove a sound from a sound pool or to write a log entry

## Practical Best Practices and Common Pitfalls

### Best Practice 1: Initialize Handles Explicitly to Null or a Valid Object
Uninitialized handles default to `null`, so calling a method on them throws a null pointer access exception. Making the initial state explicit improves clarity:
```
// Bad - handle is null when dereferenced
sound@ snd;
snd.load("test.ogg");  // Null pointer exception!

// Good - explicit initialization before use
sound@ music = null; // To be filled later.
sound@ step = sound(); // Ready to use.
```

### Best Practice 2: Always Check for Null Before Using Handles
Especially when receiving handles from functions or arrays.
```
enemy@ target = find_nearest_enemy();
if (target !is null) {
	target.take_damage(10);
}
```

### Best Practice 3: Choose Value vs Handle Parameters Wisely
For small primitive types (int, float, bool), pass by value:
```
void set_volume(int volume) { }  // Fine for primitives
```

For strings and objects, use references to avoid copies:
```
void process_name(const string&in name) { }  // Efficient, no copy
```

For objects you need to store, use handles:
```
void set_target(enemy@ new_target) { @current_target = new_target; }
```

### Best Practice 4: Manage Game Entity Arrays Safely
When storing game objects in arrays, be careful about removal during iteration:
```
// Dangerous - modifying array while iterating
for (uint i = 0; i < enemies.length(); i++) {
	if (enemies[i].is_dead()) {
		enemies.remove_at(i);  // Bug! Skips the next enemy
	}
}

// Safe - iterate backwards when removing
for (int i = enemies.length() - 1; i >= 0; i--) {
	if (enemies[i].is_dead()) {
		enemies.remove_at(i);  // Safe! No elements are skipped
	}
}

// Alternative - mark for deletion, then remove later. Until then, everything that
// uses the array must expect null handles. This only works if the array holds handles.
for (uint i = 0; i < enemies.length(); i++) {
	if (enemies[i].is_dead()) {
		@enemies[i] = null;  // Mark as null
	}
}
for (int i = enemies.length() - 1; i >= 0; i--) {
	if (enemies[i] is null) enemies.remove_at(i);
}
```

### Best Practice 5: Be Aware of Scope
Variables disappear at the end of the block in which they were declared. If a variable held the last reference to an object, the object is destroyed at that moment, or a little later if it is an object that the garbage collector keeps track of. The typical victim is a sound that is stopped as soon as it begins:
```
void play_effect(string filename) {
	sound s;
	s.load(filename);
	s.play();
} // s disappears here, and the sound with it.
```

Keep the object somewhere that lasts, such as a global variable, a property or an array, or use a sound pool.

Returning a local object is not a problem, since the returned handle keeps it alive. The following is correct:
```NVGT
sound@ load_effect(string filename) {
	sound s;
	if (!s.load(filename)) return null;
	return s;
}
```

### Common Pitfall: Null Pointer Access
The most common error when working with handles:
```
enemy@ target = null;
target.attack();  // Exception: Null pointer access
```

Always check: `if (target !is null) target.attack();`

### Common Pitfall: Forgetting @ When Assigning Handles
```
enemy@ e1 = enemy("Goblin");
enemy@ e2;

e2 = e1;   // Copies e1 into the object that e2 points to. Here e2 is null, so this is an exception.
@e2 = e1;  // Makes e2 point to the same object as e1
```

Use `@` when you want to manipulate the handle itself, not the object.

### Common Pitfall: Circular References in Game Objects
Parent-child relationships are especially prone to this:
```
// Dangerous
class inventory_item {
	player@ owner;  // Strong reference back to player
}
class player {
	inventory_item@[] items;  // Player has items, items have player = cycle!
}

// Better - use weak reference for back-pointer
class inventory_item {
	weakref<player> owner;  // Weak reference, no cycle
}
```

## Conclusion
Memory management might seem complex at first, but understanding these concepts will make you a better programmer and help you write more efficient games. Remember:

* Reference counting handles most memory management automatically
* Handles point to objects; references pass data to functions
* Watch out for circular references; use weak references when appropriate
* The garbage collector cleans up cycles, but preventing them means that objects are destroyed at a predictable time
* Always check handles for null before use
* When in doubt, keep it simple - NVGT's defaults work well for most games
