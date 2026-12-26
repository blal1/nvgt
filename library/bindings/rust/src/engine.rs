use crate::error::check;
use crate::sys::{self, c_path, c_string, Handle, RawValue};
use crate::value::RawValues;
use crate::{BoxError, Code, Error, Object, Result, Value};
use std::ffi::{c_char, c_void, CString};
use std::marker::PhantomData;
use std::ops::{Deref, DerefMut};
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::path::Path;
use std::ptr::null;
use std::sync::{Mutex, PoisonError};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum LogLevel {
	/// An exception that no call could return, such as one in a coroutine or a thread of the script.
	Error,
	/// A warning of the compiler.
	Warning,
}

type Log = Box<dyn Fn(LogLevel, &str) + Send + Sync>;
type Function = Box<dyn Fn(&mut [Value]) -> std::result::Result<Value, BoxError> + Send + Sync>;

/// The engine of NVGT. There can only be one at a time in a process. It is closed when it's dropped.
pub struct Engine {
	id: Handle,
	closed: bool,
	log: *mut Log,
	functions: Mutex<Vec<*mut Function>>, // The library has pointers to these. They are freed when it can't call anything anymore.
	_main_thread: PhantomData<*const ()>,
}

impl Engine {
	/// Creates the engine on the current thread, which is the main thread from then on.
	pub fn new() -> Result<Engine> {
		Engine::create(None)
	}
	/// The function receives exceptions that nothing else could return, and the warnings of the compiler. It can be called on any thread, but never on 2 at once, and must not use the library.
	pub fn with_log(log: impl Fn(LogLevel, &str) + Send + Sync + 'static) -> Result<Engine> {
		Engine::create(Some(Box::new(log)))
	}
	fn create(log: Option<Log>) -> Result<Engine> {
		let log = log.map_or(std::ptr::null_mut(), |x| Box::into_raw(Box::new(x)));
		let options = sys::Options {
			struct_size: std::mem::size_of::<sys::Options>() as u32,
			flags: 0,
			log_callback: if log.is_null() { None } else { Some(on_log) },
			log_user_data: log.cast(),
		};
		// Exists before the engine does, so that dropping it frees the log function if this fails.
		let mut engine = Engine { id: 0, closed: true, log, functions: Mutex::default(), _main_thread: PhantomData };
		call!(nvgt_engine_create(&options, &mut engine.id))?;
		engine.closed = false;
		Ok(engine)
	}
	/// Destroys the engine with all scripts and objects. Dropping it does the same, but can't tell about errors.
	///
	/// This fails if another thread doesn't stop using the engine, which then continues to exist.
	pub fn close(&mut self) -> Result<()> {
		if !self.closed {
			call!(nvgt_engine_destroy(self.id))?;
			self.closed = true;
		}
		Ok(())
	}

	/// Continues coroutines and collects garbage. Call it regularly. Returns the number of coroutines that still exist.
	pub fn update(&self) -> Result<usize> {
		let mut count = 0;
		call!(nvgt_engine_update(self.id, &mut count))?;
		Ok(count as usize)
	}
	/// The same as #pragma config, for scripts that are loaded afterwards.
	pub fn set_option(&self, name: &str, value: &str) -> Result<()> {
		let (name, value) = (c_string(name)?, c_string(value)?);
		call!(nvgt_engine_set_option(self.id, name.as_ptr(), value.as_ptr()))
	}
	pub fn add_include_directory(&self, path: impl AsRef<Path>) -> Result<()> {
		let path = c_path(path.as_ref())?;
		call!(nvgt_engine_add_include_directory(self.id, path.as_ptr()))
	}
	/// The same as #pragma plugin.
	pub fn load_plugin(&self, name: &str) -> Result<()> {
		let name = c_string(name)?;
		call!(nvgt_engine_load_plugin(self.id, name.as_ptr()))
	}

	/// Offers a function to scripts that are loaded afterwards: `engine.register("int twice(int x)", |a| Ok(a[0].to::<i32>()? * 2))`.
	///
	/// New values of &out and &inout parameters are stored in the slice. An error, or a panic unless the program is built to abort, becomes an exception in the script. The function runs on the thread of the script that calls it.
	pub fn register<R: Into<Value>>(&self, declaration: &str, function: impl Fn(&mut [Value]) -> std::result::Result<R, BoxError> + Send + Sync + 'static) -> Result<()> {
		let declaration = c_string(declaration)?;
		let function: Function = Box::new(move |arguments| function(arguments).map(Into::into));
		let pointer = Box::into_raw(Box::new(function));
		// Stays allocated even if this fails, which is rare.
		self.functions.lock().unwrap_or_else(PoisonError::into_inner).push(pointer);
		call!(nvgt_engine_register_function(self.id, declaration.as_ptr(), on_call, pointer.cast()))
	}

