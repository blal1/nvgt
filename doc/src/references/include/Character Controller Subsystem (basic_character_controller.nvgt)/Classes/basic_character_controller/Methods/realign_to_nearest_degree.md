# `realign_to_nearest_degree`

Instructs the controller that it should reorient itself such that it is facing the closest valid compass point to its current yaw.

```nvgt
void realign_to_nearest_degree(const float step=2.8125) final;
```

## Parameters

* `const float step`: Used for snapping degrees to the nearest compass point, this parameter allows you to change the granularity of snapping behaviors.

## Remarks

In current versions the snapping has no effect: the angle is only rounded to a multiple of a tiny fraction of `step`, so with a `step` of 45 a yaw of 47 stays 47. Use `snap_to_degree()` with a list of angles and assign the result to `target_yaw` instead.

