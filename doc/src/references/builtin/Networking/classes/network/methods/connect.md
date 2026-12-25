# connect
Start connecting to a server. This only works on an object set up with setup_client().

`uint64 network::connect(const string&in host, uint16 port);`

## Arguments:
* const string&in host: the host name or IP address to connect to, such as `example.com` or `127.0.0.1`.
* uint16 port: the UDP port that the server listens on.

## Returns:
uint64: the peer ID of the server, or 0 if the connection could not be started, for example because the host name could not be resolved or because the object isn't set up as a client.

## Remarks:
A return value other than 0 doesn't mean that the connection has been made, only that the attempt has begun. Keep calling request(): the connection can be used once an event_connect arrives with this peer ID. If the server doesn't answer, an event_disconnect with this ID arrives instead (or event_disconnect_timeout if receive_timeout_event is true). That can take up to about 30 seconds, so a game will usually have its own shorter limit, as in the example.

Resolving a host name can block the script for a moment. An IP address needs no lookup.

An object can connect to several servers at once if the max_peers argument of setup_client() allows it. Each connection gets its own ID.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	network net;
	net.setup_client(2, 1);
	uint64 server = net.connect("127.0.0.1", 12345);
	if (server == 0) {
		alert("Error", "Could not start connecting.");
		return;
	}
	bool connected = false, failed = false;
	timer elapsed;
	while (!connected && !failed && elapsed.elapsed < 8000) {
		const network_event@ e = net.request(10); // Waits for up to 10 milliseconds, so no wait() is needed.
		if (e.type == event_connect) connected = true;
		else if (e.type == event_disconnect) failed = true;
	}
	alert("Result", connected ? "Connected to the server." : "The server did not answer.");
	net.destroy();
}
```
