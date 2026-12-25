# Subscripting tutorial
Subscripting is the concept of loading external Angelscript code into your game and executing it. This has many applications, including allowing you to make additional levels for your game that aren't directly included, and allowing your game admins to modify how certain items work. This tutorial contains a small example of the basic features of subscripting. We'll go over the ways to load code, find functions, and share methods between the nvgt scripts and your subscripts. For brevity, if I say nvgt code I am talking about the actual .nvgt scripts that are loaded by nvgt.exe and/or compiled. When I say the subscript, I'm talking about the code that the nvgt code is loading (E.G. a shared script in STW).

## Angelscript's Execution Flow
This section will talk just a bit about Angelscript's execution flow as it will help make these concepts a bit clearer. You won't specifically need to remember all of this, but it should give you a bit more of a framework for understanding what you do need to know.

The lowest level of executing an Angelscript is the engine. You don't need to worry about it, because NVGT creates it for you. NVGT only uses one Angelscript engine instance for all scripts, be that nvgt code or subscript code. The engine is where we register all of the c++ functions that nvgt can use, for example `key_pressed` or the string class. The only important note is that these functions are registered with different access masks (allowing you to control what functions subscript code have access to), we'll talk about that later.

The next step of code execution in Angelscript is to tell the engine to start what's known as a module for us. A module is basically a container for code. You feed the module code in as many sections (or files) as you want, then tell the module to build the code, making the module contain compiled bytecode now ready for execution. NVGT itself only uses one module called "nvgt_game", meaning that the "nvgt_game" module contains all the code contained in any .nvgt files that are included. Once the module of code has been compiled, the module is now aware of what functions, classes etc that the code contains. This means we can search for a function by name in a module, then call that function. When subscripting is involved, the nvgt code actually creates a second module at the request of the programmer (you'll see this below). Thus, the subscripting code runs in a different Angelscript module than the nvgt code does, and the most important point of this entire line is that the code in one angelscript module cannot immediately access code in another module. If you start a new module for subscripting, the code in that module will not automatically have access to the variables or functions in the nvgt_game module, unless you explicitly share each one.

## Sharing Code
There are 2 ways to share functions from the nvgt code to the subscript's code. Both have advantages and disadvantages, and unfortunately, neither are perfect. I'll be the first to admit that sharing functions with subscripts is actually the most annoying part of subscripting by far, though it is the type of thing where you set it up once and it's behind you sans any new functions you wish to share. The following are the considerations:

### Shared code
Angelscript does have this concept called shared code. If a module declares something as shared, other modules can easily access it using the "external" keyword in Angelscript. Let's create a small shared class for this example.
```NVGT
shared class person {
	string name;
	int age;

	person(string name, int age) {
		this.name = name;
		this.age = age;
	}
}
```

Now, so long as the top of our subscripting code contains the line
`external shared class person;`
We can successfully create and use instances of the person class in the subscripting code. So this all sounds great, what's the big problem with it? Oh how sad I was when I found out. Basically shared code cannot access non-shared code! Say that the person class shown above had a function in it that accessed a non-shared global variable in the nvgt code called score, the class will now fail to compile because the shared code of the person class cannot access the non-shared variable score. This is a horrifying limitation in my opinion that makes the shared code feature much less intuitive to use. A slight saving grace is that at least non-shared code can call shared code, E.G. non-shared code in the nvgt_game module can make instances of the person class just fine, but the person class (being shared code) can't access, for example, the non-shared list of person objects in your game that the person class wants to add instances of itself to. Luckily, there is a much better option in most cases.

### Imported functions
Angelscript modules provide the concept of importing a function from one module to another. Say you have a non-shared function in your game called `background_update`. If at the top of your subscripting code you include the line
`import void background_update() from "nvgt_game";`
and so long as you make one extra function call after building the module with subscripted code in it (`script_module.bind_all_imported_functions()`), the subscripting code can now successfully call the `void background_update()` function even though it is not shared in the nvgt code. The only disadvantage to this system is that it only works for functions! There is no such ability to say, import a class.

If a subscript calls an imported function that isn't bound, the exception "Unbound function called" is thrown. `bind_all_imported_functions` returns a negative number if it couldn't bind all of them, for example because the game has no function with exactly this declaration, so check its result.

