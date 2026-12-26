// Tests the binding for C# without any sound, speech or window.
// usage: dotnet run -- path_to_the_library, or set the environment variable NVGT_LIBRARY. The exit code is 1 if something fails.
// AI-generated.
using System.Runtime.CompilerServices;
using System.Text;
using Nvgt;

if (args.Length > 0) Engine.LibraryPath = args[0];
const string unicode = "déjà vu 日本語 \U0001f600";
int checks = 0, failures = 0;
void Report(string text) {
	failures++;
	Console.WriteLine(text);
}
void Check(bool success, [CallerArgumentExpression(nameof(success))] string text = "", [CallerLineNumber] int line = 0) {
	checks++;
	if (!success) Report($"line {line}: {text}");
}
void Equal(Value actual, Value expected, [CallerArgumentExpression(nameof(actual))] string text = "", [CallerLineNumber] int line = 0) {
	checks++;
	if (actual != expected) Report($"line {line}: {text} is {actual} ({actual.Kind}) instead of {expected} ({expected.Kind})");
}
string Fails<T>(Action action, Func<T, bool>? test = null, [CallerArgumentExpression(nameof(action))] string text = "", [CallerLineNumber] int line = 0) where T : Exception {
	checks++;
	try {
		action();
	} catch (T e) {
		if (test != null && !test(e) || e.Message == "") Report($"line {line}: {text} failed in another way: {e}");
		return e.Message;
	}
	Report($"line {line}: {text} didn't fail");
	return "";
}
string Error(ErrorCode code, Action action, [CallerArgumentExpression(nameof(action))] string text = "", [CallerLineNumber] int line = 0) => Fails<NvgtException>(action, e => e.Code == code, text, line);

var log = new List<string>();
Engine New() {
	var engine = new Engine((level, text) => {
		log.Add($"{level}: {text}");
		throw new Exception("this must be ignored");
	});
	using var audio = new AudioEngine(engine, AudioFlags.NoDevice, 44100, 2);
	audio.SetDefault(); // So that nothing opens a sound device.
	return engine;
}
var tests = new (string Name, Action Run)[] {
	("values", Values), ("errors", Errors), ("callbacks", Callbacks), ("objects", Objects), ("garbage collection", Garbage), ("threads", Threads), ("run", Run), ("references", References), ("any type", AnyType), ("limited scripts", Limits), ("application callbacks", Applications), ("engine", Engines), ("audio", Audio), ("packs", Packs)
};
foreach (var (name, run) in tests) {
	int before = failures;
	try {
		run();
	} catch (Exception e) {
		Report(e.ToString());
	}
	Console.WriteLine($"{name}: {(failures == before ? "ok" : "failed")}");
}
Console.WriteLine($"NVGT {Engine.Version}: {checks} checks, {failures} failures");
return failures == 0 ? 0 : 1;

