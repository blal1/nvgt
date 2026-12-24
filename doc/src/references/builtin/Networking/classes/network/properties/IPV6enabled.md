# IPV6enabled
Whether the object uses IPv6 as well as IPv4. The default is false.

`bool network::IPV6enabled;`

## Remarks:
Set this before calling a setup method, as it has no effect on an object that is already set up.

If false, only IPv4 is used, and connect() can't connect to an IPv6 address.