	/// Limits what the scripts that are loaded afterwards can use, with the rules of script_module::set_permissions, such as "*", "-group:filesystem" or the name of a registered function. With an empty list, they can only use the language itself. A script that uses anything else, or #include or #pragma, isn't loaded, which fails with [`Code::ACCESS_DENIED`]. Load plugins and register functions before you name them in a rule. This doesn't limit time or memory. `None` removes the limits.
	pub fn set_script_permissions(&self, rules: Option<&[&str]>) -> Result<()> {
		let strings = c_strings(rules.unwrap_or_default())?;
		let pointers: Vec<_> = strings.iter().map(|a| a.as_ptr()).collect();
		call!(nvgt_engine_set_script_permissions(self.id, if rules.is_some() { pointers.as_ptr() } else { null() }, pointers.len()))
	}

	/// Loads a script and initializes its global variables.
	pub fn load(&self, path: impl AsRef<Path>) -> Result<Script> {
		let path = c_path(path.as_ref())?;
		let mut id = 0;
		call!(nvgt_script_load_file(self.id, path.as_ptr(), &mut id))?;
		Ok(Script { id, engine: self.id, _main_thread: PhantomData })
	}
	/// Compiles the text of a script. The name appears in messages, and relative includes are searched for in its folder.
	pub fn compile(&self, name: &str, code: &str) -> Result<Script> {
		let name = c_string(name)?;
		let mut id = 0;
		call!(nvgt_script_load_string(self.id, name.as_ptr(), code.as_ptr(), code.len(), &mut id))?;
		Ok(Script { id, engine: self.id, _main_thread: PhantomData })
	}

	/// Calls a function that is built into NVGT, such as "ticks".
	pub fn call(&self, function: &str, arguments: &[Value]) -> Result<Value> {
		invoke(sys::api()?.nvgt_engine_call, self.id, function, arguments).map(|r| r.0)
	}
	/// The same, but stores the new values of &out and &inout parameters in the arguments.
	pub fn call_mut(&self, function: &str, arguments: &mut [Value]) -> Result<Value> {
		invoke_mut(sys::api()?.nvgt_engine_call, self.id, function, arguments)
	}
	/// A variable or property that is built into NVGT, such as "sound_master_volume".
	pub fn get(&self, name: &str) -> Result<Value> {
		get(sys::api()?.nvgt_engine_get_global, self.id, name)
	}
	pub fn set(&self, name: &str, value: impl Into<Value>) -> Result<()> {
		set(sys::api()?.nvgt_engine_set_global, self.id, name, &value.into())
	}
	/// Creates an object of a class that is built into NVGT.
	pub fn create_object(&self, class: &str, arguments: &[Value]) -> Result<Object> {
		create_object(self.id, 0, class, arguments)
	}

	/// Speaks and brailles through the screen reader that is running. Fails with [`Code::NOT_FOUND`] if there is none.
	pub fn speak(&self, text: &str, interrupt: bool) -> Result<()> {
		let text = c_string(text)?;
		call!(nvgt_speech_speak(self.id, text.as_ptr(), interrupt.into()))
	}
	pub fn stop_speech(&self) -> Result<()> {
		call!(nvgt_speech_stop(self.id))
	}
	/// The name of the screen reader that is running, or an empty string.
	pub fn screen_reader(&self) -> Result<String> {
		let mut name = RawValues::one();
		call!(nvgt_speech_get_screen_reader(self.id, name.pointer()))?;
		name.read(0)?.to()
	}

	pub(crate) fn id(&self) -> Handle {
		self.id
	}
}
impl Drop for Engine {
	fn drop(&mut self) {
		if self.close().is_err() {
			return; // The library can still call the functions, so they are never freed.
		}
		unsafe {
			if !self.log.is_null() {
				drop(Box::from_raw(self.log));
			}
			for function in self.functions.get_mut().unwrap_or_else(PoisonError::into_inner).drain(..) {
				drop(Box::from_raw(function));
			}
		}
	}
}

/// Tells which script this is, see [`Script::id`] and [`calling_script`](crate::calling_script). No other script gets the same one, even after this one was released.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct ScriptId(pub(crate) Handle);

/// A script that was loaded. It is released when it's dropped, unless it is running.
pub struct Script {
	id: Handle,
	engine: Handle,
	_main_thread: PhantomData<*const ()>,
}

