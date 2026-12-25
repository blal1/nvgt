# Concurrency Tutorial

## Introduction to multithreading and parallelism in NVGT

Normally your script does one thing at a time. Each statement runs to completion before the next one begins, which is called synchronous execution. Concurrency means dividing a program into several flows of execution that make progress during the same period of time. For example, the game keeps responding to the keyboard while a file is downloaded.

Parallelism is a related word that is often used for the same thing, but its meaning is narrower. Tasks are parallel if they run at exactly the same moment, on different cores of the processor. Concurrent tasks may run in parallel, but they may just as well take turns on a single core.

NVGT gives you both. Its coroutines take turns and never run at the same moment. Its threads, and the async class that is built on them, are threads of the operating system, which can run on several cores at once.

The programs in this tutorial use the console, so you can run each of them from a command prompt with nvgt.exe and read what it prints.

## Why is this so important?

Synchronous code is by far the easiest to write and to understand. When a game becomes slow, it is tempting to add threads, but most of the time the cause is something in the code that is easy to fix, such as a search through a large array that is repeated on every turn of the main loop. A thread doesn't remove such a problem, it only adds new ones. Find out first where the time goes, for example with the profiler (see `start_profiling` in the reference).

Concurrency is the right tool when your game must wait for something slow while it goes on running, such as a web server or a large file, or when a calculation is so long that the player would notice a pause.

Used wrongly, it can cause:

* No gain at all, because the tasks spend their time waiting for each other.
* Data races, where 2 threads change the same data and damage it.
* Deadlocks, where threads wait for each other forever.

These mistakes are hard to find, because the program may work a hundred times and fail the next. This tutorial explains the tools and how to avoid these problems.

## Three types of concurrency?

NVGT has three types of concurrency:

* Async calls one function in the background and gives you its return value. This is the one you will need most often.
* Coroutines are functions that take turns with the rest of your code, at points that you choose.
* Threads run a function alongside your code for as long as you like, and leave all the rest to you.

### Note

A plugin may add other ways to run code in the background. Read its documentation to learn what it allows you to do from there.

## Async

The `async` class calls a function on another thread. You give it the type that the function returns in angle brackets, then the function and its arguments:

`async<string> result(url_get, "https://nvgt.dev");`

The function starts right away and your code continues. It may be a function of NVGT, like `url_get` here, or one of your own, with up to 15 arguments. The object then has these members:

* `complete` is true once the function has finished, whether it succeeded or not.
* `failed` is true if the function threw an exception, and `exception` holds its text.
* `value` is what the function returned. Its type is the one you gave in angle brackets.
* `wait()` blocks your code until the function has finished.
* `try_wait(ms)` does the same for at most the given number of milliseconds, and returns true if the function has finished.

Here is a complete program. The calculation takes a moment, and the program does something else in the meantime.

```NVGT
#pragma console
// Counts the prime numbers below a limit, slowly.
int count_primes(int limit) {
	int found = 0;
	for (int n = 2; n < limit; n++) {
		bool prime = true;
		for (int i = 2; i * i <= n; i++) {
			if (n % i == 0) {
				prime = false;
				break;
			}
		}
		if (prime) found++;
	}
	return found;
}

void main() {
	async<int> primes(count_primes, 200000);
	while (!primes.complete) {
		println("Still counting, and the program goes on.");
		wait(50);
	}
	if (primes.failed) println("Something went wrong: " + primes.exception);
	else println("There are " + primes.value + " primes below 200000.");
}
```

In a game, you would check `complete` once on each turn of the main loop rather than in a loop of its own.

There are a few rules:

* User interface functions such as `alert`, `question`, `input_box` and `show_window` must only be called on the main thread. Never pass them to `async` or call them from a function that you run with it. On some platforms, macOS in particular, doing so crashes the program. Wait for the result, then show it from your main loop. The same applies to the threads described later.
* Numbers are converted to the type of the parameter as usual, but any other argument must have exactly the type that the function expects. This is only checked when the program runs, and a mistake throws an exception. The reference of the `async` class has the details.
* A failure is not reported by itself, so check `failed`. If you read `value` after a failure, the exception is thrown again in your code.
* If your function uses global variables, what the threads section says about shared data applies to it too. The safest function takes everything it needs as arguments and only gives something back by returning it.

## Coroutines

A coroutine is a function that pauses itself at certain points so that other code can run, then continues from where it was. Pausing is called yielding, and is done with the `yield()` function.

