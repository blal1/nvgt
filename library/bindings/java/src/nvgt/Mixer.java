package nvgt;

import java.lang.ref.Reference;

/** An object of the class mixer. */
public sealed class Mixer extends NvgtObject permits Sound {
	/** Uses the default audio engine if this one is null. */
	public Mixer(Engine engine, AudioEngine audio) { this(engine, audio, Native.MIXER_CREATE); }
	/** Refers to an object of this class that a script has returned. The original is closed separately. */
	public Mixer(NvgtObject original) { super(original); }
	Mixer(Engine engine, AudioEngine audio, Native.Function create) {
		super(engine, Native.create((_, id) -> create.call(engine.id, idOf(audio), id)));
		Reference.reachabilityFence(audio);
	}

	public void setVolume(float volume) { use((_, id) -> Native.MIXER_SET_VOLUME.call(id, volume)); }
	public void setPan(float pan) { use((_, id) -> Native.MIXER_SET_PAN.call(id, pan)); }
	public void setPitch(float pitch) { use((_, id) -> Native.MIXER_SET_PITCH.call(id, pitch)); }
	/** Also enables spatialization. */
	public void setPosition(float x, float y, float z) { use((_, id) -> Native.MIXER_SET_POSITION.call(id, x, y, z)); }
	/** The parent can be null, and must not be a sound. */
	public void setParent(Mixer parent) {
		use((_, id) -> Native.MIXER_SET_PARENT.call(id, idOf(parent)));
		Reference.reachabilityFence(parent);
	}
}
