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

In current versions the yaw is hardly changed: 47 with a step of 45 gives 47 rather than 45, as the number of steps is rounded to 5 decimal places instead of to a whole number. Use `snap_to_degree()` instead, or `round(yaw / step, 0) * step`.
