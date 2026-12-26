# named_mutex
A mutex shared between programs, identified by a name.

`named_mutex(const string&in name);`

## Arguments:
* const string&in name: the name of the mutex. Every program that creates a named_mutex with this name uses the same lock, so choose something that others are unlikely to use.

## Remarks:
Use this to stop two programs, or two copies of the same program, from doing something at the same time, for example writing the same file. Within one program use mutex instead, and don't create several named_mutex objects with the same name in one program, as they can interfere with each other.

It has the methods `void lock()`, `bool try_lock()` and `void unlock()`, which work like those of mutex. There are no versions with a timeout.

If another thread fails to catch an exception or calls `exit()`, the main thread stops waiting for the lock and the program ends. The line after the call doesn't run in this case, so nothing can use the data without the lock.

The class named_mutex_lock does for a named_mutex what mutex_lock does for a mutex. It has the constructor `named_mutex_lock(named_mutex@ target)` and the method `void unlock()`.

To only find out whether your game is already running, the instance class from instance.nvgt is simpler.

## Example:
```NVGT
#pragma console
void main() {
	named_mutex score_mutex("my_company_my_game_scores");
	if (!score_mutex.try_lock()) {
		println("Another copy of the game is writing the scores, waiting...");
		score_mutex.lock();
	}
	println("The scores can be written safely now.");
	score_mutex.unlock();
}
```
