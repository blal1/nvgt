import java.math.BigInteger;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Duration;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.OptionalInt;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import nvgt.AudioEngine;
import nvgt.Engine;
import nvgt.ErrorCode;
import nvgt.LogLevel;
import nvgt.Mixer;
import nvgt.NvgtException;
import nvgt.NvgtObject;
import nvgt.Pack;
import nvgt.Script;
import nvgt.Sound;
import nvgt.Variable;

/**
 * Tests the binding for Java without any sound, speech or window. The exit code is 1 if something fails.
 * usage: java --enable-native-access=ALL-UNNAMED -cp the_classes BindingTest path_to_the_library, or set the environment variable NVGT_LIBRARY
 * AI-generated.
 */
public class BindingTest {
	static final String UNICODE = "d\u00e9j\u00e0 vu \u65e5\u672c\u8a9e \ud83d\ude00";
	static int checks = 0, failures = 0;
	static final List<String> LOG = new ArrayList<>();

	interface Test {
		void run() throws Exception;
	}
	static void report(String text) {
		failures++;
		System.out.println(text + " " + StackWalker.getInstance().walk(s -> s.filter(f -> !List.of("report", "check", "equal", "fails", "error").contains(f.getMethodName())).findFirst()).orElseThrow());
	}
	static void check(boolean success) {
		checks++;
		if (!success) report("failed");
	}
	static void equal(Object actual, Object expected) {
		checks++;
		if (expected instanceof Integer i) expected = i.longValue();
		if (!Objects.deepEquals(actual, expected)) report(actual + " instead of " + expected);
	}
	static <T extends Throwable> T fails(Class<T> type, Test test) {
		checks++;
		try {
			test.run();
		} catch (Throwable e) {
			if (type.isInstance(e) && e.getMessage() != null) return type.cast(e);
			e.printStackTrace(System.out);
			report("failed in another way");
			throw new AssertionError(e);
		}
		report("didn't fail");
		throw new AssertionError("didn't fail");
	}
	static NvgtException error(ErrorCode code, Test test) {
		NvgtException e = fails(NvgtException.class, test);
		if (e.code() != code) report(e.code() + " instead of " + code + ": " + e.getMessage());
		return e;
	}

	static Engine engine() {
		var engine = new Engine((level, text) -> {
			LOG.add(level + ": " + text);
			if (level == LogLevel.ERROR) throw new IllegalStateException("this must be ignored");
		});
		try (var audio = new AudioEngine(engine, AudioEngine.NO_DEVICE, 44100, 2)) {
			audio.setDefault(); // So that nothing opens a sound device.
		}
		return engine;
	}