### What is different in a subscript
* The preprocessor doesn't run. Lines such as `#include`, `#pragma` and `#if`, as well as metadata in brackets, are errors. Add each file with `add_section`, and handle special lines yourself before that.
* Which functions of NVGT a subscript can use depends on the access mask of the module, see set_access_mask.
* Global variables get their starting values when you call `reset_globals`. If one of them throws an exception, it returns a negative number.
* If shared code exists in both modules, the declarations of classes and interfaces must be the same. For a shared function, the version that was loaded first is used, even if its body is different.
* Objects that a subscript created stay usable after the module has been discarded, as long as you hold a handle to them.

This all means that you will certainly need to combine these 2 methods of sharing code to share all of what you desire. For example you need to use the shared code feature to share a class interface with the subscripting code, but then since shared code can't access non-shared code, you need to use an imported function to actually retrieve an instance of that class (such as the player object) from the nvgt code.

## Full Example
Below you'll find a complete program that shows how subscripting works, encapsulating all the concepts we've discussed thus far. It has 4 parts, and you can copy it into a file and run it as it is:

1. The code of the game that is shared with the subscript. This is the shared person class, a function to create a person and one to get the list of them.
2. The imports. This is a string of code that is added to the subscript so that whoever writes the subscript doesn't have to import the functions of the game themselves.
3. The subscript itself. In a real game you would load it from a file, for example with `file_get_contents`.
4. The main function, which builds the module and calls the functions in it.

```NVGT
#include "nvgt_subsystems.nvgt" // To limit the subscript's access to certain nvgt core functions.

// Part 1, the code shared with the subscripts.

// A global array for person objects.
person@[] people; // Shared code can't access global variables, so this array can't be shared itself.

shared class person {
	string name;
	int age;

	person(const string&in name, int age) {
		this.name = name;
		this.age = age;
	}
}

// Say we want the subscripting code to be able to create a new person.
person@ new_person(const string&in name, int age) {
	person p(name, age);
	people.insert_last(p);
	return p;
}

// This is the closest you'll get to sharing a global variable, so long as its type supports handles.
person@[]@ get_people() property { return @people; }

// Part 2, the imports.
string imports = """import person@ new_person(const string&in, int) from "nvgt_game";
import person@[]@ get_people() property from "nvgt_game";
external shared class person;
""";

// Part 3, the subscript.
string code = """int calls = 0; // Global variables of a subscript work as usual.

void test() {
	calls++;
	person@ p = new_person("Sam", 21);
	new_person("reborn", -1);
	alert("test", people[0].name);
}

// This function needs arguments.
int add(int n1, int n2) {
	return n1 + n2;
}

// This function gives a second result back through a reference.
bool divide(int n1, int n2, int&out result) {
	if (n2 == 0) return false;
	result = n1 / n2;
	return true;
}

// This function will be used to demonstrate how to catch script exceptions.
void throw_exception() {
	throw("oh no!");
}
""";

// Part 4, calling the subscript.
funcdef int add_function(int, int); // Used to retrieve the add function below.

void main() {
	// Create a new module. The second argument can be 0 (only if exists), 1 (create if not exists), and 2 (always create).
	script_module@ mod = script_get_module("example", 1);
	// Add the code sections. Usually it's a section per file though they can come from anywhere.
	mod.add_section("imports", imports);
	mod.add_section("code", code);
	// Set the access mask before building, see the notes below.
	mod.set_access_mask(NVGT_SUBSYSTEM_SCRIPTING_SANDBOX | NVGT_SUBSYSTEM_UI);
	// Build the module. If this fails, the errors are stored in the array.
	string[] err;
	if (mod.build(err) < 0) {
		alert("error", join(err, "\r\n\r\n"));
		exit();
	}
	// Connect the imported functions to the ones in the game.
	if (mod.bind_all_imported_functions() < 0) {
		alert("error", "failed to bind the imported functions");
		exit();
	}
	// Give the global variables of the subscript their initial values.
	err.resize(0);
	if (mod.reset_globals(err) < 0) {
		alert("error", join(err, "\r\n\r\n"));
		exit();
	}
	// The module is ready. Find a function by its declaration and call it.
	script_function@ func = mod.get_function_by_decl("void test()");
	if (@func == null) {
		alert("error", "can't find function");
		exit();
	}
	func({}); // This function takes no arguments, so the dictionary is empty.
	// Find a function by its name, and pass arguments to it. They come from the person objects that the subscript created.
	@func = mod.get_function_by_name("add");
	dictionary@ r = func.call({{"1", people[0].age}, {"2", people[1].age}});
	int64 result;
	r.get("0", result);
	alert("add test", result);
	// The third parameter of this function is an output. It needs a value in the dictionary too, which gets replaced.
	@r = mod.get_function_by_name("divide").call({{"1", 20}, {"2", 4}, {"3", 0}});
	r.get("3", result);
	alert("divide test", result);
	// Check for errors by passing an array.
	err.resize(0);
	mod.get_function_by_name("throw_exception").call({}, err);
	if (err.size() > 0) alert("exception test", err[0]);
	// Retrieve a function into a funcdef handle, then call it like any other.
	add_function@ add;
	mod.get_function_by_name("add").retrieve(@add);
	alert("add test 2", add(2, 3));
}
```

