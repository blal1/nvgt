# get_state
Get whether the node is started or stopped.

`audio_node_state audio_node::get_state();`

## Returns:
audio_node_state: AUDIO_NODE_STATE_STARTED or AUDIO_NODE_STATE_STOPPED.

## Remarks:
This is a method and not a property, so `node.state` doesn't compile. Use `set_state()` to change it.