	static void values() {
		try (Engine engine = engine()) {
			Script script = engine.compile("values", """
				int health = 10; string text = "abc"; const int fixed = 4;
				int add(int a, int b = fixed * 2) { return a + b; }
				string twice(const string&in x) { return x + x; }
				string over(int x) { return "int"; } string over(double x) { return "double"; } string over(const string&in x) { return "string"; } string over(bool x) { return "bool"; } string over(dictionary@ x) { return x is null ? "null" : "object"; }
				uint8 small(uint8 x) { return x; } uint64 big(uint64 x) { return x; } int64 negative(int64 x) { return -x; } float half(float x) { return x / 2; } bool invert(bool x) { return !x; }
				void outs(int&out a, string&out b, dictionary@&out c, double&inout d, string&inout e, int f) { a = 6; b = "out"; @c = dictionary = {{"k", 8}}; d *= 2; e += "!"; }
				void nothing() {}
				""");
			equal(script.call("add", 2, 3), 5);
			equal(script.call("add", 2), 10);
			equal(script.call("int add(int, int)", (byte) 2, (short) -3), -1);
			equal(script.call("twice", UNICODE), UNICODE + UNICODE);
			equal(script.call("twice", ""), "");
			equal(script.call("twice", "a\0b"), "a\0ba\0b");
			equal(script.call("twice", new byte[] {97, 0, -1}), new byte[] {97, 0, -1, 97, 0, -1});
			equal(script.call("over", 1), "int");
			equal(script.call("over", 1.5), "double");
			equal(script.call("over", "1"), "string");
			equal(script.call("over", true), "bool");
			equal(script.call("over", (Object) null), "null");
			equal(script.call("over", (Object[]) null), "null");
			equal(script.call("small", 255), 255);
			error(ErrorCode.INVALID_ARGUMENT, () -> script.call("small", 256));
			BigInteger max = BigInteger.TWO.pow(64).subtract(BigInteger.ONE);
			equal(script.call("big", max), max);
			equal(script.call("big", BigInteger.TEN), 10);
			fails(IllegalArgumentException.class, () -> script.call("big", max.add(BigInteger.ONE)));
			fails(IllegalArgumentException.class, () -> script.call("add", new Object()));
			equal(script.call("negative", Long.MAX_VALUE), -Long.MAX_VALUE);
			equal(script.call("half", 0.5f), 0.25);
			equal(script.call("invert", true), false);
			equal(script.call("nothing"), null);

			Object[] values = {null, null, null, 1.5, "in", 5};
			script.call("outs", values);
			equal(values[0], 6);
			equal(values[1], "out");
			equal(values[3], 3.0);
			equal(values[4], "in!");
			check(values[5].equals(5));
			try (var dictionary = (NvgtObject) values[2]) {
				equal(dictionary.call("exists", "k"), true);
			}

			script.set("text", UNICODE);
			equal(script.get("text"), UNICODE);
			script.set("health", (long) script.get("health") + 1);
			equal(script.evaluate("health += 4; return health * 2;", "int"), 30);
			script.execute("health = 3;");
			equal(script.get("health"), 3);
			error(ErrorCode.ACCESS_DENIED, () -> script.set("fixed", 1));
			fails(IllegalArgumentException.class, () -> script.call("add\0", 1));
			check((long) engine.call("ticks") > 0);
			equal(engine.get("SCRIPT_COMPILED"), false);
		}
	}

	static void errors() {
		try (Engine engine = engine()) {
			check(error(ErrorCode.COMPILATION, () -> engine.compile("broken", "int f() { return undefined_name; }")).getMessage().contains("undefined_name"));
			Script script = engine.compile("errors", "void fail(const string&in x) { throw(x); } void quit(int x) { exit(x); }");
			check(error(ErrorCode.EXCEPTION, () -> script.call("fail", UNICODE)).getMessage().contains(UNICODE));
			error(ErrorCode.NOT_FOUND, () -> script.call("missing"));
			error(ErrorCode.NOT_FOUND, () -> engine.load(Path.of("this file doesn't exist.nvgt")));
			check(error(ErrorCode.EXITED, () -> script.call("quit", 21)).exitCode() == 21);
			script.close();
			script.close();
			error(ErrorCode.INVALID_HANDLE, () -> script.call("quit", 1));
		}
	}

