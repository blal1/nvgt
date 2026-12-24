# state
Whether the node is started or stopped.

`const audio_node_state audio_node::state;`

## Remarks:
The value is AUDIO_NODE_STATE_STARTED or AUDIO_NODE_STATE_STOPPED. Change it with `set_state()`, which is a method because it returns whether it succeeded.
