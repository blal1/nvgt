package nvgt;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Cleaner;
import java.lang.ref.Reference;
import java.util.Queue;
import java.util.concurrent.atomic.AtomicLong;

/**
 * A reference to an object of a script or of NVGT.
 *
 * <p>Close it when it's no longer needed. References that are forgotten are released on the main thread, by the next {@link Engine#update} or call after the garbage collector has found them.
 */
public sealed class NvgtObject implements AutoCloseable permits AudioEngine, Mixer, Pack, Variable {
	private static final Cleaner CLEANER = Cleaner.create();
	/** What is left of an object when it's collected, so it must not refer to it. */
	private record State(AtomicLong id, Queue<Long> abandoned) implements Runnable {
		@Override public void run() {
			long old = id.getAndSet(0);
			if (old != 0) abandoned.add(old);
		}
	}
	final Engine engine;
	private final State state;
	private final Cleaner.Cleanable cleanable;

	NvgtObject(Engine engine, long id) {
		this.engine = engine;
		state = new State(new AtomicLong(id), engine.abandoned);
		cleanable = CLEANER.register(this, state);
	}
	NvgtObject(NvgtObject original) { this(original.engine, original.copy()); }

	/** Releases this reference. The object itself lives for as long as something else refers to it. */
	@Override public void close() {
		long old = state.id.getAndSet(0);
		if (old != 0) Native.OBJECT_RELEASE.invoke(old); // Only fails if the engine is gone, and the object with it.
		cleanable.clean();
	}
	long id() {
		long id = state.id.get();
		if (id == 0) throw new IllegalStateException("the object was closed");
		return id;
	}
	interface Use {
		void with(Arena arena, long id);
	}
	/** Keeps this object from being collected while a function uses it. */
	void use(Use function) {
		try (Arena arena = Arena.ofConfined()) {
			function.with(arena, id());
		} finally {
			Reference.reachabilityFence(this);
		}
	}
	static long idOf(NvgtObject object) { return object == null ? 0 : object.id(); }
	private long copy() {
		long[] result = new long[1];
		use((arena, _) -> {
			MemorySegment copy = Values.allocate(arena, 1);
			Native.VALUE_COPY.call(copy, Values.of(arena, this));
			result[0] = copy.get(JAVA_LONG, 16);
		});
		return result[0];
	}
	/** Another reference to the same object, which is closed separately. */
	public NvgtObject duplicate() { return new NvgtObject(engine, copy()); }

	/** Calls a method, see {@link Script#call}. */
	public Object call(String method, Object... arguments) {
		try {
			return engine.invoke(Native.OBJECT_CALL, id(), method, arguments);
		} finally {
			Reference.reachabilityFence(this);
		}
	}
	/** A property. */
	public Object get(String property) {
		try {
			return engine.get(Native.OBJECT_GET, id(), property);
		} finally {
			Reference.reachabilityFence(this);
		}
	}
	public void set(String property, Object value) {
		try {
			engine.set(Native.OBJECT_SET, id(), property, value);
		} finally {
			Reference.reachabilityFence(this);
		}
	}
	/** The name of the class. */
	public String type() {
		try {
			return (String) Values.get(engine, (_, name) -> Native.OBJECT_GET_TYPE.call(id(), name));
		} finally {
			Reference.reachabilityFence(this);
		}
	}
}