	static void callbacks() {
		try (Engine engine = engine()) {
			var script = new Script[1];
			var kept = new NvgtObject[2];
			var actions = new AtomicInteger();
			engine.register("int game::twice(int x)", a -> (long) a[0] * 2);
			engine.register("string echo(const string&in x)", a -> a[0]);
			engine.register("void fail(const string&in x)", a -> { throw new java.io.IOException("no " + a[0]); });
			engine.register("void fail_with_code()", _ -> { throw new NvgtException(ErrorCode.TIMEOUT, "too late"); });
			engine.register("void fail_hard()", _ -> { throw new StackOverflowError(); });
			engine.register("int wrong()", _ -> "not a number");
			engine.register("string join(const string&in a, string&inout b, int&out c)", a -> {
				String result = a[0] + "+" + a[1];
				a[1] = "changed";
				a[2] = 5;
				return result;
			});
			engine.register("dictionary@ change(dictionary@ d)", a -> {
				if (a[0] == null) return null;
				kept[0] = (NvgtObject) a[0];
				kept[1] = kept[0].duplicate();
				kept[0].call("set", "added", 5);
				return kept[0];
			});
			engine.register("void nested(const string&in name)", a -> script[0].call((String) a[0]));
			engine.register("void act()", _ -> {
				actions.incrementAndGet();
				return null;
			});
			error(ErrorCode.ALREADY_EXISTS, () -> engine.register("void act()", _ -> null));
			error(ErrorCode.INVALID_ARGUMENT, () -> engine.register("nonsense", _ -> null));
			Script s = script[0] = engine.compile("callbacks", """
				int doubled(int x) { return game::twice(x); }
				string e(const string&in x) { return echo(x); }
				void uncaught() { fail("way"); }
				string caught() { try { fail("1"); } catch { return get_exception_info(); } return ""; }
				string code() { try { fail_with_code(); } catch { return get_exception_info() + get_last_error(); } return ""; }
				string hard() { try { fail_hard(); } catch { return get_exception_info(); } return ""; }
				void bad() { wrong(); }
				string joined() { string s = "b"; int o; string r = join("a", s, o); return r + s + o; }
				int objects() { dictionary d; dictionary@ e = change(d); return int(d["added"]) + (e is d ? 1 : 0) + (change(null) is null ? 10 : 0); }
				void leave() { exit(33); } void leave_nested() { nested("leave"); act(); }
				void acting() { act(); }
				""");
			for (int i = 0; i < 3; i++) { // The functions must survive a collection.
				System.gc();
				equal(s.call("doubled", i), i * 2);
			}
			equal(s.call("e", UNICODE), UNICODE);
			equal(s.call("e", new byte[] {-1, 0}), new byte[] {-1, 0});
			check(error(ErrorCode.EXCEPTION, () -> s.call("uncaught")).getMessage().contains("no way"));
			equal(s.call("caught"), "no 1");
			equal(s.call("code"), "too late17");
			equal(s.call("hard"), "java.lang.StackOverflowError");
			check(error(ErrorCode.EXCEPTION, () -> s.call("bad")).getMessage().contains("wrong"));
			equal(s.call("joined"), "a+bchanged5");
			equal(s.call("objects"), 16);
			fails(IllegalStateException.class, () -> kept[0].call("get_size"));
			equal(kept[1].call("exists", "added"), true);
			kept[1].close();
			check(error(ErrorCode.EXITED, () -> s.call("leave_nested")).exitCode() == 33);
			s.call("acting");
			check(actions.get() == 1);
		}
	}

	static void objects() {
		try (Engine engine = engine()) {
			Script script = engine.compile("objects", """
				int alive = 0;
				class thing { int x = 1; string name; thing(int x, const string&in name = "default") { this.x = x; this.name = name; alive++; } ~thing() { alive--; } int twice() { return x * 2; } }
				thing@ make(int x) { return x < 0 ? null : thing(x); }
				int sum(array<int>@ a) { int r = 0; for (uint i = 0; i < a.length(); i++) r += a[i]; return r; }
				sound s; sound@ get() { return s; }
				""");
			NvgtObject thing = script.create("thing", 5);
			equal(thing.call("twice"), 10);
			equal(thing.get("name"), "default");
			thing.set("x", 7);
			equal(thing.type(), "thing");
			NvgtObject second = thing.duplicate();
			thing.close();
			thing.close();
			fails(IllegalStateException.class, () -> thing.call("twice"));
			equal(script.get("alive"), 1);
			equal(second.get("x"), 7);
			second.close();
			equal(script.get("alive"), 0);
			equal(script.call("make", -1), null);
			try (var made = (NvgtObject) script.call("make", 3)) {
				equal(made.call("twice"), 6);
			}
			equal(script.get("alive"), 0);
			try (NvgtObject numbers = engine.create("array<int>", 3)) {
				numbers.call("insert_last", 4);
				equal(script.call("sum", numbers), 4);
			}
			error(ErrorCode.NOT_FOUND, () -> engine.create("missing"));
			try (var original = (NvgtObject) script.call("get"); var sound = new Sound(original)) {
				check(!sound.playing());
			}
		}
	}

