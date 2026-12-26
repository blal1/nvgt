//! Tests the binding for Rust without any sound, speech or window.
//! usage: cargo test -- path_to_the_library, or set the environment variable NVGT_LIBRARY
//! AI-generated.
use nvgt::{args, AudioEngine, AudioFlags, Code, Engine, Error, LogLevel, Mixer, Object, Pack, Result, Script, Shared, Sound, Value, Variable};
use std::path::PathBuf;
use std::sync::atomic::{AtomicUsize, Ordering::SeqCst};
use std::sync::{Arc, Mutex, OnceLock};
use std::time::Duration;

const UNICODE: &str = "déjà vu 日本語 \u{1f600}";
static LOG: Mutex<Vec<String>> = Mutex::new(Vec::new());

fn engine() -> Result<Engine> {
	let engine = Engine::with_log(|level, text| {
		LOG.lock().unwrap().push(format!("{level:?}: {text}"));
		assert_eq!(level, LogLevel::Warning, "this must be ignored");
	})?;
	AudioEngine::new(&engine, AudioFlags::NO_DEVICE, 44100, 2)?.set_default()?; // So that nothing opens a sound device.
	Ok(engine)
}
#[track_caller]
fn fails<T>(code: Code, result: Result<T>) -> Error {
	let error = result.err().expect("this should have failed");
	assert_eq!(error.code, code, "{error}");
	assert!(!error.message.is_empty());
	error
}
fn folder() -> PathBuf {
	static COUNT: AtomicUsize = AtomicUsize::new(0);
	let path = std::env::temp_dir().join(format!("nvgt_rust_{}_{}", std::process::id(), COUNT.fetch_add(1, SeqCst)));
	std::fs::create_dir_all(&path).unwrap();
	path
}

