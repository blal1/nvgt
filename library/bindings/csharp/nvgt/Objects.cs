namespace Nvgt;

/// <summary>A reference to an object of a script or of NVGT.</summary>
/// <remarks>Dispose it when it's no longer needed. References that are forgotten are released on the main thread, by the next <see cref="Engine.Update"/> or call after the garbage collector has found them.</remarks>
public unsafe class ScriptObject : IDisposable {
	protected readonly Engine engine;
	nint id;
	internal ScriptObject(Engine engine, nint id) {
		this.engine = engine;
		this.id = id;
	}
	private protected ScriptObject(ScriptObject original) : this(original.engine, original.Copy()) {}
	~ScriptObject() {
		if (id != 0) engine.Abandon(id);
	}
	/// <summary>Releases this reference. The object itself lives for as long as something else refers to it.</summary>
	public void Dispose() {
		nint old = Interlocked.Exchange(ref id, 0);
		if (old != 0) _ = Native.nvgt_object_release(old); // Only fails if the engine is gone, and the object with it.
		GC.SuppressFinalize(this);
	}
	internal nint Id => id != 0 ? id : throw new ObjectDisposedException(GetType().Name);
	/// <summary>Checks a result, and keeps this object from being collected before the call that returned it has ended.</summary>
	private protected void Check(int result) {
		GC.KeepAlive(this);
		Native.Check(result);
	}
	/// <summary>Another reference to the same object, which is disposed separately.</summary>
	public ScriptObject Duplicate() => new(engine, Copy());
	private protected nint Copy() {
		RawValue copy, own = new() { Type = ValueKind.Object, Object = Id };
		Check(Native.nvgt_value_copy(&copy, &own));
		return copy.Object;
	}

	/// <summary>Calls a method, see <see cref="Script.Call"/>.</summary>
	public Value Call(string method, params Value[] arguments) {
		try {
			return engine.Invoke(&Native.nvgt_object_call, Id, method, arguments);
		} finally {
			GC.KeepAlive(this);
		}
	}
	/// <summary>A property.</summary>
	public Value this[string property] {
		get {
			Value result = engine.Get(&Native.nvgt_object_get, Id, property);
			GC.KeepAlive(this);
			return result;
		}
		set {
			engine.Set(&Native.nvgt_object_set, Id, property, value);
			GC.KeepAlive(this);
		}
	}
	/// <summary>The name of the class.</summary>
	public string Type {
		get {
			RawValue name = default;
			Check(Native.nvgt_object_get_type(Id, &name));
			return (string)Value.Take(engine, &name)!;
		}
	}
	public override string ToString() => $"{GetType().Name} {id}";
}

/// <summary>What a function must return that is declared to return a reference, such as int&amp;. Scripts can read and change it.</summary>
/// <remarks>Create it once and return it as often as needed. The type can be that of a number or a boolean, an enumeration, "string", a value type such as "vector", or a handle such as "sound@". Nothing but <see cref="Value"/> works with it.</remarks>
public sealed unsafe class Variable : ScriptObject {
	/// <summary>Null as the value is the default one of the type.</summary>
	public Variable(Engine engine, string type, Value value = default) : base(engine, New(engine, type, value)) {}
	static nint New(Engine engine, string type, Value value) {
		using var a = new Arguments([value]);
		Native.Check(Native.nvgt_variable_create(engine.Id, type, a.Pointer, out nint id));
		return id;
	}
	public Value Value {
		get {
			RawValue raw = default;
			Check(Native.nvgt_variable_get(Id, &raw));
			return Value.Take(engine, &raw);
		}
		set {
			using var a = new Arguments([value]);
			Check(Native.nvgt_variable_set(Id, a.Pointer));
		}
	}
}

[Flags]
public enum AudioFlags : uint {
	None = 0,
	DurationsInFrames = 1,
	NoAutoStart = 2,
	/// <summary>Plays nothing by itself, the program fetches the output with <see cref="AudioEngine.Read"/>.</summary>
	NoDevice = 4,
	NoClip = 8,
	/// <summary>Volumes in decibels, pan and pitch in percent.</summary>
	PercentageAttributes = 16
}
public enum PcmFormat { UInt8 = 1, Int16 = 2, Int32 = 4, Float32 = 5 }

