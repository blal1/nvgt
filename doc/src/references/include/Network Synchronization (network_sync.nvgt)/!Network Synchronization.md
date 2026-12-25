# Network Synchronization (network_sync.nvgt)
This include does the work that most multiplayer games need on top of the `network` object:
* `network_rpc` calls functions on the other end of a connection by name, and can bring back an answer.
* `network_replicator` keeps the objects of a server up to date on its clients, where a `network_replica` receives them.
* `network_interpolator` turns values that arrive a few times a second into smooth movement. The replica can use it for you.

## Example
```NVGT
#include "network_sync.nvgt"

void buy(network_rpc_call@ call) {
	string item;
	if (!call.arguments.get("item", item) or item != "sword") call.fail("There is no such item."); // Always check what a client sends.
	else call.reply({{"price", 20}});
}
void bought(network_rpc_result@ result) {
	int price = 0;
	result.values.get("price", price);
	println(result.success ? "You paid " + price + " coins." : result.error);
}
void appeared(network_object@ object) { println("There is a " + object.type + " at " + object.number("x") + "."); }

void main() {
	// Normally the server and the client are two programs.
	network server, client;
	server.setup_local_server(10000, 2, 10);
	client.setup_client(2, 1);
	uint64 server_id = client.connect("127.0.0.1", 10000);

	network_rpc server_rpc(server), client_rpc(client);
	server_rpc.register("buy", buy);
	network_replicator world(server);
	world.fast = {"x"};
	network_object@ guard = world.add("guard", {{"x", 5.0}, {"health", 10}});
	network_replica view(server_id);
	view.smooth = {"x"};
	@view.on_add = appeared;

	timer running;
	while (running.elapsed < 500) {
		wait(5);
		const network_event@ e = server.request();
		if (e.type == event_connect) world.add_peer(e.peer_id);
		server_rpc.process(e);
		world.process(e);
		guard.values["x"] = 5.0 + running.elapsed / 100.0;
		world.update();

		@e = client.request();
		if (e.type == event_connect) client_rpc.call(server_id, "buy", {{"item", "sword"}}, bought);
		client_rpc.process(e);
		view.process(e);
		client_rpc.update();
	}
	network_object@ copy = view.get_objects("guard")[0];
	println("The guard moved to " + round(copy.smooth("x"), 0) + ".");
}
```

## Setting up
Each `network_rpc` and each pair of a replicator and a replica needs a channel of its own, which nothing else may use. By default these are the channels 0 and 1, so give the setup methods of both networks at least 2 channels, and send your own messages on others.

Give every event to the `process` method of each object. It returns true if the event was a message meant for that object, so everything else is yours to handle. Events about connections always return false, since they concern your game as well.

## Remote procedure calls
### Callbacks
* `funcdef void network_rpc_handler(network_rpc_call@ call);` is called when the other end calls a function.
* `funcdef void network_rpc_reply(network_rpc_result@ result);` is called when an answer arrives, or when it is certain that none will.

The objects that these receive are created by `network_rpc`.

### network_rpc
* `network_rpc(network@ net, uint8 channel = 0);`
* `void register(const string&in name, network_rpc_handler@ handler);` Lets the other end call a function. An earlier handler with that name is replaced, or removed if the new one is null.
* `bool exists(const string&in name) const;` Returns true if there is a handler with that name.
* `bool call(uint64 peer, const string&in name, dictionary@ arguments = null, network_rpc_reply@ reply = null, uint timeout = 10000);` Calls a function of a peer. The peer 0 stands for all of them, in which case no reply is possible and passing a callback for one throws an exception. The timeout is in milliseconds. Returns false if the call couldn't be sent, and the reply callback isn't called then.
* `bool process(const network_event@ event);` Handles an event.
* `void update();` Call this in your main loop, so that calls can time out.
* `uint waiting` (read-only): the number of calls that wait for an answer.
* `uint8 channel` (read-only): the channel given to the constructor. The replicator and the replica have this property too.

### network_rpc_call
* `uint64 peer`, `string name` and `dictionary@ arguments`: who called what with which arguments. The dictionary is never null.
* `bool wants_reply` (read-only): whether the caller waits for an answer.
* `bool reply(dictionary@ values = null);` Answers the call.
* `bool fail(const string&in error);` Answers that the call failed. If the error is empty, the caller receives `failed`.

An answer doesn't have to be given at once. Keep the handle, and reply when the result is known. If no answer is wanted or one was given already, both methods return false.

### network_rpc_result
* `uint64 peer` and `string name`: which call this belongs to.
* `bool success` (read-only): whether the function has answered with `reply`.
* `dictionary@ values`: the values of the answer, never null.
* `string error`: `timeout`, `disconnected`, `unknown function`, or whatever was given to `fail`.

## Replication
The server owns every object and is the only one that changes them. What a client wants to do reaches the server as a remote procedure call or a message of your own.

