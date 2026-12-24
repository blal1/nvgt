# `realign_to_nearest_degree`

Instructs the controller that it should reorient itself such that it is facing the closest valid compass point to its current yaw.

```nvgt
void realign_to_nearest_degree(const float step=2.8125) final;
```

## Parameters

* `const float step`: Used for snapping degrees to the nearest compass point, this parameter allows you to change the granularity of snapping behaviors.

## Remarks

For example, a character that faces 47 degrees turns to 45 if `step` is 45. To choose from a list of angles that aren't evenly spaced, use `snap_to_degree()` and assign the result to `target_yaw`.

