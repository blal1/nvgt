# start_tls
Encrypt the connection from now on, as a client.

`void stream_socket::start_tls(const string&in host_name);`

## Arguments:
* const string&in host_name: the name of the server, such as "example.com", for which its certificate must be valid.

## Remarks:
Call this after connecting, either straight away if the server expects it, as a server_socket with a certificate does, or once both sides have agreed on it in a protocol that starts without encryption. It blocks until the encryption is set up. If the socket has no receive_timeout, the server gets 30 seconds for each of its answers.

An exception is thrown if the server doesn't use TLS, or if its certificate isn't accepted, see ssl_verify_certificates and ssl_trust_certificate(). The connection is then closed.

Afterwards the socket is used as before, and its secure property is true. Other stream_socket objects that share the same connection can no longer be used.

To accept encrypted connections, see server_socket::certificate. For requests to web servers, https_client and http do all of this by themselves.

## Example:
```nvgt
void main() {
	stream_socket sock(socket_address("example.com", 443));
	sock.start_tls("example.com");
	sock.send_bytes("HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n");
	alert("The server answered", sock.receive_bytes(4096));
}
```
