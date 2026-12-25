# connect
Connect to the Redis server.

1. `bool redis_client::connect();`
2. `bool redis_client::connect(const string&in host, int port, const string&in password = "", int database = 0);`

## Arguments (2):
* const string&in host: the hostname or IP address of the Redis server.
* int port: the port number of the Redis server.
* const string&in password = "": optional password for authentication.
* int database = 0: optional database index to select.

## Returns:
bool: true if the connection was successful, false otherwise.

## Remarks:
The first overload uses the properties already set on the client (host, port, password, database, timeout). The second overload allows specifying connection parameters directly and will update the corresponding properties.

If the connection fails, check the `last_error` property for details. If a password or a database other than 0 is set, connecting also fails if the server doesn't accept them.

The password is sent as that of the default user. To log in as another user of a Redis server with access control lists, connect without a password and then call `execute()` with AUTH, the name and the password.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
#pragma plugin redis
void main() {
	// The connection can be described by properties.
	redis_client a;
	a.host = "localhost";
	a.port = 6379;
	a.timeout = 2000;
	if (!a.connect()) println("Error: " + a.last_error);
	// Or by arguments. The password is read from a file here, so that it isn't part of the script.
	redis_client b;
	string password = file_get_contents("redis_password.txt").trim_whitespace();
	if (!b.connect("localhost", 6379, password, 1)) println("Error: " + b.last_error);
	a.disconnect();
	b.disconnect();
}
```
