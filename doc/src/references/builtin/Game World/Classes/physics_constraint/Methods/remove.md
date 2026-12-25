# remove
Remove the constraint from its world, so that its bodies move freely again.

`void physics_constraint::remove();`

## Remarks:
`is_valid` is false afterwards. Nothing happens if the constraint was already removed. It is safe to call this from any callback of the world.