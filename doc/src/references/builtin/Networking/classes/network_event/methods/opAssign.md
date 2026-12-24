# opAssign
Copy another event into this one, with the `=` operator.

`network_event& network_event::opAssign(const network_event&in other);`

## Arguments:
* const network_event&in other: the event to copy.

## Returns:
network_event&: a reference to this event.

## Remarks:
This makes it possible to use one network_event object, rather than a handle, for the results of request(), as BGT scripts usually do.

## Example:
```NVGT
void main() {
	network net;
	network_event e;
	e = net.request(); // Copies the event.
	alert("Event", e.type == event_none ? "Nothing happened." : "Something happened.");
}
```
