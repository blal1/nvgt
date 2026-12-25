# start_tls
Encrypt the connection from now on, as a client.

`void dialog_socket::start_tls(const string&in host_name);`

## Arguments:
* const string&in host_name: the name of the server, such as "example.com", for which its certificate must be valid.

## Remarks:
This works like stream_socket::start_tls(). Many text protocols start without encryption and have a command for it, such as STARTTLS: send it, check the answer of the server, and then call this.

Anything that the server sent before the encryption began and that hasn't been received yet is thrown away, as somebody between you and the server could have added it.
