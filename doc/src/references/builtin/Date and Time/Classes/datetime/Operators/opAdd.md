# opAdd
Return a new datetime that is later than this one by the length of a timespan.

`datetime@ datetime::opAdd(const timespan&in value) const;`

## Arguments:
* const timespan&in value: the length of time to add. A negative timespan gives an earlier datetime.

## Returns:
datetime@: the new datetime, leaving this one unchanged.

## Example:
```NVGT
void main() {
	datetime d(2024, 5, 8, 12);
	datetime later = d + timespan(0, 1, 30, 0, 0);
	alert("An hour and a half after noon", later.format("%H:%M")); // 13:30
}
```
