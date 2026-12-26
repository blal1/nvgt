package nvgt;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.OptionalInt;

/** A script that was loaded. It stays loaded until it or the engine is closed, even if the program forgets it. Two of these are equal if they stand for the same script. */
public final class Script implements AutoCloseable {
	private final Engine engine;
	private final long id;
	private boolean closed;

	Script(Engine engine, long id) {
		this.engine = engine;
		this.id = id;
	}
	@Override public boolean equals(Object other) { return other instanceof Script s && s.id == id; }
	@Override public int hashCode() { return Long.hashCode(id); }
	/**
	 * Unloads the script. Main thread.
	 * @throws NvgtException if the script is running, or this isn't the main thread. The script stays loaded.
	 */
	@Override public void close() {
		if (closed || engine.isClosed()) return;
		Native.SCRIPT_RELEASE.call(id);
		closed = true;
	}

	/** Runs main() until it and all coroutines have ended, then on_exit(). A script with app_iterate() instead of main() is run until it ends. The arguments become ARGS. Returns the exit code. Main thread. */
	public int run(String... arguments) {
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment code = arena.allocate(JAVA_INT);
			Native.SCRIPT_RUN.call(id, strings(arena, arguments), (long) arguments.length, code);
			return code.get(JAVA_INT, 0);
		}
	}
	/** Starts a script with app_iterate(), which is then run by the loop of the program. Calls app_init(). Returns the exit code if the script has already ended. Main thread. */
	public OptionalInt start(String... arguments) {
		return control((arena, running, code) -> Native.SCRIPT_START.call(id, strings(arena, arguments), (long) arguments.length, running, code));
	}
	/** Processes events, continues coroutines and calls app_iterate() once. Use this instead of {@link Engine#update} after {@link #start}. Returns the exit code if the script has ended. Main thread. */
	public OptionalInt iterate() {
		return control((_, running, code) -> Native.SCRIPT_ITERATE.call(id, running, code));
	}
	/** Ends a script early that was started with {@link #start}. Returns the exit code. Main thread. */
	public int stop() {
		return control((_, _, code) -> Native.SCRIPT_STOP.call(id, code)).getAsInt();
	}
	private interface Control {
		void call(Arena arena, MemorySegment running, MemorySegment code);
	}
	private static OptionalInt control(Control function) {
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment running = arena.allocate(JAVA_INT), code = arena.allocate(JAVA_INT);
			function.call(arena, running, code);
			return running.get(JAVA_INT, 0) != 0 ? OptionalInt.empty() : OptionalInt.of(code.get(JAVA_INT, 0));
		}
	}
	static MemorySegment strings(Arena arena, String[] strings) {
		MemorySegment pointers = arena.allocate(ADDRESS, strings.length + 1L);
		for (int i = 0; i < strings.length; i++) pointers.setAtIndex(ADDRESS, i, Native.string(arena, strings[i]));
		return pointers;
	}

	/** Compiles and executes statements that return nothing. Main thread. */
	public void execute(String code) { evaluate(code, null); }
	/** Compiles and executes statements that return something: {@code script.evaluate("return health * 2;", "int")}. Main thread. */
	public Object evaluate(String code, String returnType) {
		return Values.get(engine, (arena, value) -> Native.SCRIPT_EXECUTE.call(id, Native.string(arena, code), Native.string(arena, returnType), value));
	}
	/** Calls a function. Give its declaration instead of the name if several suit the arguments. If parameters are declared as &amp;out or &amp;inout, pass an Object[], in which their new values are stored. */
	public Object call(String function, Object... arguments) { return engine.invoke(Native.SCRIPT_CALL, id, function, arguments); }
	/** A global variable. */
	public Object get(String name) { return engine.get(Native.SCRIPT_GET_GLOBAL, id, name); }
	public void set(String name, Object value) { engine.set(Native.SCRIPT_SET_GLOBAL, id, name, value); }
	/** Creates an object of a class of this script or of NVGT. */
	public NvgtObject create(String type, Object... arguments) { return engine.create(id, type, arguments); }
}
