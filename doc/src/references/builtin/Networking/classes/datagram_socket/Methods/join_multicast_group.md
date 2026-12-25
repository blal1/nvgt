# join_multicast_group
Begin to receive the datagrams that are sent to a multicast group.

`void datagram_socket::join_multicast_group(const spec::ip_address&in group, const spec::ip_address&in local = spec::ip_address());`

## Arguments:
* const spec::ip_address&in group: the address of the group. For IPv4 those from 239.0.0.0 to 239.255.255.255 are free for use in local networks.
* const spec::ip_address&in local = spec::ip_address(): the address of the network interface to use. By default the system chooses one. For an IPv6 group this must be a link-local address with its scope, such as fe80::1%3.

## Remarks:
Multicast is a way to find games on the local network. A server joins a group, and players send their question to the address of the group and the port of the server. Unlike with a broadcast, only computers that have joined the group are disturbed, and it also works with IPv6, which has no broadcast.

The socket must be bound to the port that others send to, and to an address of the family of the group. Usually this is `socket_address("0.0.0.0", port)`. If several programs on one computer should receive the datagrams, all of them must set reuse_address to true when they bind.

A socket can join several groups. Closing it leaves all of them. Nobody has to join a group to send something to it.

If a computer has several network interfaces, such as a cable, wireless and a VPN, the one that the system chooses may not be the right one. In that case join the group once for each local address.

An exception is thrown if the address isn't a multicast address, if the system refuses, or if the socket is already a member.

Most routers don't forward multicast to the internet, and some wireless networks block it. Always give players a way to type an address as well.

## Example:
```NVGT
#pragma console
void main() {
	const uint16 port = 45454;
	spec::ip_address group("239.255.45.54");
	datagram_socket server(socket_address("0.0.0.0", port), true);
	server.join_multicast_group(group);
	datagram_socket client(socket_address("0.0.0.0", 0));
	client.send_to("Is there a game?", socket_address(string(group), port));
	string data;
	socket_address sender;
	if (server.receive_from(data, sender, 2 * SECONDS)) server.send_to("Yes, come in!", sender);
	if (client.receive_from(data, sender, 2 * SECONDS)) println("Answer from " + string(sender.host) + ": " + data);
}
```