/// <summary>An object of the class audio_engine.</summary>
public sealed unsafe class AudioEngine : ScriptObject {
	/// <summary>0 chooses the default rate or number of channels.</summary>
	public AudioEngine(Engine engine, AudioFlags flags = AudioFlags.None, int sampleRate = 0, int channels = 0) : base(engine, New(engine, flags, sampleRate, channels)) {}
	/// <summary>Refers to an object of this class that a script has returned. The original is disposed separately.</summary>
	public AudioEngine(ScriptObject original) : base(original) {}
	static nint New(Engine engine, AudioFlags flags, int sampleRate, int channels) {
		Native.Check(Native.nvgt_audio_create(engine.Id, flags, sampleRate, channels, out nint id));
		return id;
	}
	/// <summary>Makes sounds of scripts use this audio engine from now on.</summary>
	public void SetDefault() => Check(Native.nvgt_audio_set_default(Id));
	/// <summary>Fetches the output of an engine without a device as interleaved samples. The size of the buffer must be a multiple of the number of channels.</summary>
	/// <returns>The number of frames.</returns>
	public int Read(Span<float> samples) {
		int channels = (int)this["channels"];
		if (samples.IsEmpty || samples.Length % channels != 0) throw new ArgumentException($"the size must be a multiple of {channels}", nameof(samples));
		ulong read;
		fixed (float* p = samples) Check(Native.nvgt_audio_read(Id, p, (ulong)(samples.Length / channels), out read));
		return (int)read;
	}
	/// <summary>Null keeps the current value.</summary>
	public void SetListener((float X, float Y, float Z)? position, (float X, float Y, float Z)? direction = null, (float X, float Y, float Z)? worldUp = null, uint index = 0) {
		float* p = stackalloc float[9];
		Check(Native.nvgt_audio_set_listener(Id, index, Fill(p, position), Fill(p + 3, direction), Fill(p + 6, worldUp)));
	}
	static float* Fill(float* target, (float X, float Y, float Z)? vector) {
		if (vector is not var (x, y, z)) return null;
		target[0] = x;
		target[1] = y;
		target[2] = z;
		return target;
	}
}

/// <summary>An object of the class mixer.</summary>
public unsafe class Mixer : ScriptObject {
	/// <summary>Without an audio engine, the default one is used.</summary>
	public Mixer(Engine engine, AudioEngine? audio = null) : base(engine, New(engine, audio)) {}
	/// <summary>Refers to an object of this class that a script has returned. The original is disposed separately.</summary>
	public Mixer(ScriptObject original) : base(original) {}
	private protected Mixer(Engine engine, nint id) : base(engine, id) {}
	static nint New(Engine engine, AudioEngine? audio) {
		int result = Native.nvgt_mixer_create(engine.Id, audio?.Id ?? 0, out nint id);
		GC.KeepAlive(audio);
		Native.Check(result);
		return id;
	}
	public void SetVolume(float volume) => Check(Native.nvgt_mixer_set_volume(Id, volume));
	public void SetPan(float pan) => Check(Native.nvgt_mixer_set_pan(Id, pan));
	public void SetPitch(float pitch) => Check(Native.nvgt_mixer_set_pitch(Id, pitch));
	/// <summary>Also enables spatialization.</summary>
	public void SetPosition(float x, float y, float z) => Check(Native.nvgt_mixer_set_position(Id, x, y, z));
	/// <summary>The parent can be null, and must not be a sound.</summary>
	public void SetParent(Mixer? parent) {
		int result = Native.nvgt_mixer_set_parent(Id, parent?.Id ?? 0);
		GC.KeepAlive(parent);
		Check(result);
	}
}

