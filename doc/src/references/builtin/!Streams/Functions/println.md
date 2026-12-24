# println
Write values to the console, and end the line.

`void println(const ?&in value1 = null, const ?&in value2 = null, ...);`

## Arguments:
* const ?&in value1, value2 and so on: up to 16 values of any type.

## Remarks:
This function is the same as print, except that it ends the line after the last value. See print for how values are converted.

As the text appears immediately, this is a simple way to follow what a script is doing while you look for a bug.

## Example:
```NVGT
#pragma console
void main() {
	int health = 80;
	int[] scores = {10, 25, 5};
	println("Health:", health); // A space is added between the values.
	println("Scores:", scores);
}
```