	static void garbage() throws InterruptedException {
		try (Engine engine = engine()) {
			Script script = engine.compile("garbage", "int alive = 0; class thing { thing() { alive++; } ~thing() { alive--; } }");
			for (int i = 0; i < 100; i++) script.create("thing");
			check((long) script.get("alive") > 0);
			for (int i = 0; i < 50 && (long) script.get("alive") > 0; i++) {
				System.gc();
				Thread.sleep(20);
				engine.update();
			}
			equal(script.get("alive"), 0);
			for (int i = 0; i < 100; i++) script.create("thing"); // These outlive the engine.
		}
		System.gc();
	}

	static void threads() throws InterruptedException {
		Engine engine = engine();
		var other = new AtomicReference<Thread>();
		engine.register("int twice(int x)", a -> (long) a[0] * 2);
		engine.register("void here()", _ -> {
			other.set(Thread.currentThread());
			return null;
		});
		Script script = engine.compile("threads", "int f(int x) { return twice(x) + 1; } void forever() { while (true) wait(1); } int child() { here(); return 3; } int g() { async<int> a(child); return a.value; }");
		var right = new AtomicInteger();
		var threads = new ArrayList<Thread>();
		for (int n = 0; n < 6; n++) {
			int start = n;
			threads.add(Thread.ofPlatform().start(() -> {
				for (int i = start; i < start + 500; i++) if ((long) script.call("f", i) == i * 2 + 1) right.incrementAndGet();
			}));
		}
		for (Thread t : threads) t.join();
		check(right.get() == 3000);
		equal(script.call("g"), 3);
		check(other.get() != null && other.get() != Thread.currentThread());
		var codes = new ArrayList<ErrorCode>();
		Thread stuck = Thread.ofPlatform().start(() -> {
			for (Runnable r : new Runnable[] {() -> engine.compile("a", ""), engine::close, () -> script.call("forever")}) {
				try {
					r.run();
				} catch (NvgtException e) {
					codes.add(e.code());
				}
			}
		});
		stuck.join(300);
		check(stuck.isAlive());
		engine.close(); // Aborts the call that would never return.
		stuck.join(5000);
		check(codes.equals(List.of(ErrorCode.INVALID_STATE, ErrorCode.INVALID_STATE, ErrorCode.CANCELED)));
	}

	static void delete(Path folder) throws java.io.IOException {
		try (var files = Files.walk(folder)) {
			for (Path p : files.sorted(Comparator.reverseOrder()).toList()) Files.delete(p);
		}
	}
	static void run() throws java.io.IOException {
		Path folder = Files.createTempDirectory("nvgt");
		try (Engine engine = engine()) {
			Script script = engine.compile("run", "int n = 0; void co(dictionary@ d) { n += 10; yield(); n += 10; } int main() { create_coroutine(co, null); yield(); yield(); yield(); if (ARGS.length() == 3) n += ARGS[2].length(); return n; }");
			check(script.run("one", "\u00e9") == 22);
			check(script.run() == 42);
			fails(IllegalArgumentException.class, () -> script.run("a\0b"));
			check(error(ErrorCode.EXCEPTION, () -> engine.compile("failing", "void main() { throw(\"main failed\"); }").run()).getMessage().contains("main failed"));
			Path sub = Files.createDirectory(folder.resolve("d\u00e9j\u00e0 vu")), main = folder.resolve("main.nvgt");
			Files.writeString(sub.resolve("other.nvgt"), "int from_other() { return 5; }");
			Files.writeString(main, "#include \"other.nvgt\"\nint main() { return from_other() * 6; }");
			error(ErrorCode.COMPILATION, () -> engine.load(main));
			engine.addIncludeDirectory(sub);
			check(engine.load(main).run() == 30);
		} finally {
			delete(folder);
		}
	}

	static void references() {
		try (Engine engine = engine(); var score = new Variable(engine, "int", 5); var name = new Variable(engine, "string", UNICODE)) {
			engine.register("int& score()", _ -> score);
			engine.register("string& name()", _ -> name);
			engine.register("int& wrong()", _ -> 5);
			Script script = engine.compile("references", "int f() { score() += 2; name() += '!'; return score(); } void w() { wrong(); }");
			equal(script.call("f"), 7);
			equal(score.value(), 7);
			equal(name.value(), UNICODE + "!");
			score.setValue(40);
			equal(script.call("f"), 42);
			error(ErrorCode.EXCEPTION, () -> script.call("w"));
			error(ErrorCode.INVALID_ARGUMENT, () -> score.call("f"));
			error(ErrorCode.INVALID_ARGUMENT, () -> score.setValue("text"));
			equal(new Variable(engine, "bool", null).value(), false);
		}
	}

