# `nearest_compass_point`

Snaps the provided yaw to the closest compass point based on `step`.

```nvgt
float nearest_compass_point(const float deg, const float step = 2.8125);
```

## Parameters

* `const float deg`: the yaw that should be adjusted.
* `const float step`: the granularity of the adjustment performed.

## Returns

`float`: the yaw, brought into the range from 0 to less than 360.

## Remarks

For example, 47 with a step of 45 gives 45, and 350 gives 0. To choose from a list of angles that aren't evenly spaced, use `snap_to_degree()`.
