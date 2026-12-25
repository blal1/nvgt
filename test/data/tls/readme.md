# Certificates for tests only
These certificates and private keys are public, so they protect nothing. Never use them for anything but test/case/tls.nvgt, and never make a system trust authority.pem.

* authority.pem: the authority. Its private key was thrown away.
* server.pem: a certificate for localhost, 127.0.0.1 and ::1, followed by the one between it and the authority.
* server_key.pem, server_key_pkcs1.pem and server_key_encrypted.pem: the private key of server.pem in three formats. The password of the last one is sesame.
* self_signed.pem: a certificate for the same names that is signed with its own key, self_signed_key.pem, which uses ECDSA.
* expired.pem: one with the same key that was only valid in January 2020.

The others are valid until 2126. They were created with OpenSSL.