impl Script {
	pub fn id(&self) -> ScriptId {
		ScriptId(self.id)
	}
	/// Unloads the script. Dropping it does the same, but can't tell about errors, such as [`Code::IN_USE`] if it's running.
	pub fn release(&mut self) -> Result<()> {
		if self.id != 0 {
			call!(nvgt_script_release(self.id))?;
			self.id = 0;
		}
		Ok(())
	}
	/// Runs main() until it and all coroutines have ended, then on_exit(). A script with app_iterate() instead of main() is run until it ends. The arguments become ARGS. Returns the exit code.
	pub fn run(&self, arguments: &[&str]) -> Result<i32> {
		let strings = c_strings(arguments)?;
		let pointers: Vec<_> = strings.iter().map(|a| a.as_ptr()).collect();
		let mut code = 0;
		call!(nvgt_script_run(self.id, pointers.as_ptr(), pointers.len(), &mut code))?;
		Ok(code)
	}
	/// Starts a script with app_iterate(), which is then run by the loop of the program. Calls app_init(). Returns the exit code if the script has already ended.
	pub fn start(&self, arguments: &[&str]) -> Result<Option<i32>> {
		let strings = c_strings(arguments)?;
		let pointers: Vec<_> = strings.iter().map(|a| a.as_ptr()).collect();
		let (mut running, mut code) = (0, 0);
		call!(nvgt_script_start(self.id, pointers.as_ptr(), pointers.len(), &mut running, &mut code))?;
		Ok((running == 0).then_some(code))
	}
	/// Processes events, continues coroutines and calls app_iterate() once. Use this instead of [`Engine::update`] after [`Script::start`]. Returns the exit code if the script has ended.
	pub fn iterate(&self) -> Result<Option<i32>> {
		let (mut running, mut code) = (0, 0);
		call!(nvgt_script_iterate(self.id, &mut running, &mut code))?;
		Ok((running == 0).then_some(code))
	}
	/// Ends a script early that was started with [`Script::start`]. Returns the exit code.
	pub fn stop(&self) -> Result<i32> {
		let mut code = 0;
		call!(nvgt_script_stop(self.id, &mut code))?;
		Ok(code)
	}
	/// Compiles and executes statements that return nothing.
	pub fn execute(&self, code: &str) -> Result<()> {
		let code = c_string(code)?;
		call!(nvgt_script_execute(self.id, code.as_ptr(), null(), std::ptr::null_mut()))
	}
	/// Compiles and executes statements that return something: `script.evaluate("return health * 2;", "int")`.
	pub fn evaluate(&self, code: &str, return_type: &str) -> Result<Value> {
		let (code, return_type) = (c_string(code)?, c_string(return_type)?);
		let mut result = RawValues::one();
		call!(nvgt_script_execute(self.id, code.as_ptr(), return_type.as_ptr(), result.pointer()))?;
		result.read(0)
	}
	/// Calls a function. Give its declaration instead of the name if several suit the arguments.
	pub fn call(&self, function: &str, arguments: &[Value]) -> Result<Value> {
		invoke(sys::api()?.nvgt_script_call, self.id, function, arguments).map(|r| r.0)
	}
	/// The same, but stores the new values of &out and &inout parameters in the arguments.
	pub fn call_mut(&self, function: &str, arguments: &mut [Value]) -> Result<Value> {
		invoke_mut(sys::api()?.nvgt_script_call, self.id, function, arguments)
	}
	/// A global variable.
	pub fn get(&self, name: &str) -> Result<Value> {
		get(sys::api()?.nvgt_script_get_global, self.id, name)
	}
	pub fn set(&self, name: &str, value: impl Into<Value>) -> Result<()> {
		set(sys::api()?.nvgt_script_set_global, self.id, name, &value.into())
	}
	/// Creates an object of a class of this script or of NVGT.
	pub fn create_object(&self, class: &str, arguments: &[Value]) -> Result<Object> {
		create_object(self.engine, self.id, class, arguments)
	}
}
impl Drop for Script {
	fn drop(&mut self) {
		let _ = self.release();
	}
}

/// Allows other threads, and functions that scripts call, to use a script or an object. Put it into an `Arc` if there are several.
///
/// What only the main thread can do still fails elsewhere. That includes releasing a script, so drop the last reference to it on the main thread, otherwise it stays loaded until the engine is closed.
pub struct Shared<T>(T);
unsafe impl<T> Send for Shared<T> {}
unsafe impl<T> Sync for Shared<T> {}

impl<T> Shared<T> {
	/// # Safety
	/// Nothing protects the variables and objects of a script from being used by several threads at once. The program or the script must make sure that this doesn't happen, for example with a mutex.
	pub unsafe fn new(value: T) -> Shared<T> {
		Shared(value)
	}
	pub fn into_inner(self) -> T {
		self.0
	}
}
impl<T> Deref for Shared<T> {
	type Target = T;
	fn deref(&self) -> &T {
		&self.0
	}
}
impl<T> DerefMut for Shared<T> {
	fn deref_mut(&mut self) -> &mut T {
		&mut self.0
	}
}

