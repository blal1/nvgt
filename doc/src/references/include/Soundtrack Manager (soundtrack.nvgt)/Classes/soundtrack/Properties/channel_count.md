# channel_count
The number of channels that have been added to the soundtrack.

`int soundtrack::channel_count;`

## Remarks:
This property is incremented each time `add_channel` is called. It's primarily used internally for error reporting to identify which channel contains an error.

## Example:

```NVGT
#include "soundtrack.nvgt"

void main() {
	soundtrack music;
	println("Channels: " + music.channel_count);  // 0
	music.add_channel("o4 l4 CDEF");
	println("Channels: " + music.channel_count);  // 1
	music.add_channel("o3 l2 CG");
	println("Channels: " + music.channel_count);  // 2
}
```
