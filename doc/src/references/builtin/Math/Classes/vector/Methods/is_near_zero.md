# is_near_zero
Check whether the vector is so short that it is practically zero.

`bool vector::is_near_zero(float max_dist_sq = 1.0e-12f) const;`

## Arguments:
* float max_dist_sq = 1.0e-12f: the largest squared length that counts as zero.

## Returns:
bool: true if the vector's squared length is no more than max_dist_sq.

## Example:
```NVGT
void main() {
	vector position(0, 0, 0);
	for (int i = 0; i < 10; i++) position += vector(0.1, 0, 0);
	vector rest = position - vector(1, 0, 0);
	alert("Exactly zero", rest.x == 0); // false, because of a tiny rounding error.
	alert("Near zero", rest.is_near_zero()); // true
}
```