### Building the module
Everything up to the comment that says the module is ready is initialization. It runs once, then you usually store the handle to the script_module object somewhere and call its functions whenever you need them.

Remember when I talked about an access mask earlier that allows you to limit what core engine functions can be called by the subscript? It must be set before the module is built, or else there will be compilation errors or the subscript has wider access than you intended. An access mask is an integer where each bit stands for a set of functions. You can see the full list in the Subsystem Constants include, nvgt_subsystems.nvgt. Combine the ones you want to grant access to with the `|` operator, and all others are disabled.

If you don't trust the author of the subscript, for example because players can share levels, prefer a list of permissions over a mask. Anything that isn't in the list is forbidden, including the functions of plugins and the functions of your game that the subscript tries to import:

```NVGT
#include "nvgt_subsystems.nvgt"

void main() {
	script_module@ mod = script_get_module("level", 2);
	mod.set_access_mask(NVGT_SUBSYSTEM_EVERYTHING); // Leave the decision to the permissions.
	mod.set_permissions({"group:core", "group:random", "import:new_person", "import:get_people"});
	mod.add_section("level", "void test() { exit(); }");
	string[] errors;
	if (mod.build(errors) < 0) alert("The level is refused", join(errors, "\n"));
}
```

The reference of script_module::set_permissions explains all kinds of permissions.

The call to bind_all_imported_functions goes through all functions that the subscript imports, and searches for them by declaration in the nvgt_game module. When it finds them, the subscript is told the function's address.

The call to reset_globals is needed because building a module doesn't initialize its global variables. If you forget it, numbers in the subscript don't have the value they were declared with, and using a global object such as a string or an array fails. You can also call it later to put all global variables back to their initial values.

### Calling functions
You can find a function by declaration, by name or by index. A declaration such as "void test()" is the safest, because it only finds a function with exactly these arguments and this return type. A name is shorter, but if the subscript may come from someone else you don't know what arguments the function takes.

There are 2 ways to call a function:

* Pass a dictionary of arguments with `func(args)` or `func.call(args)`, which do the same. This works for any function. The keys are the positions of the arguments as strings, starting at "1".
* Retrieve the function into a funcdef handle. The call then needs no dictionaries and works like any other function call, so this is the better way for functions that you call often. The signature of the funcdef must match the function exactly, and there is no way to pass an errors array, so exceptions are raised in the code that called it.

The dictionary you pass to a call is cleared when the function finishes. The return value is then stored in it under the key "0", and the new values of `&out` and `&inout` parameters under the number of the parameter. Integers are always stored as int64 and floating point numbers as double, even if the function returns an int or a float. If you pass null instead of a dictionary, a new one is created for the return value.

If the function fails, null is returned instead of a dictionary. If you passed an errors array as well, it then receives three strings: the reason, such as the exception that was thrown, the call stack of the subscript where it happened, and the call stack of the code that called it.

### Using the classes of a subscript
A subscript can declare classes that the game knows nothing about. script_module.get_type_by_name() finds such a class, and its create() method makes an object of it. The result is a script_object, with which you can use the properties and methods of the object by their names:

```NVGT
void main() {
	script_module@ mod = script_get_module("monsters", 2);
	mod.add_section("monsters", "class slime { string name = \"slime\"; int health = 10; void hit(int damage) { health -= damage; } }");
	if (mod.build() < 0) return;
	mod.reset_globals();
	script_object@ monster = mod.get_type_by_name("slime").create();
	monster.call("hit", {{"1", 3}});
	string name;
	int health;
	monster.get("name", name);
	monster.get("health", health);
	alert("Monster", name + " has " + health + " health"); // slime has 7 health
}
```