void Values() {
	using Engine engine = New();
	using Script script = engine.Compile("""
		int health = 10; string text = "abc"; const int fixed = 4;
		int add(int a, int b = fixed * 2) { return a + b; }
		string twice(const string&in x) { return x + x; }
		string over(int x) { return "int"; } string over(double x) { return "double"; } string over(const string&in x) { return "string"; } string over(bool x) { return "bool"; } string over(dictionary@ x) { return x is null ? "null" : "object"; }
		uint8 small(uint8 x) { return x; } uint64 big(uint64 x) { return x; } int64 negative(int64 x) { return -x; } float half(float x) { return x / 2; } bool invert(bool x) { return !x; }
		void outs(int&out a, string&out b, dictionary@&out c, double&inout d, string&inout e, int f) { a = 6; b = "out"; @c = dictionary = {{"k", 8}}; d *= 2; e += "!"; }
		void nothing() {}
		""");
	Equal(script.Call("add", 2, 3), 5);
	Equal(script.Call("add", 2), 10);
	Equal(script.Call("int add(int, int)", (byte)2, (short)-3), -1);
	Equal(script.Call("twice", unicode), unicode + unicode);
	Equal(script.Call("twice", ""), "");
	Equal(script.Call("twice", "a\0b"), "a\0ba\0b");
	var bytes = new byte[] { 97, 0, 255 };
	Equal(script.Call("twice", bytes), new byte[] { 97, 0, 255, 97, 0, 255 });
	Fails<InvalidCastException>(() => _ = (string?)script.Call("twice", bytes));
	Check(Encoding.UTF8.GetString((byte[])script.Call("twice", "é")!) == "éé");
	foreach (var (value, name) in new (Value, string)[] { (1, "int"), (1.5, "double"), ("1", "string"), (true, "bool"), (Value.Null, "null") }) Equal(script.Call("over", value), name);
	Equal(script.Call("over", null!), "null");
	Equal(script.Call("small", 255), 255ul);
	Error(ErrorCode.InvalidArgument, () => script.Call("small", 256));
	Equal(script.Call("big", ulong.MaxValue), ulong.MaxValue);
	Fails<OverflowException>(() => _ = (long)script.Call("big", ulong.MaxValue));
	Fails<OverflowException>(() => _ = (int)script.Call("negative", long.MaxValue));
	Check((long)script.Call("negative", long.MaxValue) == -long.MaxValue);
	Check((float)script.Call("half", 0.5f) == 0.25f && (double)script.Call("add", 1, 1) == 2);
	Check(!(bool)script.Call("invert", true) && (uint)script.Call("small", 7) == 7);
	Fails<InvalidCastException>(() => _ = (int)script.Call("half", 1));
	Check(script.Call("nothing").IsNull);

	var values = new Value[] { default, default, default, 1.5, "in", 5 };
	script.Call("outs", values);
	Equal(values[0], 6);
	Equal(values[1], "out");
	Equal(values[3], 3.0);
	Equal(values[4], "in!");
	Equal(values[5], 5);
	using var dictionary = (ScriptObject)values[2]!;
	Equal(dictionary.Call("exists", "k"), true);

	script["text"] = unicode;
	Equal(script["text"], unicode);
	script["health"] = (int)script["health"] + 1;
	Equal(script.Execute("health += 4; return health * 2;", "int"), 30);
	script.Execute("health = 3;");
	Equal(script["health"], 3);
	Error(ErrorCode.AccessDenied, () => script["fixed"] = 1);
	Fails<ArgumentException>(() => script.Call("add\0", 1));
	Check((ulong)engine.Call("ticks") > 0 && !(bool)engine["SCRIPT_COMPILED"]);
}

void Errors() {
	using Engine engine = New();
	Check(Error(ErrorCode.Compilation, () => engine.Compile("int f() { return undefined_name; }", "broken.nvgt")).Contains("undefined_name"));
	using Script script = engine.Compile("void fail(const string&in x) { throw(x); } void quit(int x) { exit(x); }");
	Check(Error(ErrorCode.Exception, () => script.Call("fail", unicode)).Contains(unicode));
	Error(ErrorCode.NotFound, () => script.Call("missing"));
	Error(ErrorCode.NotFound, () => engine.Load("this file doesn't exist.nvgt"));
	Fails<NvgtException>(() => script.Call("quit", 21), e => e.Code == ErrorCode.Exited && e.ExitCode == 21);
	script.Release();
	script.Release();
	Error(ErrorCode.InvalidHandle, () => script.Call("quit", 1));
}

