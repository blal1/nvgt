# acoustically_transparent
Whether sound passes through this material completely.

`bool acoustically_transparent;`

## Remarks:
When true, surfaces with this material are ignored by acoustic raycast providers. Sound passes through them as if they weren't there. This is useful for special surfaces like portals or force fields that have collision but shouldn't block sound.

The default is false.
