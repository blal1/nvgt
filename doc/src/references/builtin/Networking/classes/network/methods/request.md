# request
Get the next thing that has happened on the network, such as a new connection or a message.

`const network_event@ network::request(uint timeout = 0);`

## Arguments:
* uint timeout = 0: how many milliseconds to wait for something to happen, or 0 to return at once.

## Returns:
const network_event@: the event. This is never null: if nothing has happened, its type is event_none.

## Remarks:
Call this in your game loop, and each time keep calling it until it returns event_none, as each call returns only one event. As it also does the work of the connection, a program that never calls it can't connect. A variable for the result must be declared with const.

With a timeout, the calling script waits until an event arrives or the time is over, whichever comes first. In a game loop, a timeout of a few milliseconds can take the place of wait() if there is no window.

What arrived while the script didn't call this for longer than `keep_alive_time` is returned first, in the order in which it came.

If your script uses threads, other threads can keep calling methods of the same network object, such as send(), while one waits here. If another thread destroys the network object meanwhile, the wait ends with an event of type event_none.

## Example:
```NVGT
#pragma console

void main() {
	network server;
	if (!server.setup_server(10000, 1, 10)) {
		println("The server could not be started.");
		return;
	}
	timer running;
	while (running.elapsed < 60000) { // Run for a minute.
		const network_event@ e = server.request(5);
		while (e.type != event_none) {
			if (e.type == event_connect) println(e.peer_id + " has connected.");
			else if (e.type == event_receive) println(e.peer_id + " says " + e.message);
			else println(e.peer_id + " is gone.");
			@e = server.request();
		}
	}
}
```
