# Token generation include
This include generates random strings of any length, from letters, digits, symbols or a set of characters that you choose. They are useful as names for temporary files, codes to join a match, or identifiers.

The tokens come from NVGT's normal random number generator, which is meant for games. Don't use them as passwords or for anything else that an attacker must not be able to guess.

`#include "token_gen.nvgt"`

The include works on all platforms and needs no plugin.

## Example
```NVGT
#include "token_gen.nvgt"

void main() {
	alert("Match code", "Give this code to your friends: " + generate_token(6, TOKEN_NUMBERS));
}
```
