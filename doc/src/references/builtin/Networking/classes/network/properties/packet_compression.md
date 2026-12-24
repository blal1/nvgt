# packet_compression
Whether packets are compressed before being sent. The default is false.

`bool network::packet_compression;`

## Remarks:
Both ends must use the same setting. An end that doesn't have compression turned on throws away the compressed packets it receives, so messages get lost or the connection can't be made at all. Set it right after the setup method on each end and before connect(). Before the setup it has no effect, and each new setup starts without compression.

Compression uses some processor time and helps most with text. Very short messages hardly get smaller. It isn't encryption, and doesn't protect the contents in any way.

## Example:
```NVGT
void main() {
	network client;
	if (!client.setup_client(2, 1)) return;
	client.packet_compression = true; // The server must do the same.
	client.connect("127.0.0.1", 12345);
	alert("Compression", client.packet_compression ? "on" : "off");
	client.destroy();
}
```
