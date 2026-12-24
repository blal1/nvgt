# remquo
Computes the IEEE remainder and also returns part of the quotient.

```NVGT
float remquo(float a, float b, int&out quo);
double remquo(double a, double b, int&out quo);
```

## Arguments
* float/double a: the dividend.
* float/double b: the divisor.
* int&out quo: receives the quotient rounded to the nearest integer, of which only the sign and the last 3 bits are guaranteed to be right.

## Returns
float/double: the IEEE remainder of a/b (same as the `remainder` function).

## Remarks
This function computes the same remainder as the `remainder` function, but also provides information about the quotient through the quo output parameter.

The quo parameter receives a value whose sign matches the sign of a/b, and whose magnitude contains at least the 3 least significant bits of the integral quotient. So the quotient is reliable as long as it is between -7 and 7; if you need larger ones, use `round(a / b, 0)` instead.

Special cases follow the same rules as `remainder`.

## Example
```NVGT
void main() {
	int quotient;
	double rem = remquo(10.3, 3.0, quotient);
	alert("remquo", "remquo(10.3, 3.0) = " + rem + "\nquotient: " + quotient);
	// rem is about 1.3, quotient is 3
}
```
