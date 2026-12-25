# thread_priority
These are the values of the `priority` property of a thread, and of the priority argument of `thread_pool::start()`. They tell the operating system which threads to prefer when more of them want to run than there are processor cores.

* THREAD_PRIORITY_LOWEST: runs when hardly anything else needs the processor.
* THREAD_PRIORITY_LOW: gives way to normal threads, for work in the background that may take longer.
* THREAD_PRIORITY_NORMAL: the default.
* THREAD_PRIORITY_HIGH: preferred over normal threads.
* THREAD_PRIORITY_HIGHEST: preferred over nearly all other threads.

## Remarks:
A priority doesn't make a thread faster, and it isn't a replacement for a mutex or a thread_event: a thread with a low priority can still run before one with a high priority. Threads that are busy at a high priority can disturb the sound and the main loop of your game, so if you change anything, lower the priority of background work instead.

Some systems only let a program raise a priority if it has certain privileges.
