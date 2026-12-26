package nvgt;

import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.math.BigInteger;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.StandardCharsets;

/** Converts between objects of Java and arrays of the structure nvgt_value. */
final class Values {
	static final long SIZE = 24;
	private static final int NULL = 0, BOOL = 1, INT = 2, UINT = 3, FLOAT = 4, STRING = 5, OBJECT = 6;
	private static final BigInteger UINT64_MAX = BigInteger.TWO.pow(64).subtract(BigInteger.ONE);

	static MemorySegment allocate(Arena arena, long count) {
		return arena.allocate(SIZE * count, 8);
	}
	static MemorySegment at(MemorySegment values, long index) {
		return values.asSlice(index * SIZE, SIZE);
	}
	static MemorySegment of(Arena arena, Object... objects) {
		MemorySegment values = allocate(arena, objects.length);
		for (int i = 0; i < objects.length; i++) write(arena, at(values, i), objects[i]);
		return values;
	}

	/** Fills a value that the library only reads, and that is valid for as long as the arena. */
	static void write(Arena arena, MemorySegment value, Object x) {
		switch (x) {
			case null -> set(value, NULL, 0, 0);
			case Boolean b -> set(value, BOOL, 0, b ? 1 : 0);
			case Byte n -> set(value, INT, 0, n);
			case Short n -> set(value, INT, 0, n);
			case Integer n -> set(value, INT, 0, n);
			case Long n -> set(value, INT, 0, n);
			case BigInteger n when n.bitLength() < 64 -> set(value, INT, 0, n.longValue());
			case BigInteger n when n.signum() > 0 && n.compareTo(UINT64_MAX) <= 0 -> set(value, UINT, 0, n.longValue());
			case BigInteger n -> throw new IllegalArgumentException(n + " doesn't fit into 64 bits");
			case Float n -> set(value, FLOAT, 0, Double.doubleToRawLongBits(n));
			case Double n -> set(value, FLOAT, 0, Double.doubleToRawLongBits(n));
			case String s -> writeBytes(arena, value, s.getBytes(StandardCharsets.UTF_8));
			case byte[] b -> writeBytes(arena, value, b);
			case NvgtObject o -> set(value, OBJECT, 0, o.id());
			default -> throw new IllegalArgumentException("scripts don't understand objects of the class " + x.getClass().getName());
		}
	}
	private static void writeBytes(Arena arena, MemorySegment value, byte[] bytes) {
		MemorySegment copy = arena.allocate(bytes.length + 1L); // Filled with 0, so there is one at the end.
		MemorySegment.copy(bytes, 0, copy, JAVA_BYTE, 0, bytes.length);
		set(value, STRING, bytes.length, copy.address());
	}
	private static void set(MemorySegment value, int type, long length, long data) {
		value.set(JAVA_INT, 0, type);
		value.set(JAVA_INT, 4, 0);
		value.set(JAVA_LONG, 8, length);
		value.set(JAVA_LONG, 16, data);
	}

	/** Copies a value that stays the property of the library. */
	static Object read(Engine engine, MemorySegment value) {
		long data = value.get(JAVA_LONG, 16);
		return switch (value.get(JAVA_INT, 0)) {
			case NULL -> null;
			case BOOL -> data != 0;
			case INT -> data;
			case UINT -> data >= 0 ? (Object) data : new BigInteger(Long.toUnsignedString(data));
			case FLOAT -> Double.longBitsToDouble(data);
			case STRING -> {
				byte[] bytes = bytes(value);
				try {
					yield StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(bytes)).toString();
				} catch (CharacterCodingException e) {
					yield bytes;
				}
			}
			case OBJECT -> {
				try (Arena arena = Arena.ofConfined()) {
					MemorySegment copy = allocate(arena, 1);
					Native.VALUE_COPY.call(copy, value);
					yield new NvgtObject(engine, copy.get(JAVA_LONG, 16));
				}
			}
			default -> throw new UnsupportedOperationException("the library returned a value of an unknown type");
		};
	}
	static byte[] bytes(MemorySegment value) {
		long length = value.get(JAVA_LONG, 8);
		return length == 0 ? new byte[0] : MemorySegment.ofAddress(value.get(JAVA_LONG, 16)).reinterpret(length).toArray(JAVA_BYTE);
	}
	/** Stores a copy that belongs to the library. */
	static void give(MemorySegment target, Object x) {
		try (Arena arena = Arena.ofConfined()) {
			Native.VALUE_COPY.call(target, of(arena, x));
		}
	}
	/** Clears values that the library has filled, or may have. Does nothing to those that belong to the program. */
	static void clear(MemorySegment values) {
		for (long i = 0; i < values.byteSize(); i += SIZE) Native.VALUE_CLEAR.invoke(values.asSlice(i, SIZE));
	}

	interface Getter {
		void get(Arena arena, MemorySegment value);
	}
	/** Calls a function that stores a value, and returns the value. */
	static Object get(Engine engine, Getter getter) {
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment value = allocate(arena, 1);
			getter.get(arena, value);
			try {
				return read(engine, value);
			} finally {
				clear(value);
			}
		}
	}
	interface Caller {
		void call(Arena arena, MemorySegment arguments);
	}
	/** Calls a function with arguments, and stores the new values of parameters that are declared as &amp;out or &amp;inout in the array. */
	static void pass(Engine engine, Object[] arguments, Caller caller) {
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment values = of(arena, arguments), given = arena.allocate(values.byteSize(), 8).copyFrom(values);
			try {
				caller.call(arena, values);
				for (int i = 0; i < arguments.length; i++) {
					if (at(values, i).mismatch(at(given, i)) >= 0) arguments[i] = read(engine, at(values, i));
				}
			} finally {
				clear(values);
			}
		}
	}

	private Values() {}
}
