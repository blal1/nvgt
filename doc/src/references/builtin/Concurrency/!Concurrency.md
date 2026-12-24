# Concurrency
This section contains the documentation for all mechanisms revolving around several things running at once, usually involving threads and their related synchronization facilities.

A warning that delving into this section will expose you to some rather low level concepts, the misapplication of which could result in your program crashing or acting oddly without the usual helpful error information provided by NVGT.

The highest level and most easily invoked method for multithreading in nvgt is the async template class, allowing you to call any script or system function on another thread and retrieve its return value later.

Whichever mechanism you use, functions that involve the user interface such as `alert`, `input_box` or `show_window` must only be called on the main thread, and can crash the program if they are called on any other.

