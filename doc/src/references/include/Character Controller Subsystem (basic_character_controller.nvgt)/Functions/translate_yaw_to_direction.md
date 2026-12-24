# `translate_yaw_to_direction`

Translates the given yaw to a direction string.

```nvgt
string translate_yaw_to_direction(const float yaw);
```

## Parameters

* `const float yaw`: the yaw to translate to a direction, from 0 to 360.

## Returns

`string`: the direction string that this yaw would correspond to.

## Remarks

This function uses the Mariner's compass, which has 128 points and has some direction strings not typically seen outside specific applications or domains. This function includes these rarer points for completeness.

This function is a utility function provided so that it is one less thing you need to implement. For only 8 or 16 names, see `dir_to_string()` in rotation.nvgt.

## Exceptions

An assertion fails if the yaw is less than 0 or greater than 360.

## Example

```NVGT
#include "basic_character_controller.nvgt"

void main() {
	alert("Directions", translate_yaw_to_direction(0) + ", " + translate_yaw_to_direction(45) + ", " + translate_yaw_to_direction(50)); // North, Northeast, Northeast Half East
}
```