fn values() -> Result<()> {
	let engine = engine()?;
	let script = engine.compile("values", r#"
		int health = 10; string text = "abc"; const int fixed = 4;
		int add(int a, int b = fixed * 2) { return a + b; }
		string twice(const string&in x) { return x + x; }
		string over(int x) { return "int"; } string over(double x) { return "double"; } string over(const string&in x) { return "string"; } string over(bool x) { return "bool"; } string over(dictionary@ x) { return x is null ? "null" : "object"; }
		uint8 small(uint8 x) { return x; } uint64 big(uint64 x) { return x; } int64 negative(int64 x) { return -x; } float half(float x) { return x / 2; } bool invert(bool x) { return !x; }
		void outs(int&out a, string&out b, dictionary@&out c, double&inout d, string&inout e, int f) { a = 6; b = "out"; @c = dictionary = {{"k", 8}}; d *= 2; e += "!"; }
		void nothing() {}
	"#)?;
	assert_eq!(script.call("add", args![2, 3])?, Value::Int(5));
	assert_eq!(script.call("add", args![2])?.to::<i32>()?, 10);
	assert_eq!(script.call("int add(int, int)", args![2u8, -3i16])?.to::<i64>()?, -1);
	assert_eq!(script.call("twice", args![UNICODE])?.to::<String>()?, UNICODE.repeat(2));
	assert_eq!(script.call("twice", args![""])?, "".into());
	assert_eq!(script.call("twice", args!["a\0b"])?, "a\0ba\0b".into());
	let bytes = script.call("twice", args![&[97u8, 0, 255][..]])?;
	assert_eq!(bytes, Value::Bytes(vec![97, 0, 255, 97, 0, 255]));
	assert_eq!(bytes.to::<Vec<u8>>()?.len(), 6);
	fails(Code::INVALID_DATA, bytes.to::<String>());
	for (value, name) in [(1.into(), "int"), (1.5.into(), "double"), ("1".into(), "string"), (true.into(), "bool"), (Value::Null, "null"), (None::<i32>.into(), "null")] {
		assert_eq!(script.call("over", &[value])?, name.into());
	}
	assert_eq!(script.call("small", args![255])?, Value::Uint(255));
	fails(Code::INVALID_ARGUMENT, script.call("small", args![256]));
	let big = script.call("big", args![u64::MAX])?;
	assert_eq!(big.to::<u64>()?, u64::MAX);
	fails(Code::INVALID_DATA, big.to::<i64>());
	fails(Code::INVALID_DATA, script.call("negative", args![1])?.to::<u32>());
	assert_eq!(script.call("negative", args![i64::MAX])?.to::<i64>()?, -i64::MAX);
	assert_eq!(script.call("half", args![0.5f32])?.to::<f32>()?, 0.25);
	fails(Code::INVALID_DATA, script.call("half", args![1])?.to::<i32>());
	assert!(!script.call("invert", args![true])?.to::<bool>()?);
	assert!(script.call("nothing", args![])?.is_null());

	let mut values = [Value::Null, Value::Null, Value::Null, 1.5.into(), "in".into(), 5.into()];
	assert!(script.call_mut("outs", &mut values)?.is_null());
	assert_eq!((&values[0], &values[1], &values[3], &values[4], &values[5]), (&6.into(), &"out".into(), &3.0.into(), &"in!".into(), &5.into()));
	assert_eq!(values[2].to::<Object>()?.call("exists", args!["k"])?, true.into());

	script.set("text", UNICODE)?;
	assert_eq!(script.get("text")?, UNICODE.into());
	script.set("health", script.get("health")?.to::<i32>()? + 1)?;
	assert_eq!(script.evaluate("health += 4; return health * 2;", "int")?, 30.into());
	script.execute("health = 3;")?;
	assert_eq!(script.get("health")?, 3.into());
	fails(Code::ACCESS_DENIED, script.set("fixed", 1));
	fails(Code::INVALID_ARGUMENT, script.call("add\0", args![1]));
	assert!(engine.call("ticks", args![])?.to::<u64>()? > 0 && !engine.get("SCRIPT_COMPILED")?.to::<bool>()?);
	Ok(())
}

fn errors() -> Result<()> {
	let engine = engine()?;
	assert!(fails(Code::COMPILATION, engine.compile("broken", "int f() { return undefined_name; }")).message.contains("undefined_name"));
	let mut script = engine.compile("errors", "void fail(const string&in x) { throw(x); } void quit(int x) { exit(x); }")?;
	assert!(fails(Code::EXCEPTION, script.call("fail", args![UNICODE])).message.contains(UNICODE));
	fails(Code::NOT_FOUND, script.call("missing", args![]));
	fails(Code::NOT_FOUND, engine.load("this file doesn't exist.nvgt"));
	assert_eq!(fails(Code::EXITED, script.call("quit", args![21])).exit_code, Some(21));
	script.release()?;
	script.release()?;
	fails(Code::INVALID_HANDLE, script.call("quit", args![1]));
	Ok(())
}

fn callbacks() -> Result<()> {
	let engine = engine()?;
	let script: Arc<OnceLock<Shared<Script>>> = Arc::default();
	let kept: Arc<Mutex<Option<Shared<Object>>>> = Arc::default();
	let alive = Arc::new(());
	engine.register("int game::twice(int x)", |a| Ok(a[0].to::<i32>()? * 2))?;
	engine.register("string echo(const string&in x)", |a| Ok(a[0].clone()))?;
	engine.register("void fail(const string&in x)", |a| Err::<(), _>(format!("no {}", a[0]).into()))?;
	engine.register("void fail_with_code()", |_| Err::<(), _>(Error::new(Code::TIMEOUT, "too late").into()))?;
	engine.register("void panics(const string&in x)", |a| -> std::result::Result<(), nvgt::BoxError> { panic!("panic {}", a[0]) })?;
	engine.register("int wrong()", |_| Ok("not a number"))?;
	engine.register("string join(const string&in a, string&inout b, int&out c)", |a| {
		let result = format!("{}+{}", a[0], a[1]);
		a[1] = "changed".into();
		a[2] = 5.into();
		Ok(result)
	})?;
	engine.register("dictionary@ change(dictionary@ d)", { let kept = kept.clone(); move |a| {
		let Some(object) = a[0].to::<Option<Object>>()? else { return Ok(Value::Null) };
		object.call("set", args!["added", 5])?;
		*kept.lock().unwrap() = Some(unsafe { Shared::new(object.clone()) });
		Ok(object.into())
	} })?;
	engine.register("void nested(const string&in name)", { let script = script.clone(); move |a| Ok(script.get().unwrap().call(&a[0].to::<String>()?, args![])?) })?;
	engine.register("void act()", { let alive = alive.clone(); move |_| { let _ = &alive; Ok(()) } })?;
	fails(Code::ALREADY_EXISTS, engine.register("void act()", |_| Ok(())));
	fails(Code::INVALID_ARGUMENT, engine.register("nonsense", |_| Ok(())));
	let loaded = engine.compile("callbacks", r#"
		int doubled(int x) { return game::twice(x); }
		string e(const string&in x) { return echo(x); }
		void uncaught() { fail("way"); }
		string caught() { try { fail("1"); } catch { return get_exception_info(); } return ""; }
		string code() { try { fail_with_code(); } catch { return get_exception_info() + get_last_error(); } return ""; }
		string panicking() { try { panics("now"); } catch { return get_exception_info(); } return ""; }
		void bad() { wrong(); }
		string joined() { string s = "b"; int o; string r = join("a", s, o); return r + s + o; }
		int objects() { dictionary d; dictionary@ e = change(d); return int(d["added"]) + (e is d ? 1 : 0) + (change(null) is null ? 10 : 0); }
		void leave() { exit(33); } void leave_nested() { nested("leave"); }
	"#)?;
	assert!(script.set(unsafe { Shared::new(loaded) }).is_ok());
	let s = script.get().unwrap();
	assert_eq!(s.call("doubled", args![4])?, 8.into());
	assert_eq!(s.call("e", args![UNICODE])?, UNICODE.into());
	assert_eq!(s.call("e", args![vec![255u8, 0]])?, Value::Bytes(vec![255, 0]));
	assert!(fails(Code::EXCEPTION, s.call("uncaught", args![])).message.contains("no way"));
	assert_eq!(s.call("caught", args![])?, "no 1".into());
	assert_eq!(s.call("code", args![])?, "too late17".into());
	assert_eq!(s.call("panicking", args![])?, "panic now".into());
	assert!(fails(Code::EXCEPTION, s.call("bad", args![])).message.contains("wrong"));
	assert_eq!(s.call("joined", args![])?, "a+bchanged5".into());
	assert_eq!(s.call("objects", args![])?, 16.into());
	let object = kept.lock().unwrap().take().unwrap().into_inner();
	assert_eq!(object.call("exists", args!["added"])?, true.into());
	assert_eq!(fails(Code::EXITED, s.call("leave_nested", args![])).exit_code, Some(33));
	assert_eq!(Arc::strong_count(&alive), 2);
	drop(engine);
	assert_eq!(Arc::strong_count(&alive), 1); // The functions were freed.
	fails(Code::INVALID_HANDLE, object.get("x"));
	Ok(())
}

fn objects() -> Result<()> {
	let engine = engine()?;
	let script = engine.compile("objects", r#"
		int alive = 0;
		class thing { int x = 1; string name; thing(int x, const string&in name = "default") { this.x = x; this.name = name; alive++; } ~thing() { alive--; } int twice() { return x * 2; } }
		thing@ make(int x) { return x < 0 ? null : thing(x); }
		int sum(array<int>@ a) { int r = 0; for (uint i = 0; i < a.length(); i++) r += a[i]; return r; }
		sound s; sound@ get() { return s; }
	"#)?;
	let thing = script.create_object("thing", args![5])?;
	assert_eq!(thing.call("twice", args![])?, 10.into());
	assert_eq!(thing.get("name")?, "default".into());
	thing.set("x", 7)?;
	assert_eq!(thing.class()?, "thing");
	let second = thing.clone();
	drop(thing);
	assert_eq!((script.get("alive")?, second.get("x")?), (1.into(), 7.into()));
	drop(second);
	assert_eq!(script.get("alive")?, 0.into());
	assert!(script.call("make", args![-1])?.is_null());
	assert_eq!(script.call("make", args![3])?.to::<Object>()?.call("twice", args![])?, 6.into());
	assert_eq!(script.get("alive")?, 0.into());
	let numbers = engine.create_object("array<int>", args![3u32])?;
	numbers.call("insert_last", args![4])?;
	assert_eq!(script.call("sum", args![&numbers])?, 4.into());
	fails(Code::NOT_FOUND, engine.create_object("missing", args![]));
	assert!(!Sound::from(script.call("get", args![])?.to::<Object>()?).playing()?);
	Ok(())
}

fn threads() -> Result<()> {
	let mut engine = engine()?;
	let other = Arc::new(Mutex::new(None));
	engine.register("int twice(int x)", |a| Ok(a[0].to::<i32>()? * 2))?;
	engine.register("void here()", { let other = other.clone(); move |_| { *other.lock().unwrap() = Some(std::thread::current().id()); Ok(()) } })?;
	let script = engine.compile("threads", "int f(int x) { return twice(x) + 1; } void forever() { while (true) wait(1); } int child() { here(); return 3; } int g() { async<int> a(child); return a.value; }")?;
	let script = Arc::new(unsafe { Shared::new(script) }); // The functions that are called on several threads use no variables.
	let threads: Vec<_> = (0..6).map(|n| { let script = script.clone(); std::thread::spawn(move || (0..500).all(|i| script.call("f", args![i + n]).unwrap() == Value::from((i + n) * 2 + 1))) }).collect();
	assert!(threads.into_iter().all(|t| t.join().unwrap()));
	assert_eq!(script.call("g", args![])?, 3.into());
	assert!(other.lock().unwrap().is_some_and(|id| id != std::thread::current().id()));
	let stuck = { let script = script.clone(); std::thread::spawn(move || {
		fails(Code::INVALID_STATE, script.run(&[]));
		fails(Code::CANCELED, script.call("forever", args![]));
	}) };
	std::thread::sleep(Duration::from_millis(300));
	assert!(!stuck.is_finished());
	engine.close()?; // Aborts the call that would never return.
	stuck.join().unwrap();
	Ok(())
}

fn run() -> Result<()> {
	let engine = engine()?;
	let script = engine.compile("run", "int n = 0; void co(dictionary@ d) { n += 10; yield(); n += 10; } int main() { create_coroutine(co, null); yield(); yield(); yield(); if (ARGS.length() == 3) n += ARGS[2].length(); return n; }")?;
	assert_eq!(script.run(&["one", "é"])?, 22);
	assert_eq!(script.run(&[])?, 42);
	fails(Code::INVALID_ARGUMENT, script.run(&["a\0b"]));
	assert!(fails(Code::EXCEPTION, engine.compile("failing", "void main() { throw(\"main failed\"); }")?.run(&[])).message.contains("main failed"));
	let folder = folder();
	let sub = folder.join(UNICODE);
	std::fs::create_dir(&sub).unwrap();
	std::fs::write(sub.join("other.nvgt"), "int from_other() { return 5; }").unwrap();
	let main = folder.join("main.nvgt");
	std::fs::write(&main, "#include \"other.nvgt\"\nint main() { return from_other() * 6; }").unwrap();
	fails(Code::COMPILATION, engine.load(&main));
	engine.add_include_directory(&sub)?;
	assert_eq!(engine.load(&main)?.run(&[])?, 30);
	std::fs::remove_dir_all(folder).unwrap();
	Ok(())
}

fn references() -> Result<()> {
	let engine = engine()?;
	let (score, name) = (Variable::new(&engine, "int", 5)?, Variable::new(&engine, "string", UNICODE)?);
	let shared = |x: &Variable| unsafe { Shared::new(x.clone()) }; // Only this thread uses them.
	engine.register("int& score()", { let score = shared(&score); move |_| Ok(Value::from(&*score)) })?;
	engine.register("string& name()", { let name = shared(&name); move |_| Ok(Value::from(&*name)) })?;
	engine.register("int& wrong()", |_| Ok(5))?;
	let script = engine.compile("references", "int f() { score() += 2; name() += '!'; return score(); } void w() { wrong(); }")?;
	assert_eq!(script.call("f", args![])?, 7.into());
	assert_eq!((score.value()?, name.value()?), (7.into(), format!("{UNICODE}!").into()));
	score.set_value(40)?;
	assert_eq!(script.call("f", args![])?, 42.into());
	fails(Code::EXCEPTION, script.call("w", args![]));
	fails(Code::INVALID_ARGUMENT, score.call("f", args![]));
	fails(Code::INVALID_ARGUMENT, score.set_value("text"));
	assert_eq!(Variable::new(&engine, "bool", ())?.value()?, false.into());
	Ok(())
}

fn any_type() -> Result<()> {
	let engine = engine()?;
	let seen: Arc<Mutex<Vec<String>>> = Arc::default();
	engine.register("void see(const ?&in x)", { let seen = seen.clone(); move |a| {
		seen.lock().unwrap().push(format!("{} {}", nvgt::argument_type(0)?, a[0]));
		Ok(())
	} })?;
	engine.register("void fill(?&out x)", |a| {
		a[0] = if nvgt::argument_type(0)? == "string" { UNICODE.into() } else { 5.into() };
		Ok(())
	})?;
	let script = engine.compile("any", "string f() { see(1); see(0.5); see('a'); see(true); int i; string s; fill(i); fill(s); return s + i; }")?;
	assert_eq!(script.call("f", args![])?, format!("{UNICODE}5").into());
	let seen = seen.lock().unwrap();
	assert_eq!((seen.len(), &*seen[0], &*seen[2], &*seen[3]), (4, "int 1", "string a", "bool true"));
	assert!(nvgt::argument_type(0).is_err());
	Ok(())
}

fn limits() -> Result<()> {
	let engine = engine()?;
	let callers: Arc<Mutex<Vec<nvgt::ScriptId>>> = Arc::default();
	engine.register("int secret()", { let callers = callers.clone(); move |_| {
		callers.lock().unwrap().push(nvgt::calling_script()?);
		Ok(5)
	} })?;
	engine.register("int allowed()", |_| Ok(6))?;
	let first = engine.compile("first", "int early = secret(); int f() { return secret(); }")?;
	let second = engine.compile("second", "int f() { return secret(); } int g() { async<int> a(secret); a.wait(); return a.failed ? 1 : 0; }")?;
	assert_eq!((second.call("f", args![])?, first.call("f", args![])?), (5.into(), 5.into()));
	assert_eq!(*callers.lock().unwrap(), [first.id(), second.id(), first.id()]);
	assert_ne!(first.id(), second.id());
	assert_eq!(second.call("g", args![])?, 1.into());
	fails(Code::INVALID_STATE, nvgt::calling_script());
	engine.set_script_permissions(Some(&["group:core", "allowed"]))?;
	assert!(fails(Code::ACCESS_DENIED, engine.compile("a", "int f() { return secret(); }")).message.contains("secret"));
	fails(Code::ACCESS_DENIED, engine.compile("a", "#include \"a.nvgt\""));
	fails(Code::INVALID_ARGUMENT, engine.set_script_permissions(Some(&["nonsense"])));
	assert_eq!(engine.compile("a", "int f() { return allowed(); }")?.call("f", args![])?, 6.into());
	engine.set_script_permissions(Some(&[]))?;
	fails(Code::ACCESS_DENIED, engine.compile("a", "int f() { return allowed(); }"));
	engine.set_script_permissions(None)?;
	assert_eq!(engine.compile("a", "int f() { return secret(); }")?.call("f", args![])?, 5.into());
	Ok(())
}

fn applications() -> Result<()> {
	let engine = engine()?;
	let script = engine.compile("application", "int n = 0; string state; string[] args; app_result app_init() { args = ARGS; n = 0; state = 'started'; return APP_CONTINUE; } bool app_iterate() { return ++n < 5; } void app_quit(app_result r) { state = 'result ' + int(r); }")?;
	assert_eq!(script.start(&["a", UNICODE])?, None);
	assert_eq!(script.evaluate("return args[2];", "string")?, UNICODE.into());
	assert_eq!(script.get("state")?, "started".into());
	fails(Code::INVALID_STATE, engine.update());
	let mut count = 1;
	while script.iterate()?.is_none() {
		count += 1;
	}
	assert_eq!((count, script.get("state")?), (5, "result 1".into()));
	fails(Code::INVALID_STATE, script.iterate());
	assert_eq!((script.start(&[])?, script.iterate()?, script.stop()?, script.get("n")?), (None, None, 0, 1.into()));
	assert_eq!((script.run(&[])?, script.get("n")?), (0, 5.into()));
	let failing = engine.compile("failing", "bool app_iterate() { throw('failed'); return true; }")?;
	failing.start(&[])?;
	assert!(fails(Code::EXCEPTION, failing.iterate()).message.contains("failed"));
	script.start(&[])?; // Left running when the engine is closed.
	Ok(())
}

fn engines() -> Result<()> {
	LOG.lock().unwrap().clear();
	let mut first = engine()?;
	fails(Code::ALREADY_EXISTS, Engine::new());
	fails(Code::ALREADY_EXISTS, nvgt::load("other"));
	let script = first.compile("engines", "int n = 0; void co(dictionary@ d) { for (int i = 0; i < 3; i++) { n++; yield(); } } void start() { create_coroutine(co, null); } void bad(dictionary@ d) { throw(\"lost\"); } void start_bad() { create_coroutine(bad, null); }")?;
	script.call("start", args![])?;
	for _ in 0..10 {
		if first.update()? == 0 {
			break;
		}
	}
	assert_eq!(script.get("n")?, 3.into());
	script.call("start_bad", args![])?;
	first.update()?;
	{
		let log = LOG.lock().unwrap_or_else(|e| e.into_inner());
		assert!(log.len() == 1 && log[0].starts_with("Error: ") && log[0].contains("lost"));
	}
	let literal = "int f() { return 'a'; }";
	fails(Code::COMPILATION, first.compile("a", literal));
	first.set_option("scripting.use_character_literals", "")?;
	assert_eq!(first.compile("a", literal)?.call("f", args![])?, 97.into());
	fails(Code::NOT_FOUND, first.load_plugin("missing"));
	first.screen_reader()?;
	let left = first.create_object("dictionary", args![])?;
	first.close()?;
	first.close()?;
	fails(Code::INVALID_HANDLE, script.call("start", args![]));
	fails(Code::INVALID_HANDLE, first.compile("a", ""));
	drop((script, left, first));
	for _ in 0..20 {
		let next = engine()?;
		next.register("int twice(int x)", |a| Ok(a[0].to::<i32>()? * 2))?;
		assert_eq!(next.compile("next", "int f() { return twice(2); }")?.call("f", args![])?, 4.into());
	}
	Ok(())
}

fn loudness(samples: &[f32], channel: usize) -> f32 {
	samples.iter().skip(channel).step_by(2).map(|s| s.abs()).sum::<f32>() / (samples.len() / 2) as f32
}
fn audio() -> Result<()> {
	let engine = engine()?;
	let audio = AudioEngine::new(&engine, AudioFlags::NO_DEVICE | AudioFlags::NO_CLIP, 44100, 2)?;
	let sound = Sound::new(&engine, Some(&audio))?;
	fails(Code::INVALID_STATE, sound.play());
	let tone: Vec<f32> = (0..44100).map(|i| (i as f32 * 440.0 * std::f32::consts::TAU / 44100.0).sin() * 0.5).collect();
	sound.load_pcm(&tone, 44100, 1)?;
	sound.play()?;
	assert!(sound.playing()? && sound.length()? == Duration::from_secs(1));
	let mut block = vec![0.0; 8192 * 2];
	assert_eq!(audio.read(&mut block)?, 8192);
	assert!(loudness(&block, 0) > 0.1);
	assert!((100..250).contains(&sound.position()?.as_millis()));
	fails(Code::INVALID_ARGUMENT, audio.read(&mut [0.0; 3]));
	audio.set_listener(0, Some([0.0; 3]), None, None)?;
	sound.set_position(-5.0, 0.0, 0.0)?;
	audio.read(&mut block)?;
	audio.read(&mut block)?;
	assert!(loudness(&block, 0) > loudness(&block, 1) * 1.5);
	audio.set_listener(0, Some([-10.0, 0.0, 0.0]), None, None)?;
	audio.read(&mut block)?;
	audio.read(&mut block)?;
	assert!(loudness(&block, 1) > loudness(&block, 0) * 1.5);
	sound.pause()?;
	assert!(!sound.playing()?);
	sound.seek(Duration::from_millis(500))?;
	assert_eq!(sound.position()?, Duration::from_millis(500));
	sound.play_looped()?;
	let mixer = Mixer::new(&engine, Some(&audio))?;
	sound.set_parent(Some(&mixer))?;
	mixer.set_volume(0.0)?;
	audio.read(&mut block)?;
	audio.read(&mut block)?;
	assert!(loudness(&block, 0) + loudness(&block, 1) < 0.0002 && sound.playing()?);
	fails(Code::INVALID_ARGUMENT, mixer.set_parent(Some(&sound)));
	fails(Code::INVALID_ARGUMENT, mixer.set_volume(f32::NAN));
	sound.set_parent(None)?;
	sound.set_pan(0.0)?;
	sound.set_pitch(2.0)?;
	sound.stop()?;
	assert!(!sound.playing()?);
	sound.load_pcm(&[0i16; 441], 44100, 1)?;
	assert_eq!(sound.length()?, Duration::from_millis(10));
	sound.load_pcm(&[0i32; 882], 44100, 2)?;
	assert_eq!(sound.length()?, Duration::from_millis(10));
	sound.load_pcm(&[128u8; 882], 44100, 1)?;
	assert_eq!(sound.length()?, Duration::from_millis(20));
	fails(Code::INVALID_ARGUMENT, Sound::from((*mixer).clone()).play());
	Ok(())
}

fn wave() -> Vec<u8> { // A tenth of a second of noise in a file of the format wav.
	let mut data = b"RIFF".to_vec();
	data.extend(8856u32.to_le_bytes());
	data.extend(b"WAVEfmt \x10\0\0\0\x01\0\x01\0");
	data.extend(44100u32.to_le_bytes());
	data.extend(88200u32.to_le_bytes());
	data.extend(b"\x02\0\x10\0data");
	data.extend(8820u32.to_le_bytes());
	data.extend((0..4410).flat_map(|i| ((i * 7919 % 20000 - 10000) as i16).to_le_bytes()));
	data
}
fn packs() -> Result<()> {
	let engine = engine()?;
	let (folder, wave) = (folder(), wave());
	let (file, path) = (folder.join(format!("{UNICODE}.wav")), folder.join("test.dat"));
	std::fs::write(&file, &wave).unwrap();
	let pack = Pack::create(&engine, &path, Some("key"))?;
	pack.add_file(&file, "noise.wav")?;
	pack.add("text", b"a\0b")?;
	fails(Code::NOT_FOUND, pack.add_file("missing", "x"));
	pack.close()?;
	fails(Code::INVALID_STATE, pack.close());
	let pack = Pack::open(&engine, &path, Some("key"))?;
	assert_eq!((pack.read("text")?, pack.read("noise.wav")?), (b"a\0b".to_vec(), wave.clone()));
	fails(Code::NOT_FOUND, pack.read("missing"));
	let sound = Sound::new(&engine, None)?;
	let length = Duration::from_millis(100);
	sound.load_from_pack(&pack, "noise.wav")?;
	assert_eq!(sound.length()?, length);
	sound.load(&file)?;
	assert_eq!(sound.length()?, length);
	sound.load_memory(&wave)?;
	assert_eq!(sound.length()?, length);
	sound.stream(&file)?;
	assert_eq!(sound.length()?, length);
	sound.stream_from_pack(&pack, "noise.wav")?;
	assert_eq!(sound.length()?, length);
	assert!(sound.load_memory(b"not a sound").is_err());
	drop(sound);
	pack.close()?;
	assert!(Pack::open(&engine, &path, Some("wrong")).is_err());
	fails(Code::NOT_FOUND, Pack::open(&engine, folder.join("missing.dat"), None));
	drop(engine);
	std::fs::remove_dir_all(folder).unwrap();
	Ok(())
}

fn main() {
	if let Some(path) = std::env::args_os().nth(1) {
		nvgt::load(path).expect("the library can't be loaded");
	}
	let tests: [(&str, fn() -> Result<()>); 13] = [("values", values), ("errors", errors), ("callbacks", callbacks), ("objects", objects), ("threads", threads), ("run", run), ("references", references), ("any type", any_type), ("limited scripts", limits), ("application callbacks", applications), ("engines", engines), ("audio", audio), ("packs", packs)];
	let mut failures = 0;
	for (name, test) in tests {
		// A failed assertion prints its message itself.
		let ok = match std::panic::catch_unwind(test) {
			Ok(Ok(())) => true,
			Ok(Err(e)) => {
				println!("{e:?}");
				false
			}
			Err(_) => false,
		};
		println!("{name}: {}", if ok { "ok" } else { "failed" });
		failures += usize::from(!ok);
	}
	println!("NVGT {}: {failures} tests failed", nvgt::version().unwrap_or_default());
	std::process::exit(i32::from(failures > 0));
}
