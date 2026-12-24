# thread_event_type
These are the possible event types that can be used to successfully construct thread_event objects.
* THREAD_EVENT_MANUAL_RESET: Once set, the event stays signaled and releases every thread that waits on it, until the `thread_event::reset()` method is called.
* THREAD_EVENT_AUTO_RESET: Each signal releases only one waiting thread, because the event resets itself as soon as a thread has been released. This is the default.
