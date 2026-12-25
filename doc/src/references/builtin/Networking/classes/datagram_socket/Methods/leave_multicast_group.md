# leave_multicast_group
Stop receiving the datagrams of a multicast group.

`void datagram_socket::leave_multicast_group(const spec::ip_address&in group, const spec::ip_address&in local = spec::ip_address());`

## Arguments:
* const spec::ip_address&in group: the address of the group.
* const spec::ip_address&in local = spec::ip_address(): the same as when the group was joined.

## Remarks:
An exception is thrown if the socket isn't a member of the group.
