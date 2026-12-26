use crate::engine::{get, invoke, invoke_mut, set};
use crate::sys::{self, c_path, c_string, Handle};
use crate::value::RawValues;
use crate::{Code, Engine, Error, Result, Value};
use std::marker::PhantomData;
use std::ops::{BitOr, Deref};
use std::path::Path;
use std::ptr::null;
use std::sync::Arc;
use std::time::Duration;

/// A reference to an object of a script or of NVGT. A clone refers to the same object, which is released when the last one is dropped.
#[derive(Clone, Debug)]
pub struct Object {
	reference: Arc<Reference>,
	_not_send: PhantomData<*const ()>,
}
#[derive(Debug)]
struct Reference(Handle);

impl Drop for Reference {
	fn drop(&mut self) {
		let _ = call!(nvgt_object_release(self.0)); // Only fails if the engine is gone, and the object with it.
	}
}
/// Whether both are clones of the same reference. Use `is` in a script to compare objects.
impl PartialEq for Object {
	fn eq(&self, other: &Object) -> bool {
		self.id() == other.id()
	}
}

impl Object {
	pub(crate) fn new(id: Handle) -> Object {
		Object { reference: Arc::new(Reference(id)), _not_send: PhantomData }
	}
	pub(crate) fn id(&self) -> Handle {
		self.reference.0
	}
	/// Calls a method.
	pub fn call(&self, method: &str, arguments: &[Value]) -> Result<Value> {
		invoke(sys::api()?.nvgt_object_call, self.id(), method, arguments).map(|r| r.0)
	}
	/// The same, but stores the new values of &out and &inout parameters in the arguments.
	pub fn call_mut(&self, method: &str, arguments: &mut [Value]) -> Result<Value> {
		invoke_mut(sys::api()?.nvgt_object_call, self.id(), method, arguments)
	}
	/// A property.
	pub fn get(&self, property: &str) -> Result<Value> {
		get(sys::api()?.nvgt_object_get, self.id(), property)
	}
	pub fn set(&self, property: &str, value: impl Into<Value>) -> Result<()> {
		set(sys::api()?.nvgt_object_set, self.id(), property, &value.into())
	}
	/// The name of the class.
	pub fn class(&self) -> Result<String> {
		let mut name = RawValues::one();
		call!(nvgt_object_get_type(self.id(), name.pointer()))?;
		name.read(0)?.to()
	}
}

/// How an audio engine works. Combine several with `|`.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct AudioFlags(pub u32);

impl AudioFlags {
	pub const DURATIONS_IN_FRAMES: AudioFlags = AudioFlags(1);
	pub const NO_AUTO_START: AudioFlags = AudioFlags(2);
	/// Plays nothing by itself, the program fetches the output with [`AudioEngine::read`].
	pub const NO_DEVICE: AudioFlags = AudioFlags(4);
	pub const NO_CLIP: AudioFlags = AudioFlags(8);
	/// Volumes in decibels, pan and pitch in percent.
	pub const PERCENTAGE_ATTRIBUTES: AudioFlags = AudioFlags(16);
}
impl BitOr for AudioFlags {
	type Output = AudioFlags;
	fn bitor(self, other: AudioFlags) -> AudioFlags {
		AudioFlags(self.0 | other.0)
	}
}

/// x, y and z.
pub type Vector = [f32; 3];

