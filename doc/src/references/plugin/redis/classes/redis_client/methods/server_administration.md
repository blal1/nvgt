# Server administration
Read and change the configuration of the server, and manage the connections to it.

1. `dictionary@ redis_client::config_get(const string&in parameter);`
2. `bool redis_client::config_set(const string&in parameter, const string&in value);`
3. `bool redis_client::config_rewrite();`
4. `bool redis_client::config_resetstat();`
5. `string[]@ redis_client::client_list();`
6. `int64 redis_client::client_id();`
7. `bool redis_client::client_setname(const string&in name);`
8. `string redis_client::client_getname();`
9. `bool redis_client::client_pause(int64 timeout_ms);`
10. `bool redis_client::bgrewriteaof();`

## Arguments:
* const string&in parameter (1, 2): the name of a setting, such as `maxmemory`. config_get() also accepts a pattern such as `max*`.
* const string&in value (2): the new value.
* const string&in name (7): a name for this connection, without spaces.
* int64 timeout_ms (9): how many milliseconds to pause.

## Returns:
* config_get: a dictionary with the settings that match, all of them strings. It is empty if there are none or the command failed.
* client_list: a line for each connection, with its address, name and other details.
* client_id: the number of this connection, or -1 if there is no connection.
* client_getname: the name of this connection, or an empty string if it has none.
* All others: true if successful, false otherwise.

## Remarks:
config_set() changes a setting until the server is restarted. config_rewrite() writes the current settings to the configuration file of the server, so that they last. config_resetstat() sets the statistics that info() reports back to zero.

A name makes it easier to recognize a program in the output of client_list(). client_pause() makes the server stop answering all clients for a while, including this one.

bgrewriteaof() makes the server write a new and shorter version of its append only file in the background, if it uses one.

Many hosted Redis servers don't permit these commands. In that case they fail, and `last_error` holds the reason.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.client_setname("game_server");
	println("Connection " + r.client_id() + " is called " + r.client_getname());
	dictionary@ settings = r.config_get("maxmemory*");
	string[]@ names = settings.get_keys();
	for (uint i = 0; i < names.length(); i++) {
		string value;
		settings.get(names[i], value);
		println(names[i] + " = " + value);
	}
	string[]@ clients = r.client_list();
	for (uint i = 0; i < clients.length(); i++) println(clients[i]);
	r.disconnect();
}
```
