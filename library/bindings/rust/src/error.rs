use crate::sys;
use std::fmt;

/// The number of an error. Those below 1000 are the same as the ones that get_last_error() returns in scripts.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Code(pub i32);

impl Code {
	pub const CANCELED: Code = Code(-12);
	pub const UNKNOWN: Code = Code(1);
	pub const INVALID_ARGUMENT: Code = Code(2);
	pub const INVALID_STATE: Code = Code(3);
	pub const NOT_SUPPORTED: Code = Code(4);
	pub const OUT_OF_MEMORY: Code = Code(5);
	pub const NOT_FOUND: Code = Code(6);
	pub const ALREADY_EXISTS: Code = Code(7);
	pub const ACCESS_DENIED: Code = Code(8);
	pub const IN_USE: Code = Code(9);
	pub const NOT_EMPTY: Code = Code(10);
	pub const INVALID_PATH: Code = Code(11);
	pub const DISK_FULL: Code = Code(12);
	pub const READ: Code = Code(13);
	pub const WRITE: Code = Code(14);
	pub const INVALID_DATA: Code = Code(15);
	pub const DECRYPTION: Code = Code(16);
	pub const TIMEOUT: Code = Code(17);
	pub const HOST_NOT_FOUND: Code = Code(18);
	pub const CONNECTION_FAILED: Code = Code(19);
	pub const CONNECTION_LOST: Code = Code(20);
	pub const TLS: Code = Code(21);
	pub const NETWORK: Code = Code(22);
	pub const AUDIO_DEVICE: Code = Code(23);
	/// A script, an object or the engine was already released.
	pub const INVALID_HANDLE: Code = Code(1000);
	/// The message holds the messages of the compiler.
	pub const COMPILATION: Code = Code(1001);
	/// A script threw an exception that it didn't catch. The message tells where.
	pub const EXCEPTION: Code = Code(1002);
	/// The script called exit(), see [`Error::exit_code`].
	pub const EXITED: Code = Code(1003);
}

/// An error of the library or of a script.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Error {
	pub code: Code,
	pub message: String,
	/// What the script gave to exit(), if it did so.
	pub exit_code: Option<i32>,
}

pub type Result<T> = std::result::Result<T, Error>;

impl Error {
	/// A function that scripts call can return this to choose the code that get_last_error() returns in the script.
	pub fn new(code: Code, message: impl Into<String>) -> Error {
		Error { code, message: message.into(), exit_code: None }
	}
}

impl fmt::Display for Error {
	fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
		f.write_str(&self.message)
	}
}

impl std::error::Error for Error {}

/// Turns the result of a function into the last error of the library.
pub(crate) fn check(api: &sys::Api, result: i32) -> Result<()> {
	if result == 0 {
		return Ok(());
	}
	let code = Code(result);
	let message = unsafe { sys::text((api.nvgt_get_last_error_text)()) };
	let exit_code = (code == Code::EXITED).then(|| unsafe { (api.nvgt_get_exit_code)() });
	Err(Error { code, message, exit_code })
}
