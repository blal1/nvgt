# `yaw`

The direction the character is currently facing, in degrees from 0 to less than 360. 0 is north, and turning to the right increases it.

```nvgt
float get_yaw() property;
private void set_yaw(const float value) property;
```

## Remarks

This can't be set from outside of the class, because it is typically a very unusual thing to do. To turn the character, set `target_yaw` or call one of the rotation methods. If the character must face another direction at once, for example after being teleported, set `rotation_speed` to a very high value for one frame, or change the protected field `yaw` from a method of your subclass.