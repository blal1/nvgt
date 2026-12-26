//! The functions of library/nvgt_library.h as they are, in the same order. One that a newer minor version adds needs a line in the table and a method that calls it.
use crate::{Code, Error, Result};
use std::ffi::{c_char, c_void, CStr, CString};
use std::path::{Path, PathBuf};
use std::sync::{Mutex, OnceLock};

pub const API_VERSION: u32 = 0x0001_0002;

pub const NULL: u32 = 0;
pub const BOOL: u32 = 1;
pub const INT: u32 = 2;
pub const UINT: u32 = 3;
pub const FLOAT: u32 = 4;
pub const STRING: u32 = 5;
pub const OBJECT: u32 = 6;

/// Handles are numbers, not addresses.
pub type Handle = usize;

#[repr(C)]
#[derive(Clone, Copy, Default, PartialEq)]
pub struct RawValue {
	pub kind: u32,
	pub flags: u32,
	pub length: u64,
	pub bits: u64, // The bytes of the union.
}

pub type LogCallback = unsafe extern "C" fn(*mut c_void, i32, *const c_char);
pub type FunctionCallback = unsafe extern "C" fn(*mut c_void, *mut RawValue, usize, *mut RawValue) -> i32;

#[repr(C)]
pub struct Options {
	pub struct_size: u32,
	pub flags: u32,
	pub log_callback: Option<LogCallback>,
	pub log_user_data: *mut c_void,
}

macro_rules! functions {
	($($name:ident($($argument:ty),*) $(-> $result:ty)?;)*) => {
		pub struct Api {
			$(pub $name: unsafe extern "C" fn($($argument),*) $(-> $result)?,)*
		}
		impl Api {
			unsafe fn find(library: *mut c_void) -> Result<Api> {
				Ok(Api {
					$($name: std::mem::transmute::<*mut c_void, unsafe extern "C" fn($($argument),*) $(-> $result)?>(symbol(library, concat!(stringify!($name), "\0"))?),)*
				})
			}
		}
	};
}
type Str = *const c_char;
functions! {
	nvgt_get_version() -> Str;
	nvgt_get_last_error_text() -> Str;
	nvgt_get_exit_code() -> i32;
	nvgt_set_error(i32, Str);
	nvgt_engine_create(*const Options, *mut Handle) -> i32;
	nvgt_engine_destroy(Handle) -> i32;
	nvgt_engine_update(Handle, *mut i32) -> i32;
	nvgt_engine_set_option(Handle, Str, Str) -> i32;
	nvgt_engine_add_include_directory(Handle, Str) -> i32;
	nvgt_engine_load_plugin(Handle, Str) -> i32;
	nvgt_engine_register_function(Handle, Str, FunctionCallback, *mut c_void) -> i32;
	nvgt_get_argument_type(usize, *mut RawValue) -> i32;
	nvgt_get_calling_script(*mut Handle) -> i32;
	nvgt_engine_set_script_permissions(Handle, *const Str, usize) -> i32;
	nvgt_variable_create(Handle, Str, *const RawValue, *mut Handle) -> i32;
	nvgt_variable_get(Handle, *mut RawValue) -> i32;
	nvgt_variable_set(Handle, *const RawValue) -> i32;
	nvgt_value_copy(*mut RawValue, *const RawValue) -> i32;
	nvgt_value_clear(*mut RawValue);
	nvgt_script_load_file(Handle, Str, *mut Handle) -> i32;
	nvgt_script_load_string(Handle, Str, *const u8, usize, *mut Handle) -> i32;
	nvgt_script_release(Handle) -> i32;
	nvgt_script_run(Handle, *const Str, usize, *mut i32) -> i32;
	nvgt_script_start(Handle, *const Str, usize, *mut i32, *mut i32) -> i32;
	nvgt_script_iterate(Handle, *mut i32, *mut i32) -> i32;
	nvgt_script_stop(Handle, *mut i32) -> i32;
	nvgt_script_execute(Handle, Str, Str, *mut RawValue) -> i32;
	nvgt_script_call(Handle, Str, *mut RawValue, usize, *mut RawValue) -> i32;
	nvgt_engine_call(Handle, Str, *mut RawValue, usize, *mut RawValue) -> i32;
	nvgt_script_get_global(Handle, Str, *mut RawValue) -> i32;
	nvgt_script_set_global(Handle, Str, *const RawValue) -> i32;
	nvgt_engine_get_global(Handle, Str, *mut RawValue) -> i32;
	nvgt_engine_set_global(Handle, Str, *const RawValue) -> i32;
	nvgt_object_create(Handle, Handle, Str, *mut RawValue, usize, *mut Handle) -> i32;
	nvgt_object_release(Handle) -> i32;
	nvgt_object_call(Handle, Str, *mut RawValue, usize, *mut RawValue) -> i32;
	nvgt_object_get(Handle, Str, *mut RawValue) -> i32;
	nvgt_object_set(Handle, Str, *const RawValue) -> i32;
	nvgt_object_get_type(Handle, *mut RawValue) -> i32;
	nvgt_audio_create(Handle, u32, i32, i32, *mut Handle) -> i32;
	nvgt_audio_set_default(Handle) -> i32;
	nvgt_audio_read(Handle, *mut f32, u64, *mut u64) -> i32;
	nvgt_audio_set_listener(Handle, u32, *const f32, *const f32, *const f32) -> i32;
	nvgt_mixer_create(Handle, Handle, *mut Handle) -> i32;
	nvgt_sound_create(Handle, Handle, *mut Handle) -> i32;
	nvgt_sound_load(Handle, Str, Handle) -> i32;
	nvgt_sound_stream(Handle, Str, Handle) -> i32;
	nvgt_sound_load_memory(Handle, *const u8, usize) -> i32;
	nvgt_sound_load_pcm(Handle, *const c_void, usize, i32, i32, i32) -> i32;
	nvgt_sound_play(Handle, i32) -> i32;
	nvgt_sound_pause(Handle) -> i32;
	nvgt_sound_stop(Handle) -> i32;
	nvgt_sound_seek(Handle, u64) -> i32;
	nvgt_sound_get_time(Handle, *mut u64, *mut u64) -> i32;
	nvgt_sound_get_playing(Handle, *mut i32) -> i32;
	nvgt_mixer_set_volume(Handle, f32) -> i32;
	nvgt_mixer_set_pan(Handle, f32) -> i32;
	nvgt_mixer_set_pitch(Handle, f32) -> i32;
	nvgt_mixer_set_position(Handle, f32, f32, f32) -> i32;
	nvgt_mixer_set_parent(Handle, Handle) -> i32;
	nvgt_speech_speak(Handle, Str, i32) -> i32;
	nvgt_speech_stop(Handle) -> i32;
	nvgt_speech_get_screen_reader(Handle, *mut RawValue) -> i32;
	nvgt_pack_open(Handle, Str, Str, *mut Handle) -> i32;
	nvgt_pack_create(Handle, Str, Str, *mut Handle) -> i32;
	nvgt_pack_add_file(Handle, Str, Str) -> i32;
	nvgt_pack_add_memory(Handle, Str, *const u8, usize) -> i32;
	nvgt_pack_read(Handle, Str, *mut RawValue) -> i32;
	nvgt_pack_close(Handle) -> i32;
}

