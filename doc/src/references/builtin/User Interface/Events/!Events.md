# Events
Besides polling functions such as `key_pressed()`, NVGT can notify your code when input arrives by calling functions you register with an event. Each event is a global property, such as `on_key_press`, that holds a list of listeners. Whenever the event happens, NVGT calls the listeners one at a time, in the order they appear in the list.

Events are delivered while NVGT processes input, which happens during calls such as `wait()` and `refresh_window()`. Polling and events can be used together: registering a listener doesn't stop functions like `key_pressed()` from working.

## Adding listeners
A listener can be any of the following:
* A function or method that returns nothing. It is always called, and the event then continues to the next listener.
* A function or method that returns bool. If it returns true, the event is considered handled, and the listeners after it in the list are not called. If it returns false, the event continues to the next listener.
* An object of a class that implements the listener interface for the event, such as `engine_key_event_listener` for key events. The class must have a method named after the event, for example `void on_key_press(int key)` or `bool on_key_press(int key)`, which follows the same rules as above.

Add a listener with the `+=` operator, or with the `insert()` method, which also lets you choose its position in the list:

`bool insert(listener@ listener, int index = -1);`

An index of -1 adds the listener to the end of the list, while 0 makes it the first listener to be called. Both `+=` and `insert()` return false if the listener is already in the list.

To use a method of an object as a listener, wrap it in the callback type of the event, for example `on_key_press += engine_key_event_callback(player.handle_key);` for a method that returns bool, or `engine_key_event_passthrough_callback` for one that returns nothing.

Inside a class that has a method with the same name as an event, write two colons before the name to reach the event itself, for example `::on_key_press += this;`. Without them, the compiler reports "Invalid operation on method".

If an object's class implements the listener interface but has no method with the right name and arguments, adding it throws an exception. This usually means that there is a typing mistake in the method.

## Removing listeners
Remove a listener with the `-=` operator or with `remove(listener)`. You can also remove the listener at a given position with `remove(uint index)`, or every listener with `clear()`. To find a listener's position in the list, use `find(listener)`, which returns -1 if it is not in the list. The `count` property holds the number of listeners.

Object listeners and method listeners only hold a weak reference to their object, so being registered with an event doesn't keep an object alive. Once the object is destroyed, its listener is removed automatically the next time the event fires.

A listener may add and remove listeners while it is being called. Be aware that if it removes itself or one that comes before it, the rest of the list moves up by one position, so the listener that comes next is skipped for this one event.

## Polling or events?
Polling, which means calling functions such as `key_pressed()` in your loop, keeps the whole flow of a game in one place and is the easiest way to start. Events are useful when the order of the input matters, when several independent parts of a program are interested in it, or when polling could miss something, such as very short touches.

A listener runs in the middle of the call to `wait()` or `refresh_window()` that noticed the input. Keep listeners short, and don't call `wait()` or show a dialog in them. It is often best to only change a variable in the listener and to do the rest of the work in your loop.

## Triggering an event yourself
An event can be called like a function, for example `on_key_press(KEY_SPACE);`. This calls the listeners, but doesn't change what `key_pressed()` returns. To make all of NVGT believe that a key was pressed, use `simulate_key_down()`.

## Available events
* Key events, which pass the key code as an int: `on_key_press`, `on_key_repeat` and `on_key_release`. Their type is `engine_key_event` and their listener interface is `engine_key_event_listener`.
* Text input: `on_characters`, which passes the typed text as a string. Its type is `engine_character_event` and its listener interface is `engine_character_event_listener`.
* Mouse button events, which pass the button and the number of clicks: `on_mouse_button_down` and `on_mouse_button_up`. Their type is `engine_mouse_button_event` and their listener interface is `engine_mouse_button_event_listener`.
* Mouse movement: `on_mouse_move`, which passes the new position and how far the mouse moved. Its type is `engine_mouse_motion_event` and its listener interface is `engine_mouse_motion_event_listener`.
* Mouse wheel: `on_mouse_wheel`, which passes how far the wheel scrolled. Its type is `engine_mouse_wheel_event` and its listener interface is `engine_mouse_wheel_event_listener`.
* Touch events, which pass the touch device and a `touch_finger` structure: `on_touch_finger_down`, `on_touch_finger_up` and `on_touch_finger_cancel`. Their type is `engine_touch_event` and their listener interface is `engine_touch_event_listener`.
* Touch movement: `on_touch_finger_move`, which also passes how far the finger moved. Its type is `engine_touch_motion_event` and its listener interface is `engine_touch_motion_event_listener`.

The page of each type lists all of its methods and has an example that is larger than those on the pages of the events.
