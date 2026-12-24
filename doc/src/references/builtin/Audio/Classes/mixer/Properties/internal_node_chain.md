# internal_node_chain
The chain of nodes that the mixer's audio passes through on its way to its output, holding its effects chain and its spatializer.

`const audio_node_chain@ mixer::internal_node_chain;`

## Remarks:
This is for advanced uses that need to insert a node somewhere other than in the `effects_chain`, such as after the spatializer, or to send the mixer to a node that isn't a mixer, such as an audio_encoder or an effect that several sounds share. For that, call `set_endpoint()` on this chain rather than `attach_output_bus()` on the mixer, which would bypass the mixer's effects and positioning. Set the endpoint back to `sound_default_engine.endpoint`, or call `set_mixer()` with another mixer, to undo it.

Removing the nodes the mixer put there itself will break its effects or positioning.
