use crate::sys::{self, RawValue};
use crate::{AudioEngine, Code, Error, Mixer, Object, Pack, Result, Sound, Variable};
use std::fmt;

/// A value that is passed to or received from a script. [`args!`](crate::args) and `into()` make one, and [`Value::to`] converts it back.
#[derive(Clone, Debug, Default, PartialEq)]
pub enum Value {
	/// Nothing, or a null handle.
	#[default]
	Null,
	Bool(bool),
	Int(i64),
	Uint(u64),
	Float(f64),
	String(String),
	/// A string that isn't valid UTF-8.
	Bytes(Vec<u8>),
	Object(Object),
}

/// Makes the arguments of a call: `script.call("add", args![2, 3])`.
#[macro_export]
macro_rules! args {
	($($x:expr),* $(,)?) => { &[$($crate::Value::from($x)),*] as &[$crate::Value] };
}

macro_rules! from {
	($($t:ty => |$x:ident| $value:expr;)*) => {
		$(impl From<$t> for Value {
			fn from($x: $t) -> Value { $value }
		})*
	};
}
from! {
	() => |_x| Value::Null;
	bool => |x| Value::Bool(x);
	i8 => |x| Value::Int(x.into());
	i16 => |x| Value::Int(x.into());
	i32 => |x| Value::Int(x.into());
	i64 => |x| Value::Int(x);
	u8 => |x| Value::Uint(x.into());
	u16 => |x| Value::Uint(x.into());
	u32 => |x| Value::Uint(x.into());
	u64 => |x| Value::Uint(x);
	f32 => |x| Value::Float(x.into());
	f64 => |x| Value::Float(x);
	&str => |x| Value::String(x.into());
	&String => |x| Value::String(x.clone());
	String => |x| Value::String(x);
	&[u8] => |x| Value::Bytes(x.into());
	Vec<u8> => |x| Value::Bytes(x);
	Object => |x| Value::Object(x);
	&Object => |x| Value::Object(x.clone());
	&AudioEngine => |x| Value::Object((**x).clone());
	&Mixer => |x| Value::Object((**x).clone());
	&Sound => |x| Value::Object((***x).clone());
	&Pack => |x| Value::Object((**x).clone());
	&Variable => |x| Value::Object((**x).clone());
	Variable => |x| Value::Object((*x).clone());
	&Value => |x| x.clone();
}
impl<T: Into<Value>> From<Option<T>> for Value {
	fn from(x: Option<T>) -> Value {
		x.map_or(Value::Null, Into::into)
	}
}

/// A type that [`Value::to`] can return.
pub trait FromValue: Sized {
	fn from_value(value: &Value) -> Result<Self>;
}
macro_rules! integers {
	($($t:ty)*) => {
		$(impl FromValue for $t {
			fn from_value(value: &Value) -> Result<$t> {
				match value {
					Value::Int(x) => <$t>::try_from(*x).map_err(|_| value.is_not(stringify!($t))),
					Value::Uint(x) => <$t>::try_from(*x).map_err(|_| value.is_not(stringify!($t))),
					_ => Err(value.is_not(stringify!($t))),
				}
			}
		})*
	};
}
integers!(i8 i16 i32 i64 u8 u16 u32 u64 usize);
impl FromValue for bool {
	fn from_value(value: &Value) -> Result<bool> {
		match value {
			Value::Bool(x) => Ok(*x),
			_ => Err(value.is_not("a boolean")),
		}
	}
}
impl FromValue for f64 {
	fn from_value(value: &Value) -> Result<f64> {
		match value {
			Value::Float(x) => Ok(*x),
			Value::Int(x) => Ok(*x as f64),
			Value::Uint(x) => Ok(*x as f64),
			_ => Err(value.is_not("a number")),
		}
	}
}
impl FromValue for f32 {
	fn from_value(value: &Value) -> Result<f32> {
		f64::from_value(value).map(|x| x as f32)
	}
}
impl FromValue for String {
	fn from_value(value: &Value) -> Result<String> {
		match value {
			Value::String(x) => Ok(x.clone()),
			Value::Bytes(x) => String::from_utf8(x.clone()).map_err(|_| value.is_not("valid UTF-8")),
			_ => Err(value.is_not("a string")),
		}
	}
}
/// The bytes of any string.
impl FromValue for Vec<u8> {
	fn from_value(value: &Value) -> Result<Vec<u8>> {
		value.bytes().map(Into::into).ok_or_else(|| value.is_not("a string"))
	}
}
impl FromValue for Object {
	fn from_value(value: &Value) -> Result<Object> {
		match value {
			Value::Object(x) => Ok(x.clone()),
			_ => Err(value.is_not("an object")),
		}
	}
}
impl<T: FromValue> FromValue for Option<T> {
	fn from_value(value: &Value) -> Result<Option<T>> {
		if value.is_null() { Ok(None) } else { T::from_value(value).map(Some) }
	}
}

