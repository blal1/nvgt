package nvgt;

import static java.lang.foreign.ValueLayout.JAVA_BYTE;

import java.lang.foreign.MemorySegment;
import java.nio.file.Path;

/** An object of the class pack_file. */
public final class Pack extends NvgtObject {
	private Pack(Engine engine, Native.Function function, Path path, String key) {
		super(engine, Native.create((arena, id) -> function.call(engine.id, Native.string(arena, path.toString()), Native.string(arena, key), id)));
	}
	/** Refers to an object of this class that a script has returned. The original is closed separately. */
	public Pack(NvgtObject original) { super(original); }
	/** The key can be null, here and in the next function. */
	public static Pack open(Engine engine, Path path, String key) { return new Pack(engine, Native.PACK_OPEN, path, key); }
	/** Replaces an existing file. The pack is complete after {@link #finish}. */
	public static Pack create(Engine engine, Path path, String key) { return new Pack(engine, Native.PACK_CREATE, path, key); }

	public void add(String name, Path path) { use((arena, id) -> Native.PACK_ADD_FILE.call(id, Native.string(arena, path.toString()), Native.string(arena, name))); }
	public void add(String name, byte[] data) { use((arena, id) -> Native.PACK_ADD_MEMORY.call(id, Native.string(arena, name), arena.allocateFrom(JAVA_BYTE, data), (long) data.length)); }
	/** The content of a file. */
	public byte[] read(String name) {
		byte[][] result = new byte[1][];
		use((arena, id) -> {
			MemorySegment data = Values.allocate(arena, 1);
			Native.PACK_READ.call(id, Native.string(arena, name), data);
			try {
				result[0] = Values.bytes(data);
			} finally {
				Values.clear(data);
			}
		});
		return result[0];
	}
	/** Finishes and closes the file. {@link #close} alone, which releases this reference, doesn't tell about errors. */
	public void finish() { use((_, id) -> Native.PACK_CLOSE.call(id)); }
}
