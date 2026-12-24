# datastreams
A stream is a sequence of bytes that a script reads or writes a piece at a time. Files, data kept in memory, compressed data, encoded data, encrypted data and the console are all handled this way in NVGT, and they all share the same functions: those of the datastream class. Once you know how to read a file, you also know how to read a file stored in a pack, or some text that is encoded in hexadecimal.

Start with the datastream class, which documents everything the streams have in common, then read about the file class. The other streams only add a constructor and sometimes a few functions of their own.

There are three kinds of streams:
* Sources, such as file and the plain datastream class, are where the data really is. Depending on how they are opened, they can be read, written, or both.
* Readers, such as hex_decoder and inflating_reader, can only be read. A reader is connected to another stream: when you read from it, it reads from the connected stream and transforms the data on the way.
* Writers, such as hex_encoder and deflating_writer, can only be written. A writer is connected to another stream too: what you write to it is transformed, then written to the connected stream.

## Connecting streams
Because a reader or a writer is itself a stream, another one can be connected to it. The data then goes through all of them in turn. The stream you use directly is the last one you create:

* To read a file that was compressed and then encoded in hexadecimal, connect a hex_decoder to the file, then an inflating_reader to the hex_decoder. Read from the inflating_reader.
* To write such a file, connect a hex_encoder to the file, then a deflating_writer to the hex_encoder. Write to the deflating_writer.

A stream keeps the one it is connected to alive, so a connected stream can be created directly in the constructor call of the next one, without a variable of its own.

Two rules avoid most mistakes:
* Close writers when you are done, starting with the one you write to. Many of them keep the last bytes until they are closed, so data is missing at the end of the file if you close the file first. Calling `close_all()` on the stream you write to closes the whole chain in the right order.
* Connect readers to streams that can be read, and writers to streams that can be written. Otherwise the constructor throws an exception, and the open function returns false.

A few streams don't change the data. The counting_reader and counting_writer streams count lines and characters as they go by, and the duplicating_reader and duplicating_writer streams copy them to other streams.

## Example
```NVGT
#pragma console
void main() {
	// Write three lines of text, compressed and then encoded in hexadecimal.
	deflating_writer output(hex_encoder(file("streams_example.txt", "w")));
	output.write("sword\nshield\nlantern\n");
	output.close_all(); // Closes the compressor, the encoder and the file, in this order.
	println("In the file: " + file_get_contents("streams_example.txt"));
	// Now read them back. Every read goes through the file, the decoder, the decompressor and the counter.
	counting_reader input(inflating_reader(hex_decoder(file("streams_example.txt", "r"))));
	while (true) {
		string line = input.read_line();
		if (input.fail) break; // There was nothing left to read.
		println("Line " + input.lines + ": " + line);
	}
	input.close_all();
	file_delete("streams_example.txt");
}
```