	static void anyType() {
		try (Engine engine = engine()) {
			var seen = new ArrayList<Object>();
			engine.register("void see(const ?&in x)", a -> {
				seen.add(a[0]);
				seen.add(Engine.argumentType(0));
				return null;
			});
			engine.register("void fill(?&out x)", a -> {
				a[0] = Engine.argumentType(0).equals("string") ? UNICODE : 5;
				return null;
			});
			equal(engine.compile("any", "string f() { see(1); see(0.5f); see('a'); see(true); int i; string s; fill(i); fill(s); return s + i; }").call("f"), UNICODE + "5");
			equal(seen, List.of(1L, "int", 0.5, "float", "a", "string", true, "bool"));
			fails(NvgtException.class, () -> Engine.argumentType(0));
		}
	}

	static void limits() {
		try (Engine engine = engine()) {
			var callers = new ArrayList<Script>();
			engine.register("int secret()", _ -> {
				callers.add(engine.callingScript());
				return 5;
			});
			engine.register("int allowed()", _ -> 6);
			Script first = engine.compile("first", "int early = secret(); int f() { return secret(); }");
			Script second = engine.compile("second", "int f() { return secret(); } int g() { async<int> a(secret); a.wait(); return a.failed ? 1 : 0; }");
			equal(second.call("f"), 5);
			equal(first.call("f"), 5);
			check(callers.equals(List.of(first, second, first)) && !first.equals(second) && callers.get(1).hashCode() == second.hashCode());
			equal(second.call("g"), 1);
			error(ErrorCode.INVALID_STATE, engine::callingScript);
			engine.setScriptPermissions("group:core", "allowed");
			check(error(ErrorCode.ACCESS_DENIED, () -> engine.compile("a", "int f() { return secret(); }")).getMessage().contains("secret"));
			error(ErrorCode.ACCESS_DENIED, () -> engine.compile("a", "#include \"a.nvgt\""));
			error(ErrorCode.INVALID_ARGUMENT, () -> engine.setScriptPermissions("nonsense"));
			equal(engine.compile("a", "int f() { return allowed(); }").call("f"), 6);
			engine.setScriptPermissions();
			error(ErrorCode.ACCESS_DENIED, () -> engine.compile("a", "int f() { return allowed(); }"));
			engine.removeScriptPermissions();
			equal(engine.compile("a", "int f() { return secret(); }").call("f"), 5);
		}
	}

	static void applications() {
		try (Engine engine = engine()) {
			Script script = engine.compile("application", "int n = 0; string state; string[] args; app_result app_init() { args = ARGS; n = 0; state = 'started'; return APP_CONTINUE; } bool app_iterate() { return ++n < 5; } void app_quit(app_result r) { state = 'result ' + int(r); }");
			check(script.start("a", UNICODE).isEmpty());
			equal(script.evaluate("return args[2];", "string"), UNICODE);
			equal(script.get("state"), "started");
			error(ErrorCode.INVALID_STATE, engine::update);
			int count = 1;
			while (script.iterate().isEmpty()) count++;
			check(count == 5);
			equal(script.get("state"), "result 1");
			error(ErrorCode.INVALID_STATE, script::iterate);
			check(script.start().isEmpty() && script.iterate().isEmpty() && script.stop() == 0);
			equal(script.get("n"), 1);
			check(script.run() == 0);
			equal(script.get("n"), 5);
			check(engine.compile("ends", "app_result app_init() { return APP_SUCCESS; } bool app_iterate() { return true; }").start().equals(OptionalInt.of(0)));
			Script failing = engine.compile("failing", "bool app_iterate() { throw('failed'); return true; }");
			failing.start();
			check(error(ErrorCode.EXCEPTION, failing::iterate).getMessage().contains("failed"));
			script.start(); // Left running when the engine is closed.
		}
	}

