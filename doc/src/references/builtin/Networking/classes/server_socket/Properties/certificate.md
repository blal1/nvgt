# certificate
The certificate with which the server encrypts its connections, or null, the default, if it doesn't.

`tls_certificate@ server_socket::certificate;`

## Remarks:
Set it before accepting connections, with a handle: `@server.certificate = tls_certificate("fullchain.pem", "privkey.pem");`. It can be replaced at any time, for example when it was renewed. Connections that are made from then on use the new one.

With a certificate, accept() only returns connections whose encryption is already set up. Clients that don't use TLS, or that don't complete this within 10 seconds, are disconnected without the script noticing. This work is done during accept() and poll(), for all new clients at the same time and without waiting for any of them, so call accept() regularly, usually in every iteration of the game loop.

The stream_socket objects that accept() returns are then used as usual, and their secure property is true. On the other end, NVGT clients call stream_socket::start_tls() after connecting.

Connections use TLS 1.2 or 1.3, whichever is the newest that the client and the system support.

## Example:
```nvgt
// Run it with the paths of a certificate for localhost and its private key as the arguments, see tls_certificate.
#pragma console
void client(socket_address address) {
	stream_socket sock(address);
	sock.start_tls("localhost");
	sock.send_bytes("A secret");
	println("The server answered: " + sock.receive_bytes(1024));
}
void main() {
	if (ARGS.length() < 3) {
		println("The paths of a certificate and a private key are needed.");
		return;
	}
	server_socket server(socket_address("127.0.0.1", 0));
	@server.certificate = tls_certificate(ARGS[1], ARGS[2]);
	ssl_trust_certificate(ARGS[1]);
	async<void> other_side(client, server.address);
	stream_socket@ connection = server.accept(5 * SECONDS);
	if (@connection != null) connection.send_bytes("You said " + connection.receive_bytes(1024));
	other_side.wait();
}
```
