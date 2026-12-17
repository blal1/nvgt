# HOTP
Generate an HMAC-based One-Time Password (HOTP) as specified in RFC 4226.

`uint HOTP(const string&in key, uint64 counter, uint digits = 6);`

## Arguments:
* const string&in key: the shared secret key.
* uint64 counter: the counter value that changes for each password generated.
* uint digits: the number of digits in the resulting password (1-9, default 6).

## Returns:
uint: the generated one-time password as an unsigned integer.

## Remarks:
HOTP is a standard algorithm for generating one-time passwords based on a shared secret key and an incrementing counter. It is commonly used in two-factor authentication systems.

The key should be a secret value shared between the server and client. The counter should be incremented after each successful authentication.

TOTP (Time-based One-Time Password) can be implemented using this function by deriving the counter from the current time (typically `TIME_STAMP / 30`).

The resulting password is a numeric value. To display it with leading zeros, format it appropriately:
```
string password_str = string(HOTP(key, counter, 6));
while (password_str.length() < 6) password_str = "0" + password_str;
```

## Example:
```NVGT
void main() {
	string secret = "12345678901234567890"; // Shared secret
	uint64 counter = 1;
	uint otp = HOTP(secret, counter, 6);
	alert("One-Time Password", otp);
	
	// For TOTP, use time-based counter
	uint64 time_counter = TIME_STAMP / 30;
	uint totp = HOTP(secret, time_counter, 6);
	alert("Time-based OTP", totp);
}
```
