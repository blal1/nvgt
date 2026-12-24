# refstring
A reference-counted string wrapper for sharing strings between contexts.

The refstring class wraps a standard string in a reference-counted object, allowing the string to be shared between different parts of your code without copying.

## Constructor:
`refstring();`

## Properties:
* `string str`: the underlying string value.

## Remarks:
The refstring type is useful when you need to share a string between multiple objects or callbacks while ensuring the string remains valid as long as any reference to it exists.

Unlike a regular string which is passed by value and copied, a refstring is a reference type that is passed by handle. Multiple handles can point to the same refstring, and changes made through one handle are visible through all others.

The refstring is automatically deleted when no more handles reference it.

## Example:
```NVGT
void main() {
	// Create a refstring
	refstring@ rs = refstring();
	rs.str = "Hello, World!";
	
	// Share the reference
	refstring@ rs2 = rs;
	
	// Both point to the same string
	alert("Original", rs.str);
	alert("Shared", rs2.str);
	
	// Modify through one reference
	rs2.str = "Modified!";
	
	// Change is visible through both
	alert("Original after modify", rs.str);
	alert("Shared after modify", rs2.str);
}
```
