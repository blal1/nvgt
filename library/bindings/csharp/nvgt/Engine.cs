using System.Collections.Concurrent;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace Nvgt;

public enum LogLevel {
	/// <summary>An exception that no call could return, such as one in a coroutine or a thread of the script.</summary>
	Error = 1,
	/// <summary>A warning of the compiler.</summary>
	Warning = 2
}

/// <summary>A function that scripts can call. New values of &amp;out and &amp;inout parameters are stored in the array. An exception is thrown in the script.</summary>
/// <remarks>It runs on the thread of the script that calls it. Objects among the arguments are released when it returns, use <see cref="ScriptObject.Duplicate"/> to keep one. An object that it returns still belongs to the program.</remarks>
public delegate Value HostFunction(Value[] arguments);

/// <summary>The engine of NVGT. There can only be one at a time in a process.</summary>
/// <remarks>The thread that creates it is the main thread. Members that say so can only be used there, all others on any thread. Without a synchronization context, code after an await usually runs on another thread.</remarks>
public sealed unsafe class Engine : IDisposable {
	const uint ApiVersion = 0x00010002;
	internal readonly nint Id;
	readonly int mainThread = Environment.CurrentManagedThreadId;
	readonly Action<LogLevel, string>? log;
	readonly List<GCHandle> callbacks = []; // What the library has a pointer to. Freed when it can't call anything anymore.
	readonly ConcurrentQueue<nint> abandoned = [];
	bool closed;

	sealed record Host(Engine Engine, HostFunction Function);

	/// <summary>The library to load. Must be set before anything else is used. Otherwise it's the path in the environment variable NVGT_LIBRARY, or else the library beside the program or in the folders that the system searches.</summary>
	public static string? LibraryPath {
		get => Native.LibraryPath;
		set => Native.LibraryPath = value;
	}
	/// <summary>The version of NVGT.</summary>
	public static string Version => Native.Text(Native.nvgt_get_version());

	/// <summary>Creates the engine on the current thread. The log function can be called on any thread, but never on 2 at once, and must not use the engine.</summary>
	public Engine(Action<LogLevel, string>? log = null) {
		uint version = Native.nvgt_get_api_version();
		if (version >> 16 != ApiVersion >> 16 || version < ApiVersion) throw new NotSupportedException($"version {version >> 16}.{version & 0xffff} of the interface of the NVGT library isn't supported");
		this.log = log;
		var options = new RawOptions { StructSize = (uint)sizeof(RawOptions) };
		if (log != null) {
			options.LogCallback = &OnLog;
			options.LogUserData = Keep(this);
		}
		try {
			Native.Check(Native.nvgt_engine_create(&options, out Id));
		} catch {
			FreeCallbacks();
			throw;
		}
	}
	/// <summary>Destroys the engine with all scripts and objects. Main thread.</summary>
	/// <exception cref="NvgtException">A thread is still using the engine, or this isn't the main thread. The engine continues to exist.</exception>
	public void Close() {
		if (closed) return;
		Native.Check(Native.nvgt_engine_destroy(Id));
		closed = true;
		FreeCallbacks();
	}
	/// <summary>The same as <see cref="Close"/>, but without an exception if it fails.</summary>
	public void Dispose() {
		try {
			Close();
		} catch (NvgtException) {}
	}
	void* Keep(object target) {
		var handle = GCHandle.Alloc(target);
		callbacks.Add(handle);
		return (void*)GCHandle.ToIntPtr(handle);
	}
	void FreeCallbacks() {
		foreach (GCHandle handle in callbacks) handle.Free();
		callbacks.Clear();
	}

	/// <summary>Continues coroutines and collects garbage. Call it regularly. Main thread.</summary>
	/// <returns>The number of coroutines that still exist.</returns>
	public int Update() {
		ReleaseAbandoned();
		Native.Check(Native.nvgt_engine_update(Id, out int count));
		return count;
	}
	/// <summary>The same as #pragma config, for scripts that are loaded afterwards. Main thread.</summary>
	public void SetOption(string name, string value = "") => Native.Check(Native.nvgt_engine_set_option(Id, name, value));
	/// <summary>Main thread.</summary>
	public void AddIncludeDirectory(string path) => Native.Check(Native.nvgt_engine_add_include_directory(Id, path));
	/// <summary>The same as #pragma plugin. Main thread.</summary>
	public void LoadPlugin(string name) => Native.Check(Native.nvgt_engine_load_plugin(Id, name));

