package nvgt;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.ref.Reference;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.Objects;
import java.util.Queue;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.function.BiConsumer;

/**
 * The engine of NVGT. There can only be one at a time in a process.
 *
 * <p>The thread that creates it is the main thread. Methods that say so can only be used there, all others on any platform thread. Don't use virtual threads.
 *
 * <p>Arguments can be null, a Boolean, a number, a String, a byte[] for a string that isn't text, or an {@link NvgtObject}. Results are of the type Boolean, Long, Double, String or NvgtObject. An integer that is too large for a Long is a BigInteger, and a string that isn't valid UTF-8 is a byte[].
 */
public final class Engine implements AutoCloseable {
	private static final MethodHandle ON_LOG, ON_CALL;
	static {
		try {
			MethodHandles.Lookup lookup = MethodHandles.lookup();
			ON_LOG = lookup.findVirtual(Engine.class, "onLog", MethodType.methodType(void.class, MemorySegment.class, int.class, MemorySegment.class));
			ON_CALL = lookup.findVirtual(Engine.class, "onCall", MethodType.methodType(int.class, HostFunction.class, MemorySegment.class, MemorySegment.class, long.class, MemorySegment.class));
		} catch (ReflectiveOperationException e) {
			throw new ExceptionInInitializerError(e);
		}
	}

	static volatile Path library;
	final long id;
	final Queue<Long> abandoned = new ConcurrentLinkedQueue<>(); // Objects that the garbage collector has found.
	private final Thread mainThread = Thread.currentThread();
	private final BiConsumer<LogLevel, String> log;
	private final Arena callbacks = Arena.ofShared(); // What the library has a pointer to. Closed when it can't call anything anymore.
	private boolean closed;

	/** The library to load. Must be called before anything else is used. Otherwise it's the path in the environment variable NVGT_LIBRARY, or else a library in the folders of java.library.path. */
	public static void setLibrary(Path path) { library = path; }
	/** The version of NVGT. */
	public static String version() { return Native.text((MemorySegment) Native.GET_VERSION.invoke()); }

