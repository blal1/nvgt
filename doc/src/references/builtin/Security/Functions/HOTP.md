# HOTP
Generate a one-time password based on a counter (HOTP), as specified in RFC 4226.

`uint HOTP(const string&in key, uint64 counter, uint digits = 6);`

## Arguments:
* const string&in key: the secret key, as raw bytes.
* uint64 counter: the value that changes for each password.
* uint digits = 6: the number of digits of the password, from 1 to 9. With any other value, there are 6 digits.

## Returns:
uint: the one-time password.

## Remarks:
These are the codes that authenticator apps display. Both sides know the same secret key and the same counter, so they can compute the same code, and a code that somebody overhears is no longer useful once the counter has changed. The algorithm uses HMAC with SHA-1, as the standard requires.

Most apps use a variant called TOTP, where the counter is the number of periods of 30 seconds since the first of January 1970. To implement it, pass `TIME_STAMP / 30` as the counter.

Authenticator apps give or ask for the key in base32. Pass it to string_base32_normalize then string_base32_decode to obtain the raw bytes. Generate a new key for each user with random_bytes, 20 bytes being the usual size.

The result is a number, so the zeros at its beginning are lost. Use format_int to display them, as in the example.

On the server, accept each code only once, and limit the number of tries, as there are only a million codes of 6 digits. The key has to stay secret: checking codes in a program that runs on the computer of the player protects nothing.

## Example:
```NVGT
void main() {
	string key = "12345678901234567890"; // The key of the examples in the standard.
	for (uint counter = 0; counter < 3; counter++)
		alert("Counter " + counter, format_int(HOTP(key, counter), "0", 6)); // Displays 755224, 287082, then 359152.
	// The code that an authenticator app would display now.
	string app_key = string_base32_decode(string_base32_normalize("gezd gnbv gy3t qojq gezd gnbv gy3t qojq"));
	alert("Current code", format_int(HOTP(app_key, TIME_STAMP / 30), "0", 6));
}
```