	static void engines() {
		LOG.clear();
		Engine engine = engine();
		error(ErrorCode.ALREADY_EXISTS, Engine::new);
		Script script = engine.compile("engines", "int n = 0; void co(dictionary@ d) { for (int i = 0; i < 3; i++) { n++; yield(); } } void start() { create_coroutine(co, null); } void bad(dictionary@ d) { throw(\"lost\"); } void start_bad() { create_coroutine(bad, null); }");
		script.call("start");
		for (int i = 0; i < 10 && engine.update() > 0; i++) {}
		equal(script.get("n"), 3);
		script.call("start_bad");
		engine.update();
		check(LOG.size() == 1 && LOG.getFirst().startsWith("ERROR: ") && LOG.getFirst().contains("lost"));
		String literal = "int f() { return 'a'; }";
		error(ErrorCode.COMPILATION, () -> engine.compile("a", literal));
		engine.setOption("scripting.use_character_literals", "");
		equal(engine.compile("a", literal).call("f"), 97);
		error(ErrorCode.NOT_FOUND, () -> engine.loadPlugin("missing"));
		check(engine.screenReader() != null);
		NvgtObject left = engine.create("dictionary");
		engine.close();
		engine.close();
		left.close();
		script.close();
		error(ErrorCode.INVALID_HANDLE, () -> script.call("start"));
		error(ErrorCode.INVALID_HANDLE, () -> engine.compile("a", ""));
		for (int i = 0; i < 20; i++) {
			try (Engine next = engine()) {
				next.register("int twice(int x)", a -> (long) a[0] * 2);
				equal(next.compile("next", "int f() { return twice(2); }").call("f"), 4);
			}
		}
	}

	static double loudness(float[] samples, int channel) {
		double sum = 0;
		for (int i = channel; i < samples.length; i += 2) sum += Math.abs(samples[i]);
		return sum / (samples.length / 2);
	}
	static void audio() {
		try (Engine engine = engine(); var audio = new AudioEngine(engine, AudioEngine.NO_DEVICE, 44100, 2); var sound = new Sound(engine, audio); var mixer = new Mixer(engine, audio)) {
			error(ErrorCode.INVALID_STATE, sound::play);
			var tone = new float[44100];
			for (int i = 0; i < tone.length; i++) tone[i] = (float) Math.sin(i * 440 * 2 * Math.PI / 44100) * 0.5f;
			sound.loadPcm(tone, 44100, 1);
			sound.play();
			check(sound.playing() && sound.length().equals(Duration.ofSeconds(1)));
			var block = new float[8192 * 2];
			check(audio.read(block) == 8192 && loudness(block, 0) > 0.1);
			check(sound.position().toMillis() > 100 && sound.position().toMillis() < 250);
			fails(IllegalArgumentException.class, () -> audio.read(new float[3]));
			audio.setListener(0, new float[] {0, 0, 0}, null, null);
			sound.setPosition(-5, 0, 0);
			audio.read(block);
			audio.read(block);
			check(loudness(block, 0) > loudness(block, 1) * 1.5);
			audio.setListener(0, new float[] {-10, 0, 0}, null, null);
			audio.read(block);
			audio.read(block);
			check(loudness(block, 1) > loudness(block, 0) * 1.5);
			sound.pause();
			check(!sound.playing());
			sound.seek(Duration.ofMillis(500));
			check(sound.position().toMillis() == 500);
			sound.playLooped();
			sound.setParent(mixer);
			mixer.setVolume(0);
			audio.read(block);
			audio.read(block);
			check(loudness(block, 0) + loudness(block, 1) < 0.0002 && sound.playing());
			error(ErrorCode.INVALID_ARGUMENT, () -> mixer.setParent(sound));
			error(ErrorCode.INVALID_ARGUMENT, () -> mixer.setVolume(Float.NaN));
			sound.setParent(null);
			sound.setPan(0);
			sound.setPitch(2);
			sound.stop();
			check(!sound.playing());
			sound.loadPcm(new short[441], 44100, 1);
			check(sound.length().toMillis() == 10);
			sound.loadPcm(new int[882], 44100, 2);
			check(sound.length().toMillis() == 10);
			sound.loadPcm(new byte[882], 44100, 1);
			check(sound.length().toMillis() == 20);
			error(ErrorCode.INVALID_ARGUMENT, () -> new Sound(mixer).play());
		}
	}