/// <summary>An object of the class sound. What it inherits from <see cref="Mixer"/> only works while something is loaded.</summary>
public sealed unsafe class Sound : Mixer {
	/// <summary>Without an audio engine, the default one is used.</summary>
	public Sound(Engine engine, AudioEngine? audio = null) : base(engine, New(engine, audio)) {}
	/// <summary>Refers to an object of this class that a script has returned. The original is disposed separately.</summary>
	public Sound(ScriptObject original) : base(original) {}
	static nint New(Engine engine, AudioEngine? audio) {
		int result = Native.nvgt_sound_create(engine.Id, audio?.Id ?? 0, out nint id);
		GC.KeepAlive(audio);
		Native.Check(result);
		return id;
	}
	/// <summary>Loads a file from the disk, or from a pack.</summary>
	public void Load(string path, Pack? pack = null) {
		int result = Native.nvgt_sound_load(Id, path, pack?.Id ?? 0);
		GC.KeepAlive(pack);
		Check(result);
	}
	public void Stream(string path, Pack? pack = null) {
		int result = Native.nvgt_sound_stream(Id, path, pack?.Id ?? 0);
		GC.KeepAlive(pack);
		Check(result);
	}
	/// <summary>Loads the content of a file in any supported format.</summary>
	public void Load(ReadOnlySpan<byte> data) {
		fixed (byte* p = data) Check(Native.nvgt_sound_load_memory(Id, p, (nuint)data.Length));
	}
	/// <summary>Loads interleaved samples of the type byte, short, int or float.</summary>
	public void LoadPcm<T>(ReadOnlySpan<T> samples, int sampleRate, int channels) where T : unmanaged {
		PcmFormat format = default(T) switch {
			byte => PcmFormat.UInt8,
			short => PcmFormat.Int16,
			int => PcmFormat.Int32,
			float => PcmFormat.Float32,
			_ => throw new NotSupportedException($"samples can't be of the type {typeof(T).Name}")
		};
		fixed (T* p = samples) Check(Native.nvgt_sound_load_pcm(Id, (byte*)p, (nuint)samples.Length * (nuint)sizeof(T), format, sampleRate, channels));
	}
	public void Play(bool looping = false) => Check(Native.nvgt_sound_play(Id, looping ? 1 : 0));
	public void Pause() => Check(Native.nvgt_sound_pause(Id));
	public void Stop() => Check(Native.nvgt_sound_stop(Id));
	public bool Playing {
		get {
			Check(Native.nvgt_sound_get_playing(Id, out int playing));
			return playing != 0;
		}
	}
	/// <summary>Setting it seeks.</summary>
	public TimeSpan Position {
		get {
			Check(Native.nvgt_sound_get_time(Id, out ulong position, out _));
			return TimeSpan.FromMilliseconds(position);
		}
		set => Check(Native.nvgt_sound_seek(Id, checked((ulong)value.TotalMilliseconds)));
	}
	public TimeSpan Length {
		get {
			Check(Native.nvgt_sound_get_time(Id, out _, out ulong length));
			return TimeSpan.FromMilliseconds(length);
		}
	}
}

/// <summary>An object of the class pack_file.</summary>
public sealed unsafe class Pack : ScriptObject {
	Pack(Engine engine, nint id) : base(engine, id) {}
	/// <summary>Refers to an object of this class that a script has returned. The original is disposed separately.</summary>
	public Pack(ScriptObject original) : base(original) {}
	public static Pack Open(Engine engine, string path, string? key = null) {
		Native.Check(Native.nvgt_pack_open(engine.Id, path, key, out nint id));
		return new Pack(engine, id);
	}
	/// <summary>Replaces an existing file. The pack is complete after <see cref="Close"/>.</summary>
	public static Pack Create(Engine engine, string path, string? key = null) {
		Native.Check(Native.nvgt_pack_create(engine.Id, path, key, out nint id));
		return new Pack(engine, id);
	}
	public void AddFile(string path, string name) => Check(Native.nvgt_pack_add_file(Id, path, name));
	public void Add(string name, ReadOnlySpan<byte> data) {
		fixed (byte* p = data) Check(Native.nvgt_pack_add_memory(Id, name, p, (nuint)data.Length));
	}
	/// <summary>The content of a file.</summary>
	public byte[] Read(string name) {
		RawValue data = default;
		Check(Native.nvgt_pack_read(Id, name, &data));
		try {
			return new ReadOnlySpan<byte>(data.String, checked((int)data.Length)).ToArray();
		} finally {
			Native.nvgt_value_clear(&data);
		}
	}
	/// <summary>Finishes and closes the file. Disposing alone doesn't tell about errors.</summary>
	public void Close() => Check(Native.nvgt_pack_close(Id));
}