	/// <summary>Offers a function to scripts that are loaded afterwards: engine.Register("int twice(int x)", a => (int)a[0] * 2). Main thread.</summary>
	public void Register(string declaration, HostFunction function) {
		ArgumentNullException.ThrowIfNull(function);
		Native.Check(Native.nvgt_engine_register_function(Id, declaration, &OnCall, Keep(new Host(this, function))));
	}
	/// <summary>The same for a function that is declared to return nothing.</summary>
	public void RegisterAction(string declaration, Action<Value[]> function) {
		ArgumentNullException.ThrowIfNull(function);
		Register(declaration, arguments => {
			function(arguments);
			return default;
		});
	}

	/// <summary>Only for a function that a script is calling: the type of an argument, counted from 0, such as "uint8". Tells what the script expects from a parameter that is declared as ?&amp;out.</summary>
	public static string ArgumentType(int index) {
		RawValue type = default;
		Native.Check(Native.nvgt_get_argument_type(checked((nuint)index), &type));
		return (string)Value.Take(null!, &type)!; // Only objects need the engine.
	}

	/// <summary>Only for a function that a script is calling: the script that has called it. Fails with <see cref="ErrorCode.NotFound"/> if none did so directly, for example because it was passed to async. Refuse what isn't for every script in this case.</summary>
	/// <remarks>Compare it with the scripts that you have loaded. While a script initializes its global variables, <see cref="Load"/> and <see cref="Compile"/> haven't returned yet, but what they return will be equal to this.</remarks>
	public Script CallingScript {
		get {
			Native.Check(Native.nvgt_get_calling_script(out nint script));
			return new Script(this, script);
		}
	}

	/// <summary>Limits what the scripts that are loaded afterwards can use, with the rules of script_module::set_permissions, such as "*", "-group:filesystem" or the name of a registered function. Without any rule, they can only use the language itself. A script that uses anything else, or #include or #pragma, isn't loaded, which fails with <see cref="ErrorCode.AccessDenied"/>. Load plugins and register functions before you name them in a rule. This doesn't limit time or memory. Main thread.</summary>
	public void SetScriptPermissions(params string[] rules) => Script.WithStrings(rules, p => Native.nvgt_engine_set_script_permissions(Id, p, (nuint)rules.Length));
	/// <summary>Lets the scripts that are loaded afterwards use everything again. Main thread.</summary>
	public void RemoveScriptPermissions() => Native.Check(Native.nvgt_engine_set_script_permissions(Id, null, 0));

	/// <summary>Loads a script and initializes its global variables. Main thread.</summary>
	public Script Load(string path) {
		Native.Check(Native.nvgt_script_load_file(Id, path, out nint script));
		return new Script(this, script);
	}
	/// <summary>Compiles the text of a script. The name appears in messages, and relative includes are searched for in its folder. Main thread.</summary>
	public Script Compile(string code, string name = "script") {
		byte[] raw = Encoding.UTF8.GetBytes(code + "\0"); // An empty array would be passed as a null pointer.
		nint script;
		fixed (byte* p = raw) Native.Check(Native.nvgt_script_load_string(Id, name, p, (nuint)raw.Length - 1, out script));
		return new Script(this, script);
	}

	/// <summary>Calls a function that is built into NVGT, such as "ticks".</summary>
	public Value Call(string function, params Value[] arguments) => Invoke(&Native.nvgt_engine_call, Id, function, arguments);
	/// <summary>A variable or property that is built into NVGT, such as "sound_master_volume".</summary>
	public Value this[string name] {
		get => Get(&Native.nvgt_engine_get_global, Id, name);
		set => Set(&Native.nvgt_engine_set_global, Id, name, value);
	}
	/// <summary>Creates an object of a class that is built into NVGT.</summary>
	public ScriptObject Create(string type, params Value[] arguments) => Create(0, type, arguments);
	internal ScriptObject Create(nint script, string type, Value[]? arguments) {
		arguments ??= [default];
		using var a = new Arguments(arguments);
		Native.Check(Native.nvgt_object_create(Id, script, type, a.Pointer, a.Count, out nint id));
		var result = new ScriptObject(this, id);
		a.Update(this);
		return result;
	}

