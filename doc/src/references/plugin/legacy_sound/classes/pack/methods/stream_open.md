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
* uint offset: the new position, or the number of bytes to move (5). See the remarks for how to move backward.
* int origin: 0 to move to a position counted from the beginning, 1 to move relative to the current position, or 2 to move relative to the end (5).

## Returns:
* stream_open: the number of the new stream, or 0xffffffff on failure.
* stream_read: the data, which is shorter than you asked for if less is left, or an empty string at the end or if there is no such stream.
* stream_pos: the current position, or 0xffffffff if there is no such stream.
* stream_size: the size of the file, or 0 if there is no such stream.
* stream_seek: 1 on success, 0 on failure.
* stream_close: true if the stream was closed, false otherwise.

## Remarks:
To move backward, pass a negative offset converted to uint, such as `uint(-10)`. With origin 2 the offset must be negative, because a stream can't be moved to the end of the file or beyond.

Close each stream when you are done with it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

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
	while (p.stream_pos(stream) < p.stream_size(stream)) text += p.stream_read(stream, 4096);
	p.stream_close(stream);
	alert("Story", text);
}
```
