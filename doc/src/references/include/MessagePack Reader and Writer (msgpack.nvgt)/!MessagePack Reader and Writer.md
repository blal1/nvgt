# MessagePack Reader and Writer (msgpack.nvgt)
This include reads and writes [MessagePack](https://msgpack.org), a compact binary format that can hold the same kinds of data as JSON as well as binary strings and custom types. It suits network packets and save files, and libraries for it exist in most programming languages. It was written by Colton Hill.

## Overview
* `mp_dumps` and `mp_loads` turn one value into a string and back, `mp_dumps_chain` and `mp_loads_chain` do so for several values in a row.
* `mp_value` holds any value, `mp_map` is the equivalent of a dictionary, and an array is an `mp_value@[]`.
* `mp_ext` holds a value of a custom type, and `mp_timestamp` a point in time.
* `mp_encoder` and `mp_decoder` work on a stream, so that data can be decoded as it arrives.

## Example
```nvgt
#include "msgpack.nvgt"

void main() {
	mp_map player;
	player.set("name", "Sam");
	player.set("health", 100);
	player.set("position", mp_ext(vector(1, 2, 3)));
	string packet = mp_dumps(mp_value(player));

	// The packet could now be sent over the network. This is the receiving side:
	mp_value@ received = mp_loads(packet);
	if (@received == null or received.type != MPT_MAP) {
		alert("Error", "invalid packet");
		return;
	}
	mp_map@ data = received.get_map();
	string name;
	int health;
	if (data.get("name", name) and data.get("health", health)) alert("Received " + packet.length() + " bytes", name + " has " + health + " health");
}
```

## Remarks
Many functions in this include can throw exceptions, all of which begin with "msgpack ". Most come from misuse, such as reading a value as the wrong type, but an `mp_decoder` also throws if the data contains a map key of an unsupported type or is nested too deeply. Surround it with a try block when the data comes from somewhere you don't control. `mp_loads` and `mp_loads_chain` never throw because of the data.

Check the type of each value you receive, or use the get methods of `mp_map` that return false when the type doesn't match.

NVGT's version differs from the original in a few ways: `mp_map::delete` also forgets the type of the key, timestamps can be compared in the right order, timestamps with too many nanoseconds are refused, casting a value to the wrong type gives null, the encoder allows as many levels of nesting as the decoder, and memory isn't reserved for an array before its items could have arrived.