fn c_strings(strings: &[&str]) -> Result<Vec<CString>> {
	strings.iter().map(|s| c_string(s)).collect()
}

type Call = unsafe extern "C" fn(Handle, *const c_char, *mut RawValue, usize, *mut RawValue) -> i32;
type Get = unsafe extern "C" fn(Handle, *const c_char, *mut RawValue) -> i32;
type Set = unsafe extern "C" fn(Handle, *const c_char, *const RawValue) -> i32;

pub(crate) fn invoke(function: Call, target: Handle, name: &str, arguments: &[Value]) -> Result<(Value, RawValues)> {
	let name = c_string(name)?;
	let mut raw = RawValues::of(arguments);
	let mut result = RawValues::one();
	check(sys::api()?, unsafe { function(target, name.as_ptr(), raw.pointer(), arguments.len(), result.pointer()) })?;
	Ok((result.read(0)?, raw))
}
pub(crate) fn invoke_mut(function: Call, target: Handle, name: &str, arguments: &mut [Value]) -> Result<Value> {
	let (result, raw) = invoke(function, target, name, arguments)?;
	for (i, value) in arguments.iter_mut().enumerate() {
		if raw.0[i] != value.raw() {
			*value = raw.read(i)?;
		}
	}
	Ok(result)
}
pub(crate) fn get(function: Get, target: Handle, name: &str) -> Result<Value> {
	let name = c_string(name)?;
	let mut value = RawValues::one();
	check(sys::api()?, unsafe { function(target, name.as_ptr(), value.pointer()) })?;
	value.read(0)
}
pub(crate) fn set(function: Set, target: Handle, name: &str, value: &Value) -> Result<()> {
	let name = c_string(name)?;
	check(sys::api()?, unsafe { function(target, name.as_ptr(), &value.raw()) })
}
fn create_object(engine: Handle, script: Handle, class: &str, arguments: &[Value]) -> Result<Object> {
	let class = c_string(class)?;
	let mut raw = RawValues::of(arguments);
	let mut id = 0;
	call!(nvgt_object_create(engine, script, class.as_ptr(), raw.pointer(), arguments.len(), &mut id))?;
	Ok(Object::new(id))
}

unsafe extern "C" fn on_log(log: *mut c_void, level: i32, text: *const c_char) {
	let level = if level == 2 { LogLevel::Warning } else { LogLevel::Error };
	let _ = catch_unwind(AssertUnwindSafe(|| (*log.cast::<Log>())(level, &sys::text(text))));
}
unsafe extern "C" fn on_call(function: *mut c_void, raw: *mut RawValue, count: usize, result: *mut RawValue) -> i32 {
	let raw: &mut [RawValue] = if count == 0 { &mut [] } else { std::slice::from_raw_parts_mut(raw, count) };
	let run = || {
		run_function(&*function.cast::<Function>(), raw).map_err(|e| match e.downcast::<Error>() {
			Ok(e) => *e,
			Err(e) => Error::new(Code::UNKNOWN, e.to_string()),
		})
	};
	let error = match catch_unwind(AssertUnwindSafe(run)) {
		Ok(Ok(value)) => {
			*result = value;
			return 0;
		}
		Ok(Err(e)) => e,
		Err(panic) => {
			let text = panic.downcast_ref::<&str>().copied().or_else(|| panic.downcast_ref::<String>().map(String::as_str));
			Error::new(Code::UNKNOWN, text.unwrap_or("the function panicked"))
		}
	};
	let code = if error.code.0 == 0 { Code::UNKNOWN.0 } else { error.code.0 };
	if let (Ok(api), Ok(text)) = (sys::api(), c_string(&error.message.replace('\0', " "))) {
		(api.nvgt_set_error)(code, text.as_ptr());
	}
	code
}
unsafe fn run_function(function: &Function, raw: &mut [RawValue]) -> std::result::Result<RawValue, BoxError> {
	let mut arguments = raw.iter().map(|r| Value::read(r)).collect::<Result<Vec<_>>>()?;
	let given = arguments.clone();
	let mut result = RawValues(vec![function(&mut arguments)?.give()?]);
	for (i, value) in arguments.iter().enumerate() {
		if *value != given[i] {
			let changed = value.give()?;
			(sys::api()?.nvgt_value_clear)(&mut raw[i]);
			raw[i] = changed;
		}
	}
	Ok(std::mem::take(&mut result.0[0])) // From here on it belongs to the library.
}