If the game uses many objects of such classes, it is faster and easier to declare a shared interface or a shared base class for them. `cast<monster_interface>(object)` then gives you a normal handle.

### Changing the code while the game runs
While you develop a subscript, you often want to change it and hear the result without starting the game again. Add the new code with add_section and call reload instead of build:

```NVGT
bool reload_script(script_module@ mod, const string&in filename) {
	mod.add_section(filename, file_get_contents(filename));
	string[] errors;
	if (mod.reload(errors) >= 0) return true;
	alert("The script has errors", join(errors, "\n"));
	return false;
}
```

The global variables of the subscript keep their values, including objects of the classes it declares, even if you added or removed properties. If the new code has an error, the old code goes on as if nothing had happened, so you can correct it and try again. The game must then find the functions it uses again, for example with get_function_by_name, as the script_function objects and funcdef handles it already has still belong to the old code. The reference of script_module::reload lists all details.

### Limiting how long a subscript runs
Code that you didn't write may never return, for example because of a loop that doesn't end. Set `script_module.max_statement_count` to the most statements any function of that module may run when it is called with `call()` before it is stopped, which causes the call to fail with an error such as "maximum statement count of 100000 exceeded" in the errors array. You can also pass a max_statement_count to a single `call()` which overrides the default of the module, where a negative number means no limit. The default is 0, meaning no limit. The limit applies to calls made with `call()` or by calling the function directly like `func(args)`, but not to functions called through a retrieved funcdef handle.

### Useful wrapper functions
Finally, I'll leave you with some useful functions that show how it's very easy to wrap the calling of common functions. You can use a version of these, or retrieve functions into funcdef handles if you don't need the flexibility of a dictionary. They come from a real game. Set `script_mod_shared` to the module whose functions you want to call once you have built it. The dgetb, dgetn and dgets functions come from the dget.nvgt include.

```NVGT
#include "dget.nvgt"

script_module@ script_mod_shared; // The module that contains the functions to call.

void log_scripting(const string&in type, const string&in error, const string&in detail1, const string&in detail2) {
	println(type + ": " + error + " " + detail1 + " " + detail2); // A game could write this to a file instead.
}

dictionary shared_function_cache; // It's useful to cache function lookups in a dictionary for performance, else Angelscript needs to keep looping through all shared functions to find the matching signature.

script_function@ find_shared_function(const string&in decl) {
	script_function@ ret = null;
	if (shared_function_cache.get(decl, @ret)) return @ret;
	@ret = script_mod_shared.get_function_by_decl(decl);
	shared_function_cache.set(decl, @ret);
	return @ret;
}

dictionary@ call_shared(const string&in decl, dictionary@ args = null, string[]@ errors = null) {
	script_function@ func = find_shared_function(decl);
	return call_shared(func, args, errors);
}

dictionary@ call_shared(script_function@ func, dictionary@ args = null, string[]@ errors = null) {
	if (@func != null) {
		bool internal_error_log = false;
		if (@errors == null) {
			internal_error_log=true;
			@errors = string[]();
		}
		@args = func.call(args, @errors);
		if (@errors != null and internal_error_log and errors.length() > 0)
			log_scripting("error", errors[0], errors.length()>1? errors[1] : "", errors.length()>2? errors[2] : "");
	}
	return args;
}

void call_shared_void(script_function@ func, dictionary@ args = null, string[]@ errors = null) {
	call_shared(func, args, errors);
}

bool call_shared_bool(script_function@ func, dictionary@ args = null, string[]@ errors = null, bool default_value = false) {
	@ args = call_shared(func, args, errors);
	if (@args != null) return dgetb(args, "0", default_value);
	return default_value;
}

double call_shared_number(script_function@ func, dictionary@ args = null, string[]@ errors = null, double default_value = 0.0) {
	@ args = call_shared(func, args, errors);
	if (@args != null) return dgetn(args, "0", default_value);
	return default_value;
}

string call_shared_string(script_function@ func, dictionary@ args = null, string[]@ errors = null, string default_value = "") {
	@ args = call_shared(func, args, errors);
	if (@args != null) return dgets(args, "0", default_value);
	return default_value;
}
```