### Callbacks
* `funcdef bool network_replication_filter(uint64 peer, network_object@ object);` decides on the server whether a peer may know an object.
* `funcdef void network_object_callback(network_object@ object);` is called on the client after an object was added or removed.
* `funcdef void network_object_change_callback(network_object@ object, dictionary@ changes);` is called on the client after values have changed.

### network_object
Objects are created by `network_replicator::add` on the server and by the replica on a client.

* `string id`: identifies the object, on the server as well as on every client.
* `string type`: any text that tells what the object is.
* `dictionary values`: what is sent. On the server, change it as you like. Any value that `dictionary::serialize` can store is possible, and a value that is itself a dictionary or an array is sent as a whole when something in it changes.
* `dictionary user`: free storage for your own data, which is never sent.
* `double number(const string&in name, double default_value = 0) const;` Returns a value as a number.
* `double smooth(const string&in name, double default_value = 0) const;` On a client, returns an interpolated value if the name is in the `smooth` array of the replica. Otherwise this is the same as `number`.

### network_replicator
* `network_replicator(network@ net, uint8 channel = 1);`
* `network_object@ add(const string&in type, dictionary@ values = null);` Creates an object.
* `bool remove(network_object@ object);` Removes an object, on the clients too. Returns false if it isn't in this replicator.
* `network_object@ find(const string&in id) const;` Returns an object, or null if there is none with that ID.
* `bool add_peer(uint64 peer);` Begins to send the objects to a peer. This doesn't happen by itself, because a server usually wants to know who somebody is first. Returns false if the peer has been added already or is 0.
* `bool remove_peer(uint64 peer);` Stops doing so. Peers that disconnect are removed by `process`.
* `bool has_peer(uint64 peer) const;` Returns true if the objects are sent to a peer.
* `bool process(const network_event@ event);` Handles an event.
* `bool update(bool now = false);` Call this in your main loop. It sends what has changed as soon as `interval` has passed, or at once if `now` is true. Returns true if it did.
* `uint interval = 50`: the milliseconds between two updates.
* `string[] fast`: the names of values that change all the time, such as positions. They are sent unreliably, so a lost one doesn't delay those after it. Once such a value stops changing, it is sent reliably one more time, so that the clients always end up with the right one.
* `network_replication_filter@ filter`: returns true if a peer may know an object. Without one, everybody knows everything. It is called for every peer and object in each update. An object that becomes hidden is removed on that client, and added again when it becomes visible. Use this to leave out what is too far away to be heard, which saves traffic, and also makes it impossible for a modified client to reveal it.
* `uint length` (read-only): the number of objects.

### network_replica
* `network_replica(uint64 server, uint8 channel = 1);` The server is the peer ID that `network::connect` returned. Messages of others are ignored.
* `bool process(const network_event@ event);` Handles an event. When the server disconnects, all objects are removed.
* `network_object@ find(const string&in id) const;` Returns an object, or null if this client doesn't know one with that ID.
* `network_object@[]@ get_objects(const string&in type = "") const;` Returns all objects, or those of one type, in no particular order.
* `void clear();` Removes all objects.
* `network_object_callback@ on_add, on_remove`: called after an object was added or removed, for example to start and stop its sound.
* `network_object_change_callback@ on_change`: called after values have changed. The dictionary contains the new ones. It is empty if values were only deleted.
* `string[] smooth`: the names of numbers to interpolate. Set this before any objects arrive.
* `uint delay = 100`: how many milliseconds interpolated values are in the past. With about two intervals of the server, one lost or late update isn't noticed.
* `double wrap = 0` and `string[] wrapped`: which of the smooth names go round, and at what number they start again at 0. For directions in degrees, set `wrap` to 360, so that turning from 350 to 10 doesn't go through 180.
* `uint length` (read-only): the number of objects.
* `double time` (read-only): the time of the server, in its milliseconds, at which smooth values are read.

## network_interpolator
Use this directly if you send positions in messages of your own.
* `network_interpolator(double wrap = 0);` See `wrap` above.
* `bool add(double time, double value);` Adds a value. Returns false if it is older than the newest one.
* `void hold(double time);` Tells that the newest value was still the same at a later time. Without this, a movement that begins after a pause would be spread over the whole pause.
* `double get(double time) const;` Returns the value at a time. After the newest and before the oldest value, that value is returned.
* `double max_step = 0`: if this isn't 0, larger differences are jumped over instead of passed through, such as when a player is teleported.
* `void clear();` Forgets all values.
* `uint length` (read-only): the number of values. At most 64 are kept.

## Remarks
Messages that can't be read are ignored. Still, a client can call any registered function with any arguments, or none, as often as it likes. Handlers must check what they receive and whether that player may do this now. An exception in a handler isn't caught, so a server that carelessly converts what it received can be ended by anybody.

Finding changes means comparing every value of every object in each update. This is no problem for some hundred objects, but don't put things into the replicator that never change, such as the map.

Calls and updates use different channels. A call can therefore arrive before the object that it is about.
