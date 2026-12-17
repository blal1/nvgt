# acosf
Returns the arc cosine (inverse cosine) of a value (single-precision version).

```NVGT
float acosf(float x);
```

## Arguments
* float x: the value whose arc cosine is to be calculated. Must be in the range [-1, 1].

## Returns
float: the arc cosine of the value in radians, in the range [0, PI].

## Remarks
This is the single-precision (float) version of the arc cosine function. For double precision, use `acos`.

The arc cosine is the inverse of the cosine function: if y = cos(x), then x = acos(y).

Special cases:
* acosf(1) = 0
* acosf(0) = PI/2
* acosf(-1) = PI
* acosf(x) = NaN if |x| > 1

## Example
```NVGT
void main() {
	float value = 0.0f;
	alert("acosf", "acos(0) = " + acosf(value) + " radians"); // approximately PI/2
}
```