	/// <summary>Speaks and brailles through the screen reader that is running.</summary>
	/// <exception cref="NvgtException">There is no screen reader (<see cref="ErrorCode.NotFound"/>).</exception>
	public void Speak(string text, bool interrupt = true) => Native.Check(Native.nvgt_speech_speak(Id, text, interrupt ? 1 : 0));
	public void StopSpeech() => Native.Check(Native.nvgt_speech_stop(Id));
	/// <summary>The name of the screen reader that is running, or an empty string.</summary>
	public string ScreenReader {
		get {
			RawValue name = default;
			Native.Check(Native.nvgt_speech_get_screen_reader(Id, &name));
			return (string)Value.Take(this, &name)!;
		}
	}

	internal Value Invoke(delegate*<nint, string, RawValue*, nuint, RawValue*, int> function, nint target, string name, Value[]? arguments) {
		ReleaseAbandoned();
		using var a = new Arguments(arguments ??= [default]); // This is what C# makes of a single null.
		RawValue raw = default;
		Native.Check(function(target, name, a.Pointer, a.Count, &raw));
		Value result = Value.Take(this, &raw);
		a.Update(this);
		return result;
	}
	internal Value Get(delegate*<nint, string, RawValue*, int> function, nint target, string name) {
		RawValue raw = default;
		Native.Check(function(target, name, &raw));
		return Value.Take(this, &raw);
	}
	internal void Set(delegate*<nint, string, RawValue*, int> function, nint target, string name, Value value) {
		using var a = new Arguments([value]);
		Native.Check(function(target, name, a.Pointer));
	}

	// The garbage collector finds objects that nobody has disposed on a thread of its own, where the destructor of a script class shouldn't run.
	internal void Abandon(nint id) => abandoned.Enqueue(id);
	void ReleaseAbandoned() {
		if (Environment.CurrentManagedThreadId != mainThread) return;
		while (abandoned.TryDequeue(out nint id)) _ = Native.nvgt_object_release(id);
	}

