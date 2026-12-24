# `snap_to_degree`

Finds the one of the given angles that is closest to an angle. An index out of bounds exception is thrown if no angles are provided.

```nvgt
float snap_to_degree(const float deg, const float[] snaps);
```

## Parameters

* `const float deg`: the current yaw, in degrees.
* `const float[] snaps`: the list of valid compass points to pick from.

## Returns

`float`: the closest of the given angles, the first one if several are equally close.

## Remarks

The angles wrap around, so 350 is closer to 0 than to 270.

## Example

```NVGT
#include "basic_character_controller.nvgt"

void main() {
	alert("Snapped", snap_to_degree(47, {0.0f, 90.0f, 180.0f, 270.0f}) + ", " + snap_to_degree(350, {0.0f, 90.0f, 180.0f, 270.0f})); // 90, 0
}
```