This is cooperative multitasking: a task runs until it steps aside by itself. Threads use preemptive multitasking instead, where the operating system interrupts a task at any moment to let another one run. With coroutines you know exactly where a switch can happen, which is only where you call `yield()`. Between 2 yields no other code of your script touches your variables, so you don't need the locks that threads require. The price is that a coroutine that doesn't yield holds up everything else.

Create a coroutine with this function:

`void create_coroutine(coroutine@ func, dictionary@ args);`

The function to run must return nothing and take a `dictionary@`, which receives the arguments you passed.

Creating a coroutine doesn't run it yet, it only joins the others that are waiting for their turn. Each time your code calls `yield()`, the next one runs until it yields or ends, and so on until it is your code's turn again. Remember these points:

* Your main loop must call `yield()`, or else the coroutines never run. `wait()` doesn't do this for you.
* Coroutines share one core with the rest of your code, so they don't make a calculation finish sooner. They spread it over many turns of the main loop.
* If `main` returns while there are coroutines left, NVGT keeps running them until they have all finished.
* Catch the exceptions you expect within the coroutine itself. One that isn't caught is reported and ends the whole program, just as it would in your main function. Calling `exit()` in a coroutine ends the program too.
* Don't call something slow such as `url_get` in a coroutine, as the whole game would wait for it. Start it with `async` in the coroutine instead, and yield until it is complete.

This program looks for the factors of a number in a coroutine, while the main loop goes on:

```NVGT
#pragma console
bool searching = true;

void find_factors(dictionary@ args) {
	int64 number;
	args.get("number", number);
	int64[] factors;
	for (int64 i = 1; i * i <= number; i++) {
		if (number % i == 0) {
			factors.insert_last(i);
			if (i * i != number) factors.insert_last(number / i);
		}
		if (i % 100 == 0) yield(); // Let the main loop have a turn after every 100 numbers.
	}
	factors.sort_ascending();
	string text;
	for (uint i = 0; i < factors.length(); i++) text += factors[i] + " ";
	println("The factors are " + text);
	searching = false;
}

void main() {
	create_coroutine(find_factors, {{"number", 100160063}});
	int turns = 0;
	while (searching) {
		wait(5);
		yield(); // The coroutine runs here.
		turns++;
	}
	println("The main loop had " + turns + " turns in the meantime.");
}
```

Notice that the coroutine doesn't yield for every single number. Switching takes a little time too, so do a useful amount of work between 2 yields.

Coroutines also make it easy to write something that goes on over time as a simple sequence, such as a story scene. This one waits without blocking the game:

```NVGT
#pragma console
// Waits in a coroutine while the rest of the game goes on.
void pause(uint64 ms) {
	timer t;
	while (t.elapsed < ms) yield();
}

int scenes_left = 1;

void scene(dictionary@ args) {
	println("Someone knocks at the door.");
	pause(500);
	println("They knock again, louder.");
	pause(500);
	println("The door opens.");
	scenes_left--;
}

void main() {
	create_coroutine(scene, null);
	while (scenes_left > 0) {
		wait(5);
		yield();
		// The rest of the game goes here, such as handling keys.
	}
}
```

## Threads

### STOP!

Threads are the most powerful kind of concurrency, and the one where the most can go wrong. They share all global variables with the rest of your program, and the operating system can switch between them in the middle of any statement. If `async` or a coroutine can do the job, use that instead.

### Introduction

A thread is useful for work that goes on in the background for a long time, such as saving the game regularly or handling a connection.

### Creating and managing threads

Create a `thread` object, optionally with a name, then call `start` with a function and a dictionary for it. As with coroutines, the function returns nothing and takes a `dictionary@`. The thread begins at once and `start` returns without waiting for it.

Call `join()` to wait until the thread has finished. You can give it a number of milliseconds, in which case it returns false if the thread is still running when that time is over.

```NVGT
#pragma console
void greet(dictionary@ args) {
	string name;
	args.get("name", name);
	for (int i = 0; i < 3; i++) {
		println("Hello from the thread, " + name);
		thread_sleep(100);
	}
	args.set("greetings", 3); // Results can be passed back in the dictionary.
}

void main() {
	dictionary args = {{"name", "Sam"}};
	thread t("greeter");
	t.start(greet, args);
	println("The main thread goes on.");
	t.join();
	// The thread has finished, so it is safe to use the dictionary again.
	int count;
	args.get("greetings", count);
	println("The thread greeted " + count + " times.");
}
```

Some things to know:

