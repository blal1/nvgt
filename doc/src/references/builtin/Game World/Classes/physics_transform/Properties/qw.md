# qw
The w (scalar) component of the transform's rotation quaternion.

`float qw;`

## Remarks:
This is the raw w component of the rotation quaternion, the same value as `rotation.w` but without constructing a quaternion object. For an identity rotation (no rotation), `qw` is 1 and the other components are 0. See also `qx`, `qy`, and `qz`.
