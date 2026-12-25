# certificate
The certificate with which the server encrypts its connections, or null, the default, if it doesn't.

`tls_certificate@ http_server::certificate;`

## Remarks:
With a certificate the server speaks HTTPS, and web sockets are reached with wss instead of ws. Set it before calling start(), with a handle: `@server.certificate = tls_certificate("fullchain.pem", "privkey.pem");`.

It can be replaced at any time, for example when it was renewed. Connections that are made from then on use the new one, and nobody is disconnected.

A server speaks either HTTP or HTTPS. A client that uses plain HTTP on a server with a certificate is disconnected. To serve both, use two http_server objects with different ports. The usual ports are 80 for HTTP and 443 for HTTPS.

Connections use TLS 1.2 or 1.3, whichever is the newest that the client and the system support. Encryption is set up in the background, and a client that doesn't complete this within 10 seconds is disconnected.