/// Calls a function of the library and turns its result into a `Result`.
macro_rules! call {
	($name:ident($($argument:expr),* $(,)?)) => {
		$crate::sys::api().and_then(|api| $crate::error::check(api, unsafe { (api.$name)($($argument),*) }))
	};
}

static API: OnceLock<Api> = OnceLock::new();
static LOADING: Mutex<()> = Mutex::new(());

/// The library, which is loaded if this wasn't done yet. It can't be unloaded.
pub fn api() -> Result<&'static Api> {
	if let Some(api) = API.get() {
		return Ok(api);
	}
	let _lock = LOADING.lock().unwrap_or_else(|e| e.into_inner());
	if let Some(api) = API.get() {
		return Ok(api);
	}
	let library = open_default()?;
	Ok(API.get_or_init(|| library))
}
pub fn load(path: &Path) -> Result<()> {
	let _lock = LOADING.lock().unwrap_or_else(|e| e.into_inner());
	if API.get().is_some() {
		return Err(Error::new(Code::ALREADY_EXISTS, "the library was already loaded"));
	}
	let library = open(path)?;
	API.get_or_init(|| library);
	Ok(())
}
fn open_default() -> Result<Api> {
	if let Some(path) = std::env::var_os("NVGT_LIBRARY").filter(|p| !p.is_empty()) {
		return open(Path::new(&path));
	}
	let name = format!("{}nvgt{}", std::env::consts::DLL_PREFIX, std::env::consts::DLL_SUFFIX);
	let beside: Option<PathBuf> = std::env::current_exe().ok().and_then(|p| Some(p.parent()?.join(&name))).filter(|p| p.exists());
	match beside {
		Some(path) => open(&path),
		#[cfg(unix)]
		None => unsafe { prepare(dynamic::open(Path::new(&name)), &name) },
		#[cfg(not(unix))]
		None => Err(Error::new(Code::NOT_FOUND, format!("there is no {name} beside the program, and the environment variable NVGT_LIBRARY isn't set"))),
	}
}
fn open(path: &Path) -> Result<Api> {
	let name = path.display().to_string();
	let path = std::path::absolute(path).map_err(|e| Error::new(Code::INVALID_PATH, format!("{name}: {e}")))?;
	unsafe { prepare(dynamic::open(&path), &name) }
}
unsafe fn prepare(library: std::result::Result<*mut c_void, String>, name: &str) -> Result<Api> {
	let library = library.map_err(|e| Error::new(Code::NOT_FOUND, format!("unable to load {name}: {e}")))?;
	let version = std::mem::transmute::<*mut c_void, unsafe extern "C" fn() -> u32>(symbol(library, "nvgt_get_api_version\0")?)();
	if version >> 16 != API_VERSION >> 16 || version < API_VERSION {
		return Err(Error::new(Code::NOT_SUPPORTED, format!("version {}.{} of the interface of the NVGT library isn't supported", version >> 16, version & 0xffff)));
	}
	Api::find(library)
}
unsafe fn symbol(library: *mut c_void, name: &str) -> Result<*mut c_void> {
	let address = dynamic::symbol(library, name.as_ptr().cast());
	if address.is_null() {
		return Err(Error::new(Code::NOT_SUPPORTED, format!("the NVGT library has no function {}", name.trim_end_matches('\0'))));
	}
	Ok(address)
}