void Callbacks() {
	using Engine engine = New();
	Script? script = null;
	ScriptObject? kept = null, lost = null;
	engine.Register("int game::twice(int x)", a => (int)a[0] * 2);
	engine.Register("string echo(const string&in x)", a => a[0]);
	engine.Register("void fail(const string&in x)", a => throw new InvalidOperationException("no " + a[0]));
	engine.Register("void fail_with_code()", a => throw new NvgtException(ErrorCode.Timeout, "too late"));
	engine.Register("int wrong()", a => "not a number");
	engine.Register("string join(const string&in a, string&inout b, int&out c)", a => {
		string result = $"{a[0]}+{a[1]}";
		a[1] = "changed";
		a[2] = 5;
		return result;
	});
	engine.Register("dictionary@ change(dictionary@ d)", a => {
		if (a[0].IsNull) return default;
		lost = (ScriptObject)a[0]!;
		kept = lost.Duplicate();
		lost.Call("set", "added", 5);
		return lost;
	});
	engine.Register("void nested(const string&in name)", a => script!.Call((string)a[0]!));
	int actions = 0;
	engine.RegisterAction("void act()", _ => actions++);
	Error(ErrorCode.AlreadyExists, () => engine.Register("void act()", _ => 0));
	Error(ErrorCode.InvalidArgument, () => engine.Register("nonsense", _ => 0));
	script = engine.Compile("""
		int doubled(int x) { return game::twice(x); }
		string e(const string&in x) { return echo(x); }
		void uncaught() { fail("way"); }
		string caught() { try { fail("1"); } catch { return get_exception_info(); } return ""; }
		string code() { try { fail_with_code(); } catch { return get_exception_info() + get_last_error(); } return ""; }
		void bad() { wrong(); }
		string joined() { string s = "b"; int o; string r = join("a", s, o); return r + s + o; }
		int objects() { dictionary d; dictionary@ e = change(d); return int(d["added"]) + (e is d ? 1 : 0) + (change(null) is null ? 10 : 0); }
		void leave() { exit(33); } void leave_nested() { nested("leave"); act(); }
		void acting() { act(); }
		""");
	for (int i = 0; i < 3; i++) { // The functions must survive a collection.
		GC.Collect();
		GC.WaitForPendingFinalizers();
		Equal(script.Call("doubled", i), i * 2);
	}
	Equal(script.Call("e", unicode), unicode);
	Equal(script.Call("e", new byte[] { 255, 0 }), new byte[] { 255, 0 });
	Check(Error(ErrorCode.Exception, () => script.Call("uncaught")).Contains("no way"));
	Equal(script.Call("caught"), "no 1");
	Equal(script.Call("code"), "too late17");
	Check(Error(ErrorCode.Exception, () => script.Call("bad")).Contains("wrong"));
	Equal(script.Call("joined"), "a+bchanged5");
	Equal(script.Call("objects"), 16);
	Fails<ObjectDisposedException>(() => lost!.Call("get_size"));
	Equal(kept!.Call("exists", "added"), true);
	kept.Dispose();
	Fails<NvgtException>(() => script.Call("leave_nested"), e => e.ExitCode == 33);
	script.Call("acting");
	Check(actions == 1);
}

void Objects() {
	using Engine engine = New();
	using Script script = engine.Compile("""
		int alive = 0;
		class thing { int x = 1; string name; thing(int x, const string&in name = "default") { this.x = x; this.name = name; alive++; } ~thing() { alive--; } int twice() { return x * 2; } }
		thing@ make(int x) { return x < 0 ? null : thing(x); }
		int sum(array<int>@ a) { int r = 0; for (uint i = 0; i < a.length(); i++) r += a[i]; return r; }
		sound s; sound@ get() { return s; }
		""");
	ScriptObject thing = script.Create("thing", 5);
	Equal(thing.Call("twice"), 10);
	Equal(thing["name"], "default");
	thing["x"] = 7;
	Equal(thing["x"], 7);
	Check(thing.Type == "thing");
	ScriptObject second = thing.Duplicate();
	thing.Dispose();
	thing.Dispose();
	Fails<ObjectDisposedException>(() => thing.Call("twice"));
	Equal(script["alive"], 1);
	Equal(second["x"], 7);
	second.Dispose();
	Equal(script["alive"], 0);
	Check(script.Call("make", -1).IsNull);
	using (var made = (ScriptObject)script.Call("make", 3)!) Equal(made.Call("twice"), 6);
	Equal(script["alive"], 0);
	using ScriptObject numbers = engine.Create("array<int>", 3u);
	numbers.Call("insert_last", 4);
	Equal(script.Call("sum", numbers), 4);
	Error(ErrorCode.NotFound, () => engine.Create("missing"));
	using var original = (ScriptObject)script.Call("get")!;
	using var sound = new Sound(original);
	Check(!sound.Playing);
}

