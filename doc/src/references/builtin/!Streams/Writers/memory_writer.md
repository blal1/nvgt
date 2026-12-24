# memory_writer
Writes a block of memory at a given address.

1. `memory_writer();`
2. `memory_writer(uint64 address, uint64 size, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* uint64 address: the address of the first byte.
* uint64 size: the number of bytes that can be written.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This is a low level tool for scripts that share memory with a library. For ordinary data in memory, use the datastream class.

Nothing checks that the address is valid or that the block really has this size. A mistake here can crash the program or damage its data. The memory must stay allocated as long as the stream is in use, and closing the stream doesn't free it.

## Example:
```NVGT
void main() {
	uint64 block = memory_allocate(8);
	memory_writer output(block, 8);
	output.write_int(5);
	output.write_int(7);
	output.close();
	memory_reader input(block, 8);
	int first = input.read_int();
	int second = input.read_int();
	input.close();
	memory_free(block);
	alert("example", first + second); // Displays 12.
}
```