	[UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
	static void OnLog(void* userData, int level, byte* text) {
		try {
			((Engine)GCHandle.FromIntPtr((nint)userData).Target!).log!((LogLevel)level, Native.Text(text));
		} catch {} // No exception may reach the library, and there is nobody to tell.
	}
	[UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
	static int OnCall(void* userData, RawValue* raw, nuint count, RawValue* result) {
		Value[] arguments = [], given = [];
		try {
			var host = (Host)GCHandle.FromIntPtr((nint)userData).Target!;
			arguments = new Value[(int)count];
			given = new Value[(int)count];
			for (int i = 0; i < arguments.Length; i++) arguments[i] = given[i] = Value.Read(host.Engine, raw + i);
			host.Function(arguments).Give(result);
			for (int i = 0; i < arguments.Length; i++) {
				if (arguments[i] == given[i]) continue;
				RawValue changed;
				arguments[i].Give(&changed);
				Native.nvgt_value_clear(raw + i);
				raw[i] = changed;
			}
			return 0;
		} catch (Exception e) {
			int code = (int)((e as NvgtException)?.Code ?? ErrorCode.Unknown);
			if (code == 0) code = (int)ErrorCode.Unknown;
			try {
				Native.nvgt_set_error(code, e.Message.Replace('\0', ' '));
			} catch {}
			return code;
		} finally {
			foreach (Value v in given) if (v.Kind == ValueKind.Object) ((ScriptObject)v!)!.Dispose();
		}
	}
}

/// <summary>A script that was loaded. It stays loaded until it's disposed or the engine is closed, even if the program forgets it.</summary>
/// <remarks>Two of these are equal if they stand for the same script.</remarks>
public sealed unsafe class Script : IDisposable, IEquatable<Script> {
	readonly Engine engine;
	readonly nint id;
	bool released;
	internal Script(Engine engine, nint id) {
		this.engine = engine;
		this.id = id;
	}
	public bool Equals(Script? other) => other is not null && id == other.id;
	public override bool Equals(object? other) => Equals(other as Script);
	public override int GetHashCode() => id.GetHashCode();
	public static bool operator ==(Script? a, Script? b) => a is null ? b is null : a.Equals(b);
	public static bool operator !=(Script? a, Script? b) => !(a == b);
	/// <summary>Unloads the script. Main thread.</summary>
	/// <exception cref="NvgtException">The script is running (<see cref="ErrorCode.InUse"/>), or this isn't the main thread.</exception>
	public void Release() {
		if (released) return;
		Native.Check(Native.nvgt_script_release(id));
		released = true;
	}
	/// <summary>The same as <see cref="Release"/>, but without an exception if it fails.</summary>
	public void Dispose() {
		try {
			Release();
		} catch (NvgtException) {}
	}

	/// <summary>Runs main() until it and all coroutines have ended, then on_exit(). A script with app_iterate() instead of main() is run until it ends. The arguments become ARGS. Main thread.</summary>
	/// <returns>The exit code.</returns>
	public int Run(params string[] arguments) => Begin(arguments, (byte** p, nuint count, out int running, out int code) => {
		running = 0;
		return Native.nvgt_script_run(id, p, count, out code);
	})!.Value;
	/// <summary>Starts a script with app_iterate(), which is then run by the loop of the program. Calls app_init(). Main thread.</summary>
	/// <returns>Null while the script continues, otherwise its exit code.</returns>
	public int? Start(params string[] arguments) => Begin(arguments, (byte** p, nuint count, out int running, out int code) => Native.nvgt_script_start(id, p, count, out running, out code));
	/// <summary>Processes events, continues coroutines and calls app_iterate() once. Use this instead of <see cref="Engine.Update"/> after <see cref="Start"/>. Main thread.</summary>
	/// <returns>Null while the script continues, otherwise its exit code.</returns>
	public int? Iterate() {
		Native.Check(Native.nvgt_script_iterate(id, out int running, out int code));
		return running != 0 ? null : code;
	}
	/// <summary>Ends a script early that was started with <see cref="Start"/>. Main thread.</summary>
	/// <returns>The exit code.</returns>
	public int Stop() {
		Native.Check(Native.nvgt_script_stop(id, out int code));
		return code;
	}
	delegate int BeginFunction(byte** arguments, nuint count, out int running, out int exitCode);
	static int? Begin(string[] arguments, BeginFunction function) {
		int running = 0, code = 0;
		WithStrings(arguments, p => function(p, (nuint)arguments.Length, out running, out code));
		return running != 0 ? null : code;
	}
	internal delegate int StringsFunction(byte** strings);
	/// <summary>Calls a function with an array, which is never null, and checks the result.</summary>
	internal static void WithStrings(string[] strings, StringsFunction function) {
		var pointers = new nint[strings.Length + 1];
		try {
			for (int i = 0; i < strings.Length; i++) pointers[i] = (nint)CString.ConvertToUnmanaged(strings[i]);
			fixed (nint* p = pointers) Native.Check(function((byte**)p));
		} finally {
			foreach (nint p in pointers) CString.Free((byte*)p);
		}
	}
	/// <summary>Compiles and executes statements. The type is needed if they return something: script.Execute("return health * 2;", "int"). Main thread.</summary>
	public Value Execute(string code, string? returnType = null) {
		RawValue raw = default;
		Native.Check(Native.nvgt_script_execute(id, code, returnType, &raw));
		return Value.Take(engine, &raw);
	}
	/// <summary>Calls a function. Give its declaration instead of the name if several suit the arguments.</summary>
	/// <remarks>If parameters are declared as &amp;out or &amp;inout, pass an array, in which their new values are stored.</remarks>
	public Value Call(string function, params Value[] arguments) => engine.Invoke(&Native.nvgt_script_call, id, function, arguments);
	/// <summary>A global variable.</summary>
	public Value this[string name] {
		get => engine.Get(&Native.nvgt_script_get_global, id, name);
		set => engine.Set(&Native.nvgt_script_set_global, id, name, value);
	}
	/// <summary>Creates an object of a class of this script or of NVGT.</summary>
	public ScriptObject Create(string type, params Value[] arguments) => engine.Create(id, type, arguments);
}