void Garbage() {
	using Engine engine = New();
	using Script script = engine.Compile("int alive = 0; class thing { thing() { alive++; } ~thing() { alive--; } }");
	[MethodImpl(MethodImplOptions.NoInlining)] void Forget() {
		for (int i = 0; i < 100; i++) script.Create("thing");
	}
	Forget();
	Check((int)script["alive"] > 0);
	for (int i = 0; i < 10 && (int)script["alive"] > 0; i++) {
		GC.Collect();
		GC.WaitForPendingFinalizers();
		engine.Update();
	}
	Equal(script["alive"], 0);
	Forget(); // These outlive the engine.
}

void Threads() {
	Engine engine = New();
	int main = Environment.CurrentManagedThreadId, other = 0;
	engine.Register("int twice(int x)", a => (int)a[0] * 2);
	engine.RegisterAction("void here()", _ => other = Environment.CurrentManagedThreadId);
	Script script = engine.Compile("int f(int x) { return twice(x) + 1; } void forever() { while (true) wait(1); } int child() { here(); return 3; } int g() { async<int> a(child); return a.value; }");
	int wrong = 0;
	var threads = Enumerable.Range(0, 6).Select(n => new Thread(() => {
		for (int i = 0; i < 500; i++) {
			try {
				if ((int)script.Call("f", i + n) != (i + n) * 2 + 1) Interlocked.Increment(ref wrong);
			} catch (Exception) {
				Interlocked.Increment(ref wrong);
			}
		}
	})).ToList();
	threads.ForEach(t => t.Start());
	threads.ForEach(t => t.Join());
	Check(wrong == 0);
	Equal(script.Call("g"), 3);
	Check(other != 0 && other != main);
	ErrorCode code = 0, stuck = 0;
	var thread = new Thread(() => {
		try {
			engine.Compile("");
		} catch (NvgtException e) {
			code = e.Code;
		}
		engine.Dispose(); // Does nothing here.
		try {
			script.Call("forever");
		} catch (NvgtException e) {
			stuck = e.Code;
		}
	});
	thread.Start();
	Check(!thread.Join(300));
	Check(code == ErrorCode.InvalidState);
	engine.Close(); // Aborts the call that would never return.
	Check(thread.Join(5000) && stuck == ErrorCode.Canceled);
}

void Run() {
	using Engine engine = New();
	using Script script = engine.Compile("int n = 0; void co(dictionary@ d) { n += 10; yield(); n += 10; } int main() { create_coroutine(co, null); yield(); yield(); yield(); if (ARGS.length() == 3) n += ARGS[2].length(); return n; }");
	Check(script.Run("one", "é") == 22);
	Check(script.Run() == 42);
	Fails<ArgumentException>(() => script.Run("a\0b"));
	using Script failing = engine.Compile("void main() { throw(\"main failed\"); }");
	Check(Error(ErrorCode.Exception, () => failing.Run()).Contains("main failed"));
	string folder = Directory.CreateTempSubdirectory().FullName;
	try {
		string sub = Directory.CreateDirectory(Path.Combine(folder, unicode)).FullName;
		File.WriteAllText(Path.Combine(sub, "other.nvgt"), "int from_other() { return 5; }");
		File.WriteAllText(Path.Combine(folder, "main.nvgt"), "#include \"other.nvgt\"\nint main() { return from_other() * 6; }");
		Error(ErrorCode.Compilation, () => engine.Load(Path.Combine(folder, "main.nvgt")));
		engine.AddIncludeDirectory(sub);
		using Script loaded = engine.Load(Path.Combine(folder, "main.nvgt"));
		Check(loaded.Run() == 30);
	} finally {
		Directory.Delete(folder, true);
	}
}

