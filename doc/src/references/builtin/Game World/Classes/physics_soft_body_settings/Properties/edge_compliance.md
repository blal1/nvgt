# edge_compliance
How much the edges of the faces can be stretched, 0 by default.

`float physics_soft_body_settings::edge_compliance;`

## Remarks:
0 is as stiff as possible. Use values such as 0.0001 or 0.001 for something elastic like a trampoline. A negative value means that no edges are created, in which case only edges and volumes you add hold the vertices together.