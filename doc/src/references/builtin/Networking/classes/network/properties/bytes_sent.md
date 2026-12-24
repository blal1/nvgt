# bytes_sent
The number of bytes this network object has sent since being set up.

`const uint network::bytes_sent;`

## Remarks:
This counts everything ENet sends, including its own confirmations and headers, not only the messages. If the object isn't set up the value is 4294967295.

As this is a 32 bit value, it starts again from 0 after 4 GiB.

## Example:
```NVGT
void main() {
	network server;
	if (!server.setup_server(12345, 2, 50)) return;
	uint before = server.bytes_sent;
	timer elapsed;
	while (elapsed.elapsed < 10000) server.request(10);
	uint per_second = (server.bytes_sent - before) / 10;
	alert("Traffic", "The server sent an average of " + per_second + " bytes per second.");
	server.destroy();
}
```
