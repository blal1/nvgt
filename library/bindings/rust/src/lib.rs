//! Uses NVGT from Rust, through the functions of library/nvgt_library.h.
//!
//! ```no_run
//! use nvgt::{args, Engine};
//!
//! fn main() -> nvgt::Result<()> {
//! 	let engine = Engine::new()?;
//! 	engine.register("int roll(int sides)", |a| Ok(a[0].to::<i32>()? / 2 + 1))?;
//! 	let script = engine.compile("sums", "int add(int a, int b) { return a + b + roll(6); }")?;
//! 	println!("{}", script.call("add", args![2, 3])?.to::<i32>()?);
//! 	Ok(())
//! }
//! ```
//!
//! # Threads
//! The thread that creates the [`Engine`] is the main thread. Creating, closing and updating the engine, its options, plugins and functions, and loading, releasing, running and executing scripts can only be done there. Elsewhere this returns [`Code::INVALID_STATE`].
//! Engines, scripts and objects can't be given to other threads, because nothing protects the variables of a script from being used by several at once. [`Shared`] allows it where the program or the script takes care of this.

#[macro_use]
mod sys;
mod engine;
mod error;
mod objects;
mod value;

pub use engine::{Engine, LogLevel, Script, ScriptId, Shared};
pub use error::{Code, Error, Result};
pub use objects::{AudioEngine, AudioFlags, Mixer, Object, Pack, Sample, Sound, Variable, Vector};
pub use value::{FromValue, Value};

use std::path::Path;

/// What a function that scripts call can fail with. `?` converts any error to it.
pub type BoxError = Box<dyn std::error::Error + Send + Sync>;

/// Loads the library from this path. Must be called before anything else is used.
///
/// Without it, the path in the environment variable NVGT_LIBRARY is used, or else the library beside the program. On Linux and macOS, the folders that the system searches follow.
pub fn load(path: impl AsRef<Path>) -> Result<()> {
	sys::load(path.as_ref())
}

/// Only for a function that a script is calling: the type of an argument, counted from 0, such as "uint8". Tells what the script expects from a parameter that is declared as ?&out.
pub fn argument_type(index: usize) -> Result<String> {
	let mut name = value::RawValues::one();
	call!(nvgt_get_argument_type(index, name.pointer()))?;
	name.read(0)?.to()
}

/// Only for a function that a script is calling: the script that has called it. Fails with [`Code::NOT_FOUND`] if none did so directly, for example because it was passed to async. Refuse what isn't for every script in this case.
///
/// Compare it with [`Script::id`]. While a script initializes its global variables, [`Engine::load`] and [`Engine::compile`] haven't returned yet, but the script will have this id.
pub fn calling_script() -> Result<ScriptId> {
	let mut id = 0;
	call!(nvgt_get_calling_script(&mut id))?;
	Ok(ScriptId(id))
}

/// The version of NVGT.
pub fn version() -> Result<String> {
	let api = sys::api()?;
	Ok(unsafe { sys::text((api.nvgt_get_version)()) })
}