* The dictionary is shared, not copied. Don't touch it from the time you call `start` until `join` has returned.
* A thread can't be stopped from outside. If its function contains a loop, give the loop a way to find out that it must end, such as an `atomic_bool`, which is described below. Do this and call `join` before your program exits.
* If the function throws an exception that it doesn't catch, the error is reported and the whole program ends, just as if it had happened in your main function, even if that is waiting for a thread, an event or an async call at this time. Only while it waits for a mutex, the program can't end until it gets the mutex. Put the code of the function in a `try` block if the program should go on after an error.
* In a thread, `thread_sleep` waits for a number of milliseconds. Another thread can end this wait early with the `wake_up` method.

If you have many short tasks, use a `thread_pool`. It keeps a number of threads ready and reuses them, which is quicker than creating a thread for each task. There is an example in the reference.

#### Warning!

Threads have a `priority` property. Leave it alone unless you know why you need it. A thread with a high priority that does a lot of work can slow down the whole system.

### Protecting against data races

If 2 threads use the same variable at the same time and at least one of them changes it, this is a data race. Consider `hits++`. The processor reads the value, adds one, and stores the result. If 2 threads read the value 5 before either has stored anything, both store 6, and one hit is lost. With strings, arrays and dictionaries the consequences are worse, as another thread may see them half changed and the program can crash.

It doesn't help that a race almost never happens in your tests, because sooner or later it will happen to a player. So all data that several threads use must be protected, unless none of them ever changes it. There are several ways to do so:

* Don't share the data.
* Use atomic variables.
* Use locks.
* Use events to tell another thread when something is ready.

#### Not sharing any state

The best way to avoid all these problems is to give each thread its own data. Pass a thread what it needs in the dictionary, let it work with local variables only, and collect the results after `join`. The program above works like this.

#### Atomic variables

An atomic variable is a number or a bool on which every operation happens as a whole. No other thread can get in between the reading and the storing. NVGT has one for each type of number, such as `atomic_int` and `atomic_uint64`, as well as `atomic_bool`. Use them for counters and for flags, such as one that tells a thread to end:

```NVGT
#pragma console
atomic_int hits;
atomic_bool quit;

void count_hits(dictionary@ args) {
	while (!quit) {
		hits++;
		thread_sleep(1);
	}
}

void main() {
	thread@[] threads;
	for (int i = 0; i < 4; i++) {
		thread t;
		t.start(count_hits);
		threads.insert_last(t);
	}
	while (hits.load() < 1000) wait(5);
	quit = true; // All 4 threads see this and end.
	for (uint i = 0; i < threads.length(); i++) threads[i].join();
	println("The threads counted " + hits.load() + " hits, and none was lost.");
}
```

Only a single operation is atomic. In `if (hits > 10) hits = 0;` there are two, and another thread can change the variable between them. Such cases need a lock, or the `compare_exchange_strong` method that the reference describes.

#### Locks

A lock makes sure that only one thread at a time runs a certain part of your code. The usual one is the `mutex`, which stands for mutual exclusion. A thread locks it before it touches the shared data, and unlocks it afterwards. If another thread holds the lock, `lock()` waits until it is free.

If an exception or a `return` leaves the code before the call to `unlock()`, the mutex stays locked for good. To avoid this, create a `mutex_lock` object instead of calling `lock` yourself. It locks the mutex, and unlocks it when the object goes out of scope at the end of the block:

```NVGT
#pragma console
mutex log_mutex; // Protects log_lines. Never use the array without it.
string[] log_lines;

void add_line(const string&in text) {
	mutex_lock exclusive(log_mutex);
	log_lines.insert_last(text);
} // The mutex is unlocked here.

void worker(dictionary@ args) {
	int number;
	args.get("number", number);
	for (int i = 0; i < 50; i++) add_line("Worker " + number + ", line " + i);
}

void main() {
	thread@[] threads;
	for (int i = 1; i <= 3; i++) {
		thread t;
		t.start(worker, {{"number", i}});
		threads.insert_last(t);
	}
	for (uint i = 0; i < threads.length(); i++) threads[i].join();
	mutex_lock exclusive(log_mutex);
	println("The log has " + log_lines.length() + " lines.");
}
```

A mutex only protects the data if every piece of code that uses the data locks it, including code that only reads.

NVGT has several kinds of locks:

* `mutex` is the right choice nearly always. The thread that holds it may lock it again, as long as it unlocks it the same number of times. This is called a recursive lock.
* `fast_mutex` does the same without being recursive, so a thread that locks it twice waits for itself forever.
* `spinlock_mutex` doesn't put a waiting thread to sleep. The thread keeps trying in a loop, which uses the processor. It only suits locks that are held for a tiny moment.
* `rw_lock` lets many threads read at the same time, while a thread that writes gets the lock alone. It is useful for data that is read often and changed rarely.
* `named_mutex` is shared with other programs on the same computer that use the same name.

