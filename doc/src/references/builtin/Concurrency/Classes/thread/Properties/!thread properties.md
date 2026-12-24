# thread properties
These are the properties of the thread class.

* `const int id`: a number that identifies this thread object within your program. It isn't the number the operating system uses, which thread_current_id() returns.
* `string name`: the name given to the constructor, or "#" followed by the id if there was none. Set it before calling start(), as tools such as debuggers only see the name the thread had when it started.
* `thread_priority priority`: how the operating system should favor this thread over others, `THREAD_PRIORITY_NORMAL` by default. Some systems only let a program change this if it has certain privileges. It is almost always best left alone.
* `const bool running`: true while the function given to start() is executing.