impl fmt::Display for Value {
	fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
		match self {
			Value::Null => f.write_str("null"),
			Value::Bool(x) => x.fmt(f),
			Value::Int(x) => x.fmt(f),
			Value::Uint(x) => x.fmt(f),
			Value::Float(x) => x.fmt(f),
			Value::String(x) => x.fmt(f),
			Value::Bytes(x) => String::from_utf8_lossy(x).fmt(f),
			Value::Object(_) => f.write_str("an object"),
		}
	}
}

impl Value {
	pub fn is_null(&self) -> bool {
		*self == Value::Null
	}
	/// Converts the value, which fails with [`Code::INVALID_DATA`] if the type can't hold it: `let sum: i32 = value.to()?;`
	pub fn to<T: FromValue>(&self) -> Result<T> {
		T::from_value(self)
	}
	fn bytes(&self) -> Option<&[u8]> {
		match self {
			Value::String(x) => Some(x.as_bytes()),
			Value::Bytes(x) => Some(x),
			_ => None,
		}
	}
	fn is_not(&self, what: &str) -> Error {
		let kind = match self {
			Value::Null => "null",
			Value::Bool(_) => "a boolean",
			Value::Int(_) | Value::Uint(_) => "an integer",
			Value::Float(_) => "a floating point number",
			Value::String(_) | Value::Bytes(_) => "a string",
			Value::Object(_) => "an object",
		};
		Error::new(Code::INVALID_DATA, format!("{self} ({kind}) isn't {what}"))
	}

	/// The value for the library, which refers to the string of this one.
	pub(crate) fn raw(&self) -> RawValue {
		let (kind, bits) = match self {
			Value::Null => (sys::NULL, 0),
			Value::Bool(x) => (sys::BOOL, *x as u64),
			Value::Int(x) => (sys::INT, *x as u64),
			Value::Uint(x) => (sys::UINT, *x),
			Value::Float(x) => (sys::FLOAT, x.to_bits()),
			Value::String(_) | Value::Bytes(_) => {
				let bytes = self.bytes().unwrap_or_default();
				return RawValue { kind: sys::STRING, flags: 0, length: bytes.len() as u64, bits: bytes.as_ptr() as usize as u64 };
			}
			Value::Object(x) => (sys::OBJECT, x.id() as u64),
		};
		RawValue { kind, flags: 0, length: 0, bits }
	}
	/// Copies a value that stays the property of the library.
	pub(crate) unsafe fn read(raw: &RawValue) -> Result<Value> {
		Ok(match raw.kind {
			sys::NULL => Value::Null,
			sys::BOOL => Value::Bool(raw.bits != 0),
			sys::INT => Value::Int(raw.bits as i64),
			sys::UINT => Value::Uint(raw.bits),
			sys::FLOAT => Value::Float(f64::from_bits(raw.bits)),
			sys::STRING => {
				if raw.length == 0 {
					return Ok(Value::String(String::new()));
				}
				let bytes = std::slice::from_raw_parts(raw.bits as usize as *const u8, raw.length as usize).to_vec();
				String::from_utf8(bytes).map_or_else(|e| Value::Bytes(e.into_bytes()), Value::String)
			}
			sys::OBJECT => {
				let mut copy = RawValue::default();
				call!(nvgt_value_copy(&mut copy, raw))?;
				Value::Object(Object::new(copy.bits as usize))
			}
			_ => return Err(Error::new(Code::NOT_SUPPORTED, "the library returned a value of an unknown type")),
		})
	}
	/// Makes a copy that belongs to the library.
	pub(crate) fn give(&self) -> Result<RawValue> {
		let mut copy = RawValue::default();
		call!(nvgt_value_copy(&mut copy, &self.raw()))?;
		Ok(copy)
	}
}

/// Values that the library has filled, or may have. They are cleared at the end.
pub(crate) struct RawValues(pub Vec<RawValue>);

impl RawValues {
	pub fn one() -> RawValues {
		RawValues(vec![RawValue::default()])
	}
	/// The values must exist for as long as this is used.
	pub fn of(values: &[Value]) -> RawValues {
		RawValues(values.iter().map(Value::raw).collect())
	}
	pub fn pointer(&mut self) -> *mut RawValue {
		self.0.as_mut_ptr()
	}
	pub fn read(&self, index: usize) -> Result<Value> {
		unsafe { Value::read(&self.0[index]) }
	}
}
impl Drop for RawValues {
	fn drop(&mut self) {
		if let Ok(api) = sys::api() {
			for value in &mut self.0 {
				unsafe { (api.nvgt_value_clear)(value) }; // Does nothing to those that belong to us.
			}
		}
	}
}