#[cfg(windows)]
mod dynamic {
	use std::ffi::{c_char, c_void};
	use std::os::windows::ffi::OsStrExt;
	use std::path::Path;

	#[link(name = "kernel32")]
	extern "system" {
		fn LoadLibraryExW(name: *const u16, file: *mut c_void, flags: u32) -> *mut c_void;
		fn GetProcAddress(library: *mut c_void, name: *const c_char) -> *mut c_void;
	}
	const LOAD_WITH_ALTERED_SEARCH_PATH: u32 = 8; // Finds what the library needs in its own folder.

	pub unsafe fn open(path: &Path) -> Result<*mut c_void, String> {
		let name: Vec<u16> = path.as_os_str().encode_wide().chain([0]).collect();
		let library = LoadLibraryExW(name.as_ptr(), std::ptr::null_mut(), LOAD_WITH_ALTERED_SEARCH_PATH);
		if library.is_null() {
			return Err(std::io::Error::last_os_error().to_string());
		}
		Ok(library)
	}
	pub unsafe fn symbol(library: *mut c_void, name: *const c_char) -> *mut c_void {
		GetProcAddress(library, name)
	}
}
#[cfg(unix)]
mod dynamic {
	use std::ffi::{c_char, c_int, c_void, CString};
	use std::os::unix::ffi::OsStrExt;
	use std::path::Path;

	#[cfg_attr(target_os = "linux", link(name = "dl"))]
	extern "C" {
		fn dlopen(name: *const c_char, flags: c_int) -> *mut c_void;
		fn dlsym(library: *mut c_void, name: *const c_char) -> *mut c_void;
		fn dlerror() -> *const c_char;
	}
	const RTLD_NOW: c_int = 2;

	pub unsafe fn open(path: &Path) -> Result<*mut c_void, String> {
		let name = CString::new(path.as_os_str().as_bytes()).map_err(|e| e.to_string())?;
		let library = dlopen(name.as_ptr(), RTLD_NOW);
		if library.is_null() {
			return Err(super::text(dlerror()));
		}
		Ok(library)
	}
	pub unsafe fn symbol(library: *mut c_void, name: *const c_char) -> *mut c_void {
		dlsym(library, name)
	}
}

pub unsafe fn text(text: Str) -> String {
	if text.is_null() {
		return String::new();
	}
	CStr::from_ptr(text).to_string_lossy().into_owned()
}
/// A string for C, which can't hold null characters.
pub fn c_string(text: &str) -> Result<CString> {
	CString::new(text).map_err(|_| Error::new(Code::INVALID_ARGUMENT, "the text must not contain a null character"))
}
pub fn c_path(path: &Path) -> Result<CString> {
	c_string(path.to_str().ok_or_else(|| Error::new(Code::INVALID_PATH, format!("{}: the path isn't valid Unicode", path.display())))?)
}