void References() {
	using Engine engine = New();
	using Variable score = new(engine, "int", 5), name = new(engine, "string", unicode), stored = new(engine, "dictionary@", engine.Create("dictionary"));
	engine.Register("int& score()", _ => score);
	engine.Register("string& name()", _ => name);
	engine.Register("dictionary@& stored()", _ => stored);
	engine.Register("string& temporary()", _ => new Variable(engine, "string", "short"));
	engine.Register("int& wrong()", _ => 5);
	using Script script = engine.Compile("int f() { score() += 2; name() += '!'; stored().set('k', 6); return score(); } string t() { return temporary() + '!'; } void w() { wrong(); }");
	Equal(script.Call("f"), 7);
	Equal(score.Value, 7);
	Equal(name.Value, unicode + "!");
	using (var dictionary = (ScriptObject)stored.Value!) Equal(dictionary.Call("exists", "k"), true);
	score.Value = 40;
	Equal(script.Call("f"), 42);
	Equal(script.Call("t"), "short!");
	Error(ErrorCode.Exception, () => script.Call("w"));
	Error(ErrorCode.InvalidArgument, () => score.Call("f"));
	Error(ErrorCode.InvalidArgument, () => score.Value = "text");
}

void AnyType() {
	using Engine engine = New();
	var seen = new List<Value>();
	var types = new List<string>();
	engine.RegisterAction("void see(const ?&in x)", a => {
		if (a[0].Kind != ValueKind.Object) seen.Add(a[0]);
		types.Add(Engine.ArgumentType(0));
	});
	engine.RegisterAction("void fill(?&out x)", a => a[0] = Engine.ArgumentType(0) == "string" ? unicode : 5);
	using Script script = engine.Compile("string f() { see(1); see(0.5); see('a'); see(true); dictionary d; see(@d); int i; string s; fill(i); fill(s); return s + i; }");
	Equal(script.Call("f"), unicode + "5");
	Check(seen.SequenceEqual([1, 0.5, "a", true]) && types.Count == 5 && types[0] == "int" && types[2] == "string" && types[4].StartsWith("dictionary"), $"{string.Join(", ", seen)}; {string.Join(", ", types)}");
	Fails<NvgtException>(() => Engine.ArgumentType(0));
}

void Limits() {
	using Engine engine = New();
	Script? caller = null;
	engine.Register("int secret()", _ => { caller = engine.CallingScript; return 5; });
	engine.Register("int allowed()", _ => 6);
	using Script first = engine.Compile("int early = secret(); int f() { return secret(); }");
	Check(caller == first);
	using Script second = engine.Compile("int f() { return secret(); } int g() { async<int> a(secret); a.wait(); return a.failed ? 1 : 0; }");
	Equal(second.Call("f"), 5);
	Check(caller == second && caller != first && second.Equals(caller) && caller!.GetHashCode() == second.GetHashCode());
	first.Call("f");
	Check(caller == first);
	Equal(second.Call("g"), 1);
	Error(ErrorCode.InvalidState, () => _ = engine.CallingScript);
	engine.SetScriptPermissions("group:core", "allowed");
	Check(Error(ErrorCode.AccessDenied, () => engine.Compile("int f() { return secret(); }")).Contains("secret"));
	Error(ErrorCode.AccessDenied, () => engine.Compile("#include \"a.nvgt\""));
	Error(ErrorCode.InvalidArgument, () => engine.SetScriptPermissions("nonsense"));
	Equal(engine.Compile("int f() { return allowed(); }").Call("f"), 6);
	engine.SetScriptPermissions();
	Error(ErrorCode.AccessDenied, () => engine.Compile("int f() { return allowed(); }"));
	engine.RemoveScriptPermissions();
	Equal(engine.Compile("int f() { return secret(); }").Call("f"), 5);
}

