package nvgt;

import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;
import static java.lang.foreign.ValueLayout.JAVA_SHORT;

import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.nio.file.Path;
import java.time.Duration;

/** An object of the class sound. The methods of {@link Mixer} only work while something is loaded. */
public final class Sound extends Mixer {
	/** Uses the default audio engine if this one is null. */
	public Sound(Engine engine, AudioEngine audio) { super(engine, audio, Native.SOUND_CREATE); }
	/** Refers to an object of this class that a script has returned. The original is closed separately. */
	public Sound(NvgtObject original) { super(original); }

	/** Loads a file from the disk. */
	public void load(Path path) { open(Native.SOUND_LOAD, path.toString(), null); }
	public void load(Pack pack, String name) { open(Native.SOUND_LOAD, name, pack); }
	/** Reads a file from the disk while it plays. */
	public void stream(Path path) { open(Native.SOUND_STREAM, path.toString(), null); }
	public void stream(Pack pack, String name) { open(Native.SOUND_STREAM, name, pack); }
	private void open(Native.Function function, String path, Pack pack) {
		use((arena, id) -> function.call(id, Native.string(arena, path), idOf(pack)));
		Reference.reachabilityFence(pack);
	}
	/** Loads the content of a file in any supported format. */
	public void load(byte[] data) { use((arena, id) -> Native.SOUND_LOAD_MEMORY.call(id, arena.allocateFrom(JAVA_BYTE, data), (long) data.length)); }

	/** Loads interleaved samples, here and in the next functions. */
	public void loadPcm(float[] samples, int sampleRate, int channels) { use((arena, id) -> pcm(id, arena.allocateFrom(JAVA_FLOAT, samples), 5, sampleRate, channels)); }
	public void loadPcm(int[] samples, int sampleRate, int channels) { use((arena, id) -> pcm(id, arena.allocateFrom(JAVA_INT, samples), 4, sampleRate, channels)); }
	public void loadPcm(short[] samples, int sampleRate, int channels) { use((arena, id) -> pcm(id, arena.allocateFrom(JAVA_SHORT, samples), 2, sampleRate, channels)); }
	/** These samples are unsigned. */
	public void loadPcm(byte[] samples, int sampleRate, int channels) { use((arena, id) -> pcm(id, arena.allocateFrom(JAVA_BYTE, samples), 1, sampleRate, channels)); }
	private static void pcm(long id, MemorySegment samples, int format, int sampleRate, int channels) {
		Native.SOUND_LOAD_PCM.call(id, samples, samples.byteSize(), format, sampleRate, channels);
	}

	public void play() { use((_, id) -> Native.SOUND_PLAY.call(id, 0)); }
	public void playLooped() { use((_, id) -> Native.SOUND_PLAY.call(id, 1)); }
	public void pause() { use((_, id) -> Native.SOUND_PAUSE.call(id)); }
	public void stop() { use((_, id) -> Native.SOUND_STOP.call(id)); }
	public void seek(Duration position) { use((_, id) -> Native.SOUND_SEEK.call(id, Math.max(position.toMillis(), 0))); }
	public Duration position() { return time(0); }
	public Duration length() { return time(1); }
	private Duration time(int index) {
		long[] result = new long[1];
		use((arena, id) -> {
			MemorySegment times = arena.allocate(JAVA_LONG, 2);
			Native.SOUND_GET_TIME.call(id, times, times.asSlice(8));
			result[0] = times.getAtIndex(JAVA_LONG, index);
		});
		return Duration.ofMillis(result[0]);
	}
	public boolean playing() {
		boolean[] result = new boolean[1];
		use((arena, id) -> {
			MemorySegment playing = arena.allocate(JAVA_INT);
			Native.SOUND_GET_PLAYING.call(id, playing);
			result[0] = playing.get(JAVA_INT, 0) != 0;
		});
		return result[0];
	}
}
