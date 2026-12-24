# active
Whether the network object is set up, meaning that one of its setup methods has succeeded and destroy() hasn't been called since.

`const bool network::active;`

## Remarks:
This says nothing about whether anybody is connected. A client is active from the moment setup_client() succeeds, and stays so when its connection is lost.