void Applications() {
	using Engine engine = New();
	using Script script = engine.Compile("int n = 0; string state; string[] args; app_result app_init() { args = ARGS; n = 0; state = 'started'; return APP_CONTINUE; } bool app_iterate() { return ++n < 5; } void app_quit(app_result r) { state = 'result ' + int(r); }");
	Check(script.Start("a", unicode) == null);
	Equal(script.Execute("return args[2];", "string"), unicode);
	Equal(script["state"], "started");
	Error(ErrorCode.InvalidState, () => engine.Update());
	int count = 1;
	while (script.Iterate() == null) count++;
	Check(count == 5);
	Equal(script["state"], "result 1");
	Error(ErrorCode.InvalidState, () => script.Iterate());
	Check(script.Start() == null && script.Iterate() == null && script.Stop() == 0);
	Equal(script["n"], 1);
	Check(script.Run() == 0);
	Equal(script["n"], 5);
	using Script failing = engine.Compile("bool app_iterate() { throw('failed'); return true; }");
	failing.Start();
	Check(Error(ErrorCode.Exception, () => failing.Iterate()).Contains("failed"));
	script.Start(); // Left running when the engine is closed.
}

void Engines() {
	log.Clear();
	Engine engine = New();
	Error(ErrorCode.AlreadyExists, () => new Engine());
	Script script = engine.Compile("int n = 0; void co(dictionary@ d) { for (int i = 0; i < 3; i++) { n++; yield(); } } void start() { create_coroutine(co, null); } void bad(dictionary@ d) { throw(\"lost\"); } void start_bad() { create_coroutine(bad, null); }");
	script.Call("start");
	int updates = 0;
	while (engine.Update() > 0 && updates < 10) updates++;
	Equal(script["n"], 3);
	script.Call("start_bad");
	engine.Update();
	Check(log.Count == 1 && log[0].StartsWith("Error: ") && log[0].Contains("lost"));
	Error(ErrorCode.Compilation, () => engine.Compile("int f() { return 'a'; }"));
	engine.SetOption("scripting.use_character_literals");
	Equal(engine.Compile("int f() { return 'a'; }").Call("f"), 97);
	Error(ErrorCode.NotFound, () => engine.LoadPlugin("missing"));
	Check(engine.ScreenReader != null);
	ScriptObject left = engine.Create("dictionary");
	engine.Close();
	engine.Close();
	left.Dispose();
	Error(ErrorCode.InvalidHandle, () => script.Call("start"));
	Error(ErrorCode.InvalidHandle, () => engine.Compile(""));
	for (int i = 0; i < 20; i++) {
		using Engine next = New();
		next.Register("int twice(int x)", a => (int)a[0] * 2);
		Equal(next.Compile("int f() { return twice(2); }").Call("f"), 4);
	}
}

