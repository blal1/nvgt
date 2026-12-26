package nvgt;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** An object of the class audio_engine. */
public final class AudioEngine extends NvgtObject {
	public static final int DURATIONS_IN_FRAMES = 1, NO_AUTO_START = 2;
	/** Plays nothing by itself, the program fetches the output with {@link #read}. */
	public static final int NO_DEVICE = 4;
	public static final int NO_CLIP = 8;
	/** Volumes in decibels, pan and pitch in percent. */
	public static final int PERCENTAGE_ATTRIBUTES = 16;

	/** The flags are the constants of this class, combined with |. 0 chooses the default rate or number of channels. */
	public AudioEngine(Engine engine, int flags, int sampleRate, int channels) {
		super(engine, Native.create((_, id) -> Native.AUDIO_CREATE.call(engine.id, flags, sampleRate, channels, id)));
	}
	/** Refers to an object of this class that a script has returned. The original is closed separately. */
	public AudioEngine(NvgtObject original) { super(original); }

	/** Makes sounds of scripts use this audio engine from now on. */
	public void setDefault() { use((_, id) -> Native.AUDIO_SET_DEFAULT.call(id)); }
	/** Fetches the output of an engine without a device as interleaved samples. The length must be a multiple of the number of channels. Returns the number of frames. */
	public int read(float[] samples) {
		int channels = Math.toIntExact((long) get("channels"));
		if (channels == 0 || samples.length == 0 || samples.length % channels != 0) throw new IllegalArgumentException("the length must be a multiple of " + channels);
		long[] result = new long[1];
		use((arena, id) -> {
			MemorySegment buffer = arena.allocate(JAVA_FLOAT, samples.length), frames = arena.allocate(JAVA_LONG);
			Native.AUDIO_READ.call(id, buffer, (long) (samples.length / channels), frames);
			result[0] = frames.get(JAVA_LONG, 0);
			MemorySegment.copy(buffer, JAVA_FLOAT, 0, samples, 0, (int) result[0] * channels);
		});
		return (int) result[0];
	}
	/** Each vector is an array of x, y and z, or null to keep the current one. The index is 0 if there is only one listener. */
	public void setListener(int index, float[] position, float[] direction, float[] worldUp) {
		use((arena, id) -> Native.AUDIO_SET_LISTENER.call(id, index, vector(arena, position), vector(arena, direction), vector(arena, worldUp)));
	}
	private static MemorySegment vector(Arena arena, float[] vector) {
		if (vector == null) return MemorySegment.NULL;
		if (vector.length != 3) throw new IllegalArgumentException("a vector must have 3 numbers");
		return arena.allocateFrom(JAVA_FLOAT, vector);
	}
}
