# expired
Whether the certificate has expired.

`const bool tls_certificate::expired;`

## Remarks:
A server can still use an expired certificate, but clients that check certificates, which includes all browsers, refuse to connect to it.