	static byte[] wave() { // A tenth of a second of noise in a file of the format wav.
		ByteBuffer data = ByteBuffer.allocate(8864).order(ByteOrder.LITTLE_ENDIAN);
		data.put("RIFF".getBytes(StandardCharsets.US_ASCII)).putInt(8856).put("WAVEfmt ".getBytes(StandardCharsets.US_ASCII)).putInt(16);
		data.putShort((short) 1).putShort((short) 1).putInt(44100).putInt(88200).putShort((short) 2).putShort((short) 16);
		data.put("data".getBytes(StandardCharsets.US_ASCII)).putInt(8820);
		for (int i = 0; i < 4410; i++) data.putShort((short) (i * 7919 % 20000 - 10000));
		return data.array();
	}
	static void packs() throws java.io.IOException {
		Path folder = Files.createTempDirectory("nvgt");
		try (Engine engine = engine()) {
			byte[] wave = wave();
			Path file = Files.write(folder.resolve("d\u00e9j\u00e0 vu.wav"), wave), path = folder.resolve("test.dat");
			try (Pack pack = Pack.create(engine, path, "key")) {
				pack.add("noise.wav", file);
				pack.add("text", new byte[] {97, 0, 98});
				error(ErrorCode.NOT_FOUND, () -> pack.add("x", Path.of("missing")));
				pack.finish();
				error(ErrorCode.INVALID_STATE, pack::finish);
			}
			try (Pack pack = Pack.open(engine, path, "key"); var sound = new Sound(engine, null)) {
				equal(pack.read("text"), new byte[] {97, 0, 98});
				check(Arrays.equals(pack.read("noise.wav"), wave));
				error(ErrorCode.NOT_FOUND, () -> pack.read("missing"));
				for (Test load : new Test[] {() -> sound.load(pack, "noise.wav"), () -> sound.load(file), () -> sound.load(wave), () -> sound.stream(file), () -> sound.stream(pack, "noise.wav")}) {
					try {
						load.run();
					} catch (Exception e) {
						throw new AssertionError(e);
					}
					check(sound.length().toMillis() == 100);
				}
				fails(NvgtException.class, () -> sound.load("not a sound".getBytes(StandardCharsets.US_ASCII)));
				sound.close();
				pack.finish();
			}
			fails(NvgtException.class, () -> Pack.open(engine, path, "wrong"));
			error(ErrorCode.NOT_FOUND, () -> Pack.open(engine, folder.resolve("missing.dat"), null));
		}
		delete(folder);
	}

	public static void main(String[] args) {
		if (args.length > 0) Engine.setLibrary(Path.of(args[0]));
		List<Map.Entry<String, Test>> tests = List.of(Map.entry("values", BindingTest::values), Map.entry("errors", BindingTest::errors), Map.entry("callbacks", BindingTest::callbacks), Map.entry("objects", BindingTest::objects), Map.entry("garbage collection", BindingTest::garbage), Map.entry("threads", BindingTest::threads), Map.entry("run", BindingTest::run), Map.entry("references", BindingTest::references), Map.entry("any type", BindingTest::anyType), Map.entry("limited scripts", BindingTest::limits), Map.entry("application callbacks", BindingTest::applications), Map.entry("engine", BindingTest::engines), Map.entry("audio", BindingTest::audio), Map.entry("packs", BindingTest::packs));
		for (var test : tests) {
			int before = failures;
			try {
				test.getValue().run();
			} catch (Throwable e) {
				failures++;
				e.printStackTrace(System.out);
			}
			System.out.println(test.getKey() + ": " + (failures == before ? "ok" : "failed"));
		}
		System.out.println("NVGT " + Engine.version() + ": " + checks + " checks, " + failures + " failures");
		System.exit(failures == 0 ? 0 : 1);
	}
}