You may read about semaphores elsewhere. NVGT doesn't have them, and the locks above together with events cover what a game usually needs.

##### Wait wait, deadlocks?

A deadlock happens if threads wait for each other forever. Suppose that thread A locks the players while thread B locks the items. Then A wants the items as well, and B wants the players. Neither can go on, and neither will give up what it holds.

To prevent this:

* Hold only one lock at a time if you can.
* If you need several, always lock them in the same order everywhere in your code. In the example, if both threads locked the players first, there would be no problem.
* Don't wait for something else while you hold a lock, for example by calling `wait`, `join` or `url_get`.
* If you can do something else in the meantime, use `try_lock`, which returns false when the lock isn't free instead of waiting.

#### Events

An event lets one thread tell another that something has happened. A thread calls `wait()` on a `thread_event` and sleeps until another thread calls `set()`. This is much better than a loop that checks a variable all the time, because a sleeping thread uses no processor time.

By default an event resets itself once a waiting thread was released, so each call to `set` wakes up one thread. If you pass `THREAD_EVENT_MANUAL_RESET` to its constructor, it stays set and releases every waiting thread until you call `reset()`.

This program has a queue of work. The worker sleeps while the queue is empty:

```NVGT
#pragma console
mutex queue_mutex; // Protects queue.
string[] queue;
thread_event work_ready;
atomic_bool quit;

void add_work(const string&in item) {
	{
		mutex_lock exclusive(queue_mutex);
		queue.insert_last(item);
	} // Unlock before waking up the worker, because it will need the mutex.
	work_ready.set();
}

// Takes the next item from the queue. Returns false if there is none.
bool next_work(string&out item) {
	mutex_lock exclusive(queue_mutex);
	if (queue.is_empty()) return false;
	item = queue[0];
	queue.remove_at(0);
	return true;
}

void worker(dictionary@ args) {
	while (true) {
		work_ready.wait();
		string item;
		// Several items may have been added since the last time, so take them all.
		while (next_work(item)) println("Working on " + item);
		if (quit) return;
	}
}

void main() {
	thread t;
	t.start(worker);
	add_work("the first map");
	add_work("the second map");
	wait(200);
	add_work("the third map");
	wait(200);
	quit = true;
	work_ready.set(); // Wake up the worker so that it sees the flag.
	t.join();
	println("Done.");
}
```

Other languages have condition variables for the same purpose. NVGT doesn't, but an event with a mutex for the data, as in this program, does the job.

#### Queues between threads

A queue of work like this one is needed so often that NVGT has a class for it. A `thread_queue` contains its own lock, and a thread can wait in it for the next value. The same program becomes much shorter:

```NVGT
#pragma console
void worker(thread_queue<string>@ queue) {
	string item;
	while (queue.wait_dequeue(item)) println("Working on " + item);
}

void main() {
	thread_queue<string> queue;
	async<void> task(worker, @queue);
	for (int i = 1; i <= 5; i++) queue.enqueue("item " + i);
	queue.close(); // The worker still gets what is left, and then its loop ends.
	task.wait();
}
```

A second queue in the other direction can bring results back. The main loop takes them out with `dequeue`, which never waits. This is also the best way for a thread to make something happen that only the main thread may do, such as speaking or changing a menu: it sends a message to the main thread instead.

### Errors in threads

`get_last_error()` and `get_last_error_text()` only know the failures of the thread that calls them, and a thread begins without any. So ask for the reason in the function that runs in the thread, and pass it on together with your result. If you hand a function of NVGT itself, such as `file_copy`, to `async`, its error stays in the other thread. Write a small function of your own that calls it if you need the reason.

### Golden rules of threads

* Only use threads if you need them. They rarely make a game faster by themselves.
* Share as little data as possible, and write in a comment next to each shared variable what protects it.
* Hold a lock for the shortest time possible. Copy what you need, unlock, then do the slow work. If each thread locks everything during its whole run, they only take turns.
* Never wait in an empty loop for a variable to change. Use an event, or at least sleep in the loop.
* Use atomic variables for simple counters and flags, and locks for everything else.
* If you use a timeout, think about what your game does when it expires.
* Always give threads a way to end, and join them before the program exits.
* Never call user interface functions outside the main thread.
* Reuse threads with a `thread_pool` if you have many small tasks.
* Problems with threads are rare and hard to repeat, so test with more threads and more work than your game will ever have.

## Conclusion

Start with `async` when something slow holds up your game, use a coroutine when a function should take its time without stopping the rest, and choose threads only if neither is enough. The Concurrency section of the reference describes every class mentioned here in detail.