	/** Creates the engine on the current thread. */
	public Engine() { this(null); }
	/** The function receives exceptions that no call could return, and warnings of the compiler. It can be called on any thread, but never on 2 at once, and must not use the engine. */
	public Engine(BiConsumer<LogLevel, String> log) {
		int version = (int) Native.GET_API_VERSION.invoke();
		if (version >>> 16 != Native.API_VERSION >>> 16 || version < Native.API_VERSION) throw new UnsupportedOperationException("version " + (version >>> 16) + "." + (version & 0xffff) + " of the interface of the NVGT library isn't supported");
		this.log = log;
		try {
			id = Native.create((arena, result) -> {
				MemorySegment options = arena.allocate(24, 8);
				options.set(JAVA_INT, 0, 24);
				if (log != null) options.set(ADDRESS, 8, callback(ON_LOG.bindTo(this), FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, ADDRESS)));
				Native.ENGINE_CREATE.call(options, result);
			});
		} catch (Throwable e) {
			callbacks.close();
			throw e;
		}
	}
	/**
	 * Destroys the engine with all scripts and objects. Main thread.
	 * @throws NvgtException if a thread is still using the engine, or this isn't the main thread. The engine continues to exist.
	 */
	@Override public void close() {
		if (closed) return;
		Native.ENGINE_DESTROY.call(id);
		closed = true;
		callbacks.close();
	}
	boolean isClosed() { return closed; }
	private MemorySegment callback(MethodHandle handle, FunctionDescriptor type) {
		return Linker.nativeLinker().upcallStub(handle, type, callbacks);
	}

	/** Continues coroutines and collects garbage. Call it regularly. Main thread. Returns the number of coroutines that still exist. */
	public int update() {
		releaseAbandoned();
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment count = arena.allocate(JAVA_INT);
			Native.ENGINE_UPDATE.call(id, count);
			return count.get(JAVA_INT, 0);
		}
	}
	/** The same as #pragma config, for scripts that are loaded afterwards. Main thread. */
	public void setOption(String name, String value) {
		try (Arena arena = Arena.ofConfined()) {
			Native.ENGINE_SET_OPTION.call(id, Native.string(arena, name), Native.string(arena, value));
		}
	}
	/** Main thread. */
	public void addIncludeDirectory(Path path) {
		try (Arena arena = Arena.ofConfined()) {
			Native.ENGINE_ADD_INCLUDE_DIRECTORY.call(id, Native.string(arena, path.toString()));
		}
	}
	/** The same as #pragma plugin. Main thread. */
	public void loadPlugin(String name) {
		try (Arena arena = Arena.ofConfined()) {
			Native.ENGINE_LOAD_PLUGIN.call(id, Native.string(arena, name));
		}
	}

	/** Offers a function to scripts that are loaded afterwards: {@code engine.register("int twice(int x)", a -> (long) a[0] * 2)}. Main thread. */
	public void register(String declaration, HostFunction function) {
		Objects.requireNonNull(function);
		MethodHandle handle = MethodHandles.insertArguments(ON_CALL, 0, this, function);
		try (Arena arena = Arena.ofConfined()) {
			Native.ENGINE_REGISTER_FUNCTION.call(id, Native.string(arena, declaration), callback(handle, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS)), MemorySegment.NULL);
		}
	}
	/** Only for a function that a script is calling: the type of an argument, counted from 0, such as "uint8". Tells what the script expects from a parameter that is declared as ?&amp;out. */
	public static String argumentType(int index) {
		return (String) Values.get(null, (arena, type) -> Native.GET_ARGUMENT_TYPE.call((long) index, type)); // Only objects need the engine.
	}

	/** Only for a function that a script is calling: the script that has called it. Fails with {@link ErrorCode#NOT_FOUND} if none did so directly, for example because it was passed to async. Refuse what isn't for every script in this case. Compare it with equals() to the scripts that you have loaded. While a script initializes its global variables, {@link #load} and {@link #compile} haven't returned yet, but what they return will be equal to this. */
	public Script callingScript() {
		return new Script(this, Native.create((_, script) -> Native.GET_CALLING_SCRIPT.call(script)));
	}

	/** Limits what the scripts that are loaded afterwards can use, with the rules of script_module::set_permissions, such as "*", "-group:filesystem" or the name of a registered function. Without any rule, they can only use the language itself. A script that uses anything else, or #include or #pragma, isn't loaded, which fails with {@link ErrorCode#ACCESS_DENIED}. Load plugins and register functions before you name them in a rule. This doesn't limit time or memory. Main thread. */
	public void setScriptPermissions(String... rules) {
		try (Arena arena = Arena.ofConfined()) {
			Native.ENGINE_SET_SCRIPT_PERMISSIONS.call(id, Script.strings(arena, rules), (long) rules.length);
		}
	}
	/** Lets the scripts that are loaded afterwards use everything again. Main thread. */
	public void removeScriptPermissions() { Native.ENGINE_SET_SCRIPT_PERMISSIONS.call(id, MemorySegment.NULL, 0L); }

	/** Loads a script and initializes its global variables. Main thread. */
	public Script load(Path path) {
		return new Script(this, Native.create((arena, script) -> Native.SCRIPT_LOAD_FILE.call(id, Native.string(arena, path.toString()), script)));
	}
	/** Compiles the text of a script. The name appears in messages, and relative includes are searched for in its folder. Main thread. */
	public Script compile(String name, String code) {
		byte[] bytes = code.getBytes(StandardCharsets.UTF_8);
		return new Script(this, Native.create((arena, script) -> {
			MemorySegment text = arena.allocate(bytes.length + 1L);
			text.asByteBuffer().put(bytes);
			Native.SCRIPT_LOAD_STRING.call(id, Native.string(arena, name), text, (long) bytes.length, script);
		}));
	}

	/** Calls a function that is built into NVGT, such as "ticks". */
	public Object call(String function, Object... arguments) { return invoke(Native.ENGINE_CALL, id, function, arguments); }
	/** A variable or property that is built into NVGT, such as "sound_master_volume". */
	public Object get(String name) { return get(Native.ENGINE_GET_GLOBAL, id, name); }
	public void set(String name, Object value) { set(Native.ENGINE_SET_GLOBAL, id, name, value); }
	/** Creates an object of a class that is built into NVGT. */
	public NvgtObject create(String type, Object... arguments) { return create(0, type, arguments); }

	/** Speaks and brailles through the screen reader that is running. Fails with {@link ErrorCode#NOT_FOUND} if there is none. */
	public void speak(String text, boolean interrupt) {
		try (Arena arena = Arena.ofConfined()) {
			Native.SPEECH_SPEAK.call(id, Native.string(arena, text), interrupt ? 1 : 0);
		}
	}
	public void stopSpeech() { Native.SPEECH_STOP.call(id); }
	/** The name of the screen reader that is running, or an empty string. */
	public String screenReader() { return (String) Values.get(this, (arena, name) -> Native.SPEECH_GET_SCREEN_READER.call(id, name)); }

	NvgtObject create(long script, String type, Object[] arguments) {
		Object[] array = arguments != null ? arguments : new Object[1];
		long[] result = new long[1];
		Values.pass(this, array, (arena, values) -> {
			MemorySegment object = arena.allocate(JAVA_LONG);
			Native.OBJECT_CREATE.call(id, script, Native.string(arena, type), values, (long) array.length, object);
			result[0] = object.get(JAVA_LONG, 0);
		});
		return new NvgtObject(this, result[0]);
	}
	Object invoke(Native.Function function, long target, String name, Object[] arguments) {
		releaseAbandoned();
		Object[] array = arguments != null ? arguments : new Object[1]; // This is what Java makes of a single null.
		Object[] result = new Object[1], given = array.clone();
		Values.pass(this, array, (arena, values) -> result[0] = Values.get(this, (_, value) -> function.call(target, Native.string(arena, name), values, (long) array.length, value)));
		Reference.reachabilityFence(given);
		return result[0];
	}
	Object get(Native.Function function, long target, String name) {
		return Values.get(this, (arena, value) -> function.call(target, Native.string(arena, name), value));
	}
	void set(Native.Function function, long target, String name, Object value) {
		try (Arena arena = Arena.ofConfined()) {
			function.call(target, Native.string(arena, name), Values.of(arena, value));
		}
		Reference.reachabilityFence(value);
	}
	/** The garbage collector works on a thread of its own, where the destructor of a script class shouldn't run. */
	private void releaseAbandoned() {
		if (Thread.currentThread() != mainThread) return;
		for (Long object; (object = abandoned.poll()) != null;) Native.OBJECT_RELEASE.invoke(object);
	}

	// An exception that leaves one of these would end the process.
	private void onLog(MemorySegment userData, int level, MemorySegment text) {
		try {
			log.accept(level == 2 ? LogLevel.WARNING : LogLevel.ERROR, Native.text(text));
		} catch (Throwable e) {} // There is nobody to tell.
	}
	private int onCall(HostFunction function, MemorySegment userData, MemorySegment pointer, long count, MemorySegment result) {
		Object[] given = new Object[(int) count];
		try {
			MemorySegment values = pointer.reinterpret(count * Values.SIZE);
			for (int i = 0; i < count; i++) given[i] = Values.read(this, Values.at(values, i));
			Object[] arguments = given.clone();
			Values.give(result.reinterpret(Values.SIZE), function.call(arguments));
			for (int i = 0; i < count; i++) {
				if (arguments[i] == given[i]) continue;
				try (Arena arena = Arena.ofConfined()) {
					MemorySegment changed = Values.allocate(arena, 1);
					Values.give(changed, arguments[i]);
					Native.VALUE_CLEAR.invoke(Values.at(values, i));
					Values.at(values, i).copyFrom(changed);
				}
			}
			return 0;
		} catch (Throwable e) {
			int code = e instanceof NvgtException n && n.number != 0 ? n.number : ErrorCode.UNKNOWN.number;
			try (Arena arena = Arena.ofConfined()) {
				String message = e.getMessage() != null ? e.getMessage() : e.toString();
				Native.SET_ERROR.invoke(code, Native.string(arena, message.replace('\0', ' ')));
			} catch (Throwable another) {} // The script receives a general message.
			return code;
		} finally {
			for (Object x : given) if (x instanceof NvgtObject o) o.close();
		}
	}
}