macro_rules! class {
	($(#[$documentation:meta])* $name:ident: $base:ident) => {
		$(#[$documentation])*
		#[derive(Clone, Debug, PartialEq)]
		pub struct $name($base);
		impl Deref for $name {
			type Target = $base;
			fn deref(&self) -> &$base {
				&self.0
			}
		}
		/// For an object that a script has returned. If it's of another class, the methods fail.
		impl From<Object> for $name {
			fn from(object: Object) -> $name {
				$name(object.into())
			}
		}
	};
}
class! {
	/// An object of the class audio_engine.
	AudioEngine: Object
}
class! {
	/// An object of the class mixer.
	Mixer: Object
}
class! {
	/// An object of the class sound. The methods of [`Mixer`] only work while something is loaded.
	Sound: Mixer
}
class! {
	/// An object of the class pack_file.
	Pack: Object
}

class! {
	/// What a function must return that is declared to return a reference, such as int&. Scripts can read and change it.
	///
	/// Create it once and return it as often as needed. The type can be that of a number or a boolean, an enumeration, "string", a value type such as "vector", or a handle such as "sound@". The methods of [`Object`] don't work with it.
	Variable: Object
}

impl Variable {
	/// [`Value::Null`] is the default value of the type.
	pub fn new(engine: &Engine, class: &str, value: impl Into<Value>) -> Result<Variable> {
		let (class, value) = (c_string(class)?, value.into());
		let mut id = 0;
		call!(nvgt_variable_create(engine.id(), class.as_ptr(), &value.raw(), &mut id))?;
		Ok(Object::new(id).into())
	}
	pub fn value(&self) -> Result<Value> {
		let mut value = RawValues::one();
		call!(nvgt_variable_get(self.id(), value.pointer()))?;
		value.read(0)
	}
	pub fn set_value(&self, value: impl Into<Value>) -> Result<()> {
		let value = value.into();
		call!(nvgt_variable_set(self.id(), &value.raw()))
	}
}

impl AudioEngine {
	/// 0 chooses the default rate or number of channels.
	pub fn new(engine: &Engine, flags: AudioFlags, sample_rate: u32, channels: u32) -> Result<AudioEngine> {
		let mut id = 0;
		call!(nvgt_audio_create(engine.id(), flags.0, small(sample_rate)?, small(channels)?, &mut id))?;
		Ok(Object::new(id).into())
	}
	/// Makes sounds of scripts use this audio engine from now on.
	pub fn set_default(&self) -> Result<()> {
		call!(nvgt_audio_set_default(self.id()))
	}
	/// Fetches the output of an engine without a device as interleaved samples. The length must be a multiple of the number of channels. Returns the number of frames.
	pub fn read(&self, samples: &mut [f32]) -> Result<usize> {
		let channels: usize = self.get("channels")?.to()?;
		if channels == 0 || samples.is_empty() || samples.len() % channels != 0 {
			return Err(Error::new(Code::INVALID_ARGUMENT, format!("the length must be a multiple of {channels}")));
		}
		let mut frames = 0;
		call!(nvgt_audio_read(self.id(), samples.as_mut_ptr(), (samples.len() / channels) as u64, &mut frames))?;
		Ok(frames as usize)
	}
	/// `None` keeps the current value. The index is 0 if there is only one listener.
	pub fn set_listener(&self, index: u32, position: Option<Vector>, direction: Option<Vector>, world_up: Option<Vector>) -> Result<()> {
		fn pointer(vector: &Option<Vector>) -> *const f32 {
			vector.as_ref().map_or(null(), |v| v.as_ptr())
		}
		call!(nvgt_audio_set_listener(self.id(), index, pointer(&position), pointer(&direction), pointer(&world_up)))
	}
}
fn small(number: u32) -> Result<i32> {
	i32::try_from(number).map_err(|_| Error::new(Code::INVALID_ARGUMENT, format!("{number} is too large")))
}
fn audio_id(audio: Option<&AudioEngine>) -> Handle {
	audio.map_or(0, |a| a.id())
}

impl Mixer {
	/// Without an audio engine, the default one is used.
	pub fn new(engine: &Engine, audio: Option<&AudioEngine>) -> Result<Mixer> {
		let mut id = 0;
		call!(nvgt_mixer_create(engine.id(), audio_id(audio), &mut id))?;
		Ok(Object::new(id).into())
	}
	pub fn set_volume(&self, volume: f32) -> Result<()> {
		call!(nvgt_mixer_set_volume(self.id(), volume))
	}
	pub fn set_pan(&self, pan: f32) -> Result<()> {
		call!(nvgt_mixer_set_pan(self.id(), pan))
	}
	pub fn set_pitch(&self, pitch: f32) -> Result<()> {
		call!(nvgt_mixer_set_pitch(self.id(), pitch))
	}
	/// Also enables spatialization.
	pub fn set_position(&self, x: f32, y: f32, z: f32) -> Result<()> {
		call!(nvgt_mixer_set_position(self.id(), x, y, z))
	}
	/// The parent must not be a sound.
	pub fn set_parent(&self, parent: Option<&Mixer>) -> Result<()> {
		call!(nvgt_mixer_set_parent(self.id(), parent.map_or(0, |p| p.id())))
	}
}

mod sealed {
	pub trait Format: Copy {
		const FORMAT: i32;
	}
	impl Format for u8 {
		const FORMAT: i32 = 1;
	}
	impl Format for i16 {
		const FORMAT: i32 = 2;
	}
	impl Format for i32 {
		const FORMAT: i32 = 4;
	}
	impl Format for f32 {
		const FORMAT: i32 = 5;
	}
}
/// The types that samples can have: `u8`, `i16`, `i32` and `f32`.
pub trait Sample: sealed::Format {}
impl<T: sealed::Format> Sample for T {}

impl Sound {
	/// Without an audio engine, the default one is used.
	pub fn new(engine: &Engine, audio: Option<&AudioEngine>) -> Result<Sound> {
		let mut id = 0;
		call!(nvgt_sound_create(engine.id(), audio_id(audio), &mut id))?;
		Ok(Object::new(id).into())
	}
	/// Loads a file from the disk.
	pub fn load(&self, path: impl AsRef<Path>) -> Result<()> {
		let path = c_path(path.as_ref())?;
		call!(nvgt_sound_load(self.id(), path.as_ptr(), 0))
	}
	pub fn load_from_pack(&self, pack: &Pack, name: &str) -> Result<()> {
		let name = c_string(name)?;
		call!(nvgt_sound_load(self.id(), name.as_ptr(), pack.id()))
	}
	/// Reads a file from the disk while it plays.
	pub fn stream(&self, path: impl AsRef<Path>) -> Result<()> {
		let path = c_path(path.as_ref())?;
		call!(nvgt_sound_stream(self.id(), path.as_ptr(), 0))
	}
	pub fn stream_from_pack(&self, pack: &Pack, name: &str) -> Result<()> {
		let name = c_string(name)?;
		call!(nvgt_sound_stream(self.id(), name.as_ptr(), pack.id()))
	}
	/// Loads the content of a file in any supported format.
	pub fn load_memory(&self, data: &[u8]) -> Result<()> {
		call!(nvgt_sound_load_memory(self.id(), data.as_ptr(), data.len()))
	}
	/// Loads interleaved samples.
	pub fn load_pcm<T: Sample>(&self, samples: &[T], sample_rate: u32, channels: u32) -> Result<()> {
		call!(nvgt_sound_load_pcm(self.id(), samples.as_ptr().cast(), std::mem::size_of_val(samples), T::FORMAT, small(sample_rate)?, small(channels)?))
	}
	pub fn play(&self) -> Result<()> {
		call!(nvgt_sound_play(self.id(), 0))
	}
	pub fn play_looped(&self) -> Result<()> {
		call!(nvgt_sound_play(self.id(), 1))
	}
	pub fn pause(&self) -> Result<()> {
		call!(nvgt_sound_pause(self.id()))
	}
	pub fn stop(&self) -> Result<()> {
		call!(nvgt_sound_stop(self.id()))
	}
	pub fn seek(&self, position: Duration) -> Result<()> {
		call!(nvgt_sound_seek(self.id(), position.as_millis().try_into().unwrap_or(u64::MAX)))
	}
	pub fn position(&self) -> Result<Duration> {
		self.time().map(|t| t.0)
	}
	pub fn length(&self) -> Result<Duration> {
		self.time().map(|t| t.1)
	}
	fn time(&self) -> Result<(Duration, Duration)> {
		let (mut position, mut length) = (0, 0);
		call!(nvgt_sound_get_time(self.id(), &mut position, &mut length))?;
		Ok((Duration::from_millis(position), Duration::from_millis(length)))
	}
	pub fn playing(&self) -> Result<bool> {
		let mut playing = 0;
		call!(nvgt_sound_get_playing(self.id(), &mut playing))?;
		Ok(playing != 0)
	}
}

impl Pack {
	pub fn open(engine: &Engine, path: impl AsRef<Path>, key: Option<&str>) -> Result<Pack> {
		let (path, key) = (c_path(path.as_ref())?, key.map(c_string).transpose()?);
		let mut id = 0;
		call!(nvgt_pack_open(engine.id(), path.as_ptr(), key.as_ref().map_or(null(), |k| k.as_ptr()), &mut id))?;
		Ok(Object::new(id).into())
	}
	/// Replaces an existing file. The pack is complete after [`Pack::close`].
	pub fn create(engine: &Engine, path: impl AsRef<Path>, key: Option<&str>) -> Result<Pack> {
		let (path, key) = (c_path(path.as_ref())?, key.map(c_string).transpose()?);
		let mut id = 0;
		call!(nvgt_pack_create(engine.id(), path.as_ptr(), key.as_ref().map_or(null(), |k| k.as_ptr()), &mut id))?;
		Ok(Object::new(id).into())
	}
	pub fn add_file(&self, path: impl AsRef<Path>, name: &str) -> Result<()> {
		let (path, name) = (c_path(path.as_ref())?, c_string(name)?);
		call!(nvgt_pack_add_file(self.id(), path.as_ptr(), name.as_ptr()))
	}
	pub fn add(&self, name: &str, data: &[u8]) -> Result<()> {
		let name = c_string(name)?;
		call!(nvgt_pack_add_memory(self.id(), name.as_ptr(), data.as_ptr(), data.len()))
	}
	/// The content of a file.
	pub fn read(&self, name: &str) -> Result<Vec<u8>> {
		let name = c_string(name)?;
		let mut data = RawValues::one();
		call!(nvgt_pack_read(self.id(), name.as_ptr(), data.pointer()))?;
		data.read(0)?.to()
	}
	/// Finishes and closes the file. Dropping the pack alone doesn't tell about errors.
	pub fn close(&self) -> Result<()> {
		call!(nvgt_pack_close(self.id()))
	}
}
