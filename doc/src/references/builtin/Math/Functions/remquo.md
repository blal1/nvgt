# remquo
Computes the IEEE remainder and also returns part of the quotient.

```NVGT
float remquo(float a, float b, int&out quo);
double remquo(double a, double b, int&out quo);
```

## Arguments
* float/double a: the dividend.
* float/double b: the divisor.
* int&out quo: receives the sign and at least the last 3 bits of the quotient.

## Returns
float/double: the IEEE remainder of a/b (same as the `remainder` function).

## Remarks
This function computes the same remainder as the `remainder` function, but also provides information about the quotient through the quo output parameter.

The quo parameter receives a value whose sign matches the sign of a/b, and whose magnitude contains at least the 3 least significant bits of the integral quotient. This is useful for reducing arguments to periodic functions by large amounts without losing too much precision.

Special cases follow the same rules as `remainder`.

## Example
```NVGT
void main() {
	int quotient;
	double rem = remquo(10.3, 3.0, quotient);
	alert("remquo", "remquo(10.3, 3.0) = " + rem + "\nquotient bits: " + quotient);
	// rem is about 1.3, quotient is 3
}
```