float Loudness(float[] samples, int channel) {
	float sum = 0;
	for (int i = channel; i < samples.Length; i += 2) sum += Math.Abs(samples[i]);
	return sum / (samples.Length / 2);
}
void Audio() {
	using Engine engine = New();
	using var audio = new AudioEngine(engine, AudioFlags.NoDevice, 44100, 2);
	using var sound = new Sound(engine, audio);
	Error(ErrorCode.InvalidState, () => sound.Play());
	var tone = new float[44100];
	for (int i = 0; i < tone.Length; i++) tone[i] = MathF.Sin(i * 440 * 2 * MathF.PI / 44100) * 0.5f;
	sound.LoadPcm<float>(tone, 44100, 1);
	sound.Play();
	Check(sound.Playing && sound.Length == TimeSpan.FromSeconds(1));
	var block = new float[8192 * 2];
	Check(audio.Read(block) == 8192 && Loudness(block, 0) > 0.1f);
	Check(sound.Position.TotalMilliseconds is > 100 and < 250);
	Fails<ArgumentException>(() => audio.Read(new float[3]));
	audio.SetListener((0, 0, 0));
	sound.SetPosition(-5, 0, 0);
	audio.Read(block);
	audio.Read(block);
	Check(Loudness(block, 0) > Loudness(block, 1) * 1.5f);
	audio.SetListener((-10, 0, 0));
	audio.Read(block);
	audio.Read(block);
	Check(Loudness(block, 1) > Loudness(block, 0) * 1.5f);
	sound.Pause();
	Check(!sound.Playing);
	sound.Position = TimeSpan.FromMilliseconds(500);
	Check(sound.Position == TimeSpan.FromMilliseconds(500));
	sound.Play(looping: true);
	using var mixer = new Mixer(engine, audio);
	sound.SetParent(mixer);
	mixer.SetVolume(0);
	audio.Read(block);
	audio.Read(block);
	Check(Loudness(block, 0) + Loudness(block, 1) < 0.0002f && sound.Playing);
	Error(ErrorCode.InvalidArgument, () => mixer.SetParent(sound));
	Error(ErrorCode.InvalidArgument, () => mixer.SetVolume(float.NaN));
	sound.SetParent(null);
	sound.SetPan(0);
	sound.SetPitch(2);
	sound.Stop();
	Check(!sound.Playing);
	sound.LoadPcm<short>(new short[441], 44100, 1);
	Check(sound.Length == TimeSpan.FromMilliseconds(10));
	sound.LoadPcm<int>(new int[882], 44100, 2);
	Check(sound.Length == TimeSpan.FromMilliseconds(10));
	sound.LoadPcm<byte>(new byte[882], 44100, 1);
	Check(sound.Length == TimeSpan.FromMilliseconds(20));
	Fails<NotSupportedException>(() => sound.LoadPcm<double>(new double[2], 44100, 1));
	Error(ErrorCode.InvalidArgument, () => new Sound(mixer).Play());
}

byte[] Wave() { // A tenth of a second of noise in a file of the format wav.
	var stream = new MemoryStream();
	var writer = new BinaryWriter(stream);
	writer.Write("RIFF"u8);
	writer.Write(36 + 8820);
	writer.Write("WAVEfmt "u8);
	writer.Write(16);
	writer.Write((short)1);
	writer.Write((short)1);
	writer.Write(44100);
	writer.Write(88200);
	writer.Write((short)2);
	writer.Write((short)16);
	writer.Write("data"u8);
	writer.Write(8820);
	for (int i = 0; i < 4410; i++) writer.Write((short)(i * 7919 % 20000 - 10000));
	return stream.ToArray();
}
void Packs() {
	using Engine engine = New();
	string folder = Directory.CreateTempSubdirectory().FullName;
	try {
		byte[] wave = Wave();
		string file = Path.Combine(folder, unicode + ".wav"), path = Path.Combine(folder, "test.dat");
		File.WriteAllBytes(file, wave);
		using (Pack pack = Pack.Create(engine, path, "key")) {
			pack.AddFile(file, "noise.wav");
			pack.Add("text", [97, 0, 98]);
			Error(ErrorCode.NotFound, () => pack.AddFile("missing", "x"));
			pack.Close();
			Error(ErrorCode.InvalidState, pack.Close);
		}
		using (Pack pack = Pack.Open(engine, path, "key")) {
			Check(pack.Read("text").AsSpan().SequenceEqual("a\0b"u8) && pack.Read("noise.wav").AsSpan().SequenceEqual(wave));
			Error(ErrorCode.NotFound, () => pack.Read("missing"));
			using var sound = new Sound(engine);
			var expected = TimeSpan.FromMilliseconds(100);
			sound.Load("noise.wav", pack);
			Check(sound.Length == expected);
			sound.Load(file);
			Check(sound.Length == expected);
			sound.Load(wave);
			Check(sound.Length == expected);
			sound.Stream(file);
			Check(sound.Length == expected);
			Fails<NvgtException>(() => sound.Load("not a sound"u8));
			sound.Dispose();
			pack.Close();
		}
		Fails<NvgtException>(() => Pack.Open(engine, path, "wrong"));
		Error(ErrorCode.NotFound, () => Pack.Open(engine, Path.Combine(folder, "missing.dat")));
	} finally {
		Directory.Delete(folder, true);
	}
}
