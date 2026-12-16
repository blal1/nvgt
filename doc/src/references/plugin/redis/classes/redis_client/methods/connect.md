# connect
Connect to the Redis server.

```nvgt
bool redis_client::connect();
bool redis_client::connect(const string&in host, int port, const string&in password = "", int database = 0);
```

## Arguments (second overload):
* const string&in host: the hostname or IP address of the Redis server.
* int port: the port number of the Redis server.
* const string&in password = "": optional password for authentication.
* int database = 0: optional database index to select.

## Returns:
bool: true if the connection was successful, false otherwise.

## Remarks:
The first overload uses the properties already set on the client (host, port, password, database, timeout). The second overload allows specifying connection parameters directly and will update the corresponding properties.

If the connection fails, check the `last_error` property for details.

## Example:
```nvgt
redis_client@ r = redis_client();
// Method 1: Set properties first
r.host = "localhost";
r.port = 6379;
if (!r.connect()) println("Error: " + r.last_error);
// Method 2: Use parameters directly
redis_client@ r2 = redis_client();
if (!r2.connect("localhost", 6379, "mypassword", 0)) println("Error: " + r2.last_error);
```
