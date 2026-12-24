# stream_open, stream_read, stream_pos, stream_size, stream_seek, stream_close
These methods read a file from a pack one part after another, without keeping track of the position yourself.

1. `uint pack::stream_open(const string&in pack_filename, uint offset_in_file);`
2. `string pack::stream_read(uint index, uint read_byte_count);`
3. `uint pack::stream_pos(uint index);`
4. `uint pack::stream_size(uint index);`
5. `uint pack::stream_seek(uint index, uint offset, int origin);`
6. `bool pack::stream_close(uint index);`

## Arguments:
* const string&in pack_filename: the file to read (1).
* uint offset_in_file: the position to begin at, in bytes (1).
* uint index: the number of the stream, as returned by `stream_open()`.
* uint read_byte_count: the number of bytes to read (2).
* uint offset: the new position, or the number of bytes to move forward (5).
* int origin: 0 to move to a position counted from the beginning, or 1 to move forward from the current position (5). Moving relative to the end does not work.

## Returns:
* stream_open: the number of the new stream, or 0xffffffff on failure.
* stream_read: the data. The string always has the length you asked for. If less data is left, the rest is filled with null characters.
* stream_pos: the current position, or 0xffffffff if there is no such stream.
* stream_size: the size of the file, or 0 if there is no such stream.
* stream_seek: 1 on success, 0 on failure.
* stream_close: true if the stream was closed, false otherwise.

## Remarks:
Because of the padding, never ask `stream_read()` for more than `stream_size()` minus `stream_pos()` bytes. Close each stream when you are done with it.

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	pack p;
	if (!p.open("data.dat")) return;
	uint stream = p.stream_open("story.txt", 0);
	if (stream == 0xffffffff) return;
	string text;
	while (p.stream_pos(stream) < p.stream_size(stream)) {
		uint left = p.stream_size(stream) - p.stream_pos(stream);
		text += p.stream_read(stream, left < 4096 ? left : 4096);
	}
	p.stream_close(stream);
	alert("Story", text);
}
```
