"""Uses NVGT from Python through ctypes: a script calls a function of this program and is called by it, then a tone is generated and measured.
usage: python embed.py path_to_the_library, such as release/nvgt.dll, release/libnvgt.so or release/libnvgt.dylib
Nothing is heard, because the output of the audio engine is only fetched. Create it without NO_DEVICE to play sounds normally.
"""
import array
import ctypes as c
import math
import os
import sys

NULL, BOOL, INT, UINT, FLOAT, STRING, OBJECT = range(7)
OWNED = 1
NO_DEVICE = 4
PCM_FLOAT32 = 5


class Data(c.Union):
	_fields_ = [("boolean", c.c_uint64), ("integer", c.c_int64), ("uinteger", c.c_uint64), ("number", c.c_double), ("string", c.c_void_p), ("object", c.c_void_p)]


class Value(c.Structure):
	_fields_ = [("type", c.c_uint32), ("flags", c.c_uint32), ("length", c.c_uint64), ("data", Data)]


Log = c.CFUNCTYPE(None, c.c_void_p, c.c_int32, c.c_char_p)
Callback = c.CFUNCTYPE(c.c_int32, c.c_void_p, c.POINTER(Value), c.c_size_t, c.POINTER(Value))


class Options(c.Structure):
	_fields_ = [("struct_size", c.c_uint32), ("flags", c.c_uint32), ("log_callback", Log), ("log_user_data", c.c_void_p)]


class NVGTError(Exception):
	def __init__(self, code, text):
		super().__init__(text)
		self.code = code


class Object:
	"""An object of a script or of NVGT, such as a sound."""

	def __init__(self, nvgt, handle):
		self.nvgt, self.handle = nvgt, handle

	def __del__(self):
		self.nvgt.lib.nvgt_object_release(c.c_void_p(self.handle))  # Only returns an error if the engine is gone.

	def call(self, method, *args):
		return self.nvgt.invoke(self.nvgt.lib.nvgt_object_call, self.handle, method, args)

	def __getitem__(self, name):
		value = Value()
		self.nvgt.check(self.nvgt.lib.nvgt_object_get(c.c_void_p(self.handle), name.encode(), c.byref(value)))
		return self.nvgt.take(value)

	def __setitem__(self, name, x):
		value, keep = self.nvgt.pack(x)
		self.nvgt.check(self.nvgt.lib.nvgt_object_set(c.c_void_p(self.handle), name.encode(), c.byref(value)))


class Variable(Object):
	"""What a registered function that returns a reference, such as int&, must return. Keep it for as long as the function is used."""

	@property
	def value(self):
		value = Value()
		self.nvgt.check(self.nvgt.lib.nvgt_variable_get(c.c_void_p(self.handle), c.byref(value)))
		return self.nvgt.take(value)

	@value.setter
	def value(self, x):
		value, keep = self.nvgt.pack(x)
		self.nvgt.check(self.nvgt.lib.nvgt_variable_set(c.c_void_p(self.handle), c.byref(value)))


class Script:
	def __init__(self, nvgt, handle):
		self.nvgt, self.handle = nvgt, handle

	def call(self, function, *args):
		return self.nvgt.invoke(self.nvgt.lib.nvgt_script_call, self.handle, function, args)

	def execute(self, code, return_type=None):
		value = Value()
		self.nvgt.check(self.nvgt.lib.nvgt_script_execute(c.c_void_p(self.handle), code.encode(), return_type and return_type.encode(), c.byref(value)))
		return self.nvgt.take(value)

	def run(self, *args):
		code = c.c_int32()
		self.nvgt.check(self.nvgt.lib.nvgt_script_run(c.c_void_p(self.handle), (c.c_char_p * len(args))(*[a.encode() for a in args]), c.c_size_t(len(args)), c.byref(code)))
		return code.value

	def start(self, *args):
		"""Calls app_init(). This and the next function return None while the script continues, otherwise its exit code."""
		return self.control(self.nvgt.lib.nvgt_script_start, (c.c_char_p * len(args))(*[a.encode() for a in args]), c.c_size_t(len(args)))

	def iterate(self):
		"""Processes events and calls app_iterate() once. Call this in the main loop of the program."""
		return self.control(self.nvgt.lib.nvgt_script_iterate)

	def control(self, function, *args):
		running, code = c.c_int32(), c.c_int32()
		self.nvgt.check(function(c.c_void_p(self.handle), *args, c.byref(running), c.byref(code)))
		return None if running.value else code.value

	def stop(self):
		code = c.c_int32()
		self.nvgt.check(self.nvgt.lib.nvgt_script_stop(c.c_void_p(self.handle), c.byref(code)))
		return code.value

	def __eq__(self, other):
		return isinstance(other, Script) and self.handle == other.handle

	def __hash__(self):
		return hash(self.handle)

	def release(self):
		self.nvgt.check(self.nvgt.lib.nvgt_script_release(c.c_void_p(self.handle)))

	def __getitem__(self, name):
		value = Value()
		self.nvgt.check(self.nvgt.lib.nvgt_script_get_global(c.c_void_p(self.handle), name.encode(), c.byref(value)))
		return self.nvgt.take(value)

	def __setitem__(self, name, x):
		value, keep = self.nvgt.pack(x)
		self.nvgt.check(self.nvgt.lib.nvgt_script_set_global(c.c_void_p(self.handle), name.encode(), c.byref(value)))


class NVGT:
	"""The engine. Strings are str in both directions, or bytes if they aren't valid UTF-8."""

	def __init__(self, library, log=print):
		self.lib = c.CDLL(os.path.abspath(library))
		self.lib.nvgt_get_version.restype = self.lib.nvgt_get_last_error_text.restype = c.c_char_p
		self.lib.nvgt_get_api_version.restype = c.c_uint32
		if self.lib.nvgt_get_api_version() >> 16 != 1:
			raise RuntimeError("this version of the library isn't supported")
		self.callbacks = [Log(lambda user, level, text: log(text.decode(errors="replace")))]  # ctypes doesn't keep them alive.
		options = Options(c.sizeof(Options), 0, self.callbacks[0], None)
		self.engine = c.c_void_p()
		self.check(self.lib.nvgt_engine_create(c.byref(options), c.byref(self.engine)))

	def close(self):
		self.check(self.lib.nvgt_engine_destroy(self.engine))

	def check(self, result):
		if result:
			raise NVGTError(result, self.lib.nvgt_get_last_error_text().decode(errors="replace"))

	def pack(self, x):
		"""Returns a value, and something that must exist for as long as it is used."""
		value = Value()
		if x is None:
			return value, None
		if isinstance(x, bool):
			value.type, value.data.boolean = BOOL, x
		elif isinstance(x, int):
			if x > 0x7fffffffffffffff:
				value.type, value.data.uinteger = UINT, x
			else:
				value.type, value.data.integer = INT, x
		elif isinstance(x, float):
			value.type, value.data.number = FLOAT, x
		elif isinstance(x, (str, bytes)):
			raw = x.encode() if isinstance(x, str) else x
			keep = c.create_string_buffer(raw, len(raw) + 1)
			value.type, value.length, value.data.string = STRING, len(raw), c.addressof(keep)
			return value, keep
		elif isinstance(x, Object):
			value.type, value.data.object = OBJECT, x.handle
		else:
			raise TypeError(type(x))
		return value, x

	def unpack(self, value):
		if value.type == STRING:
			raw = c.string_at(value.data.string, value.length)
			try:
				return raw.decode()
			except UnicodeDecodeError:
				return raw
		if value.type == OBJECT:
			copy = Value()
			self.check(self.lib.nvgt_value_copy(c.byref(copy), c.byref(value)))
			return Object(self, copy.data.object)
		return {NULL: None, BOOL: bool(value.data.boolean), INT: value.data.integer, UINT: value.data.uinteger, FLOAT: value.data.number}[value.type]

	def take(self, value):
		try:
			return self.unpack(value)
		finally:
			self.lib.nvgt_value_clear(c.byref(value))

	def invoke(self, function, handle, name, args):
		packed = [self.pack(x) for x in args]
		values = (Value * len(args))(*[p[0] for p in packed])
		result = Value()
		try:
			self.check(function(c.c_void_p(handle), name.encode(), values, c.c_size_t(len(args)), c.byref(result)))
			return self.take(result)
		finally:
			for value in values:  # Only releases new values of &out parameters.
				self.lib.nvgt_value_clear(c.byref(value))

	def call(self, function, *args):
		"""Calls a function that is built into NVGT."""
		return self.invoke(self.lib.nvgt_engine_call, self.engine.value, function, args)

	def register(self, declaration, function):
		def callback(user, arguments, count, result):
			try:
				value, keep = self.pack(function(*[self.unpack(arguments[i]) for i in range(count)]))
				self.check(self.lib.nvgt_value_copy(result, c.byref(value)))
				return 0
			except Exception as e:
				self.lib.nvgt_set_error(1, str(e).encode())
				return 1
		self.callbacks.append(Callback(callback))
		self.check(self.lib.nvgt_engine_register_function(self.engine, declaration.encode(), self.callbacks[-1], None))

	def limit(self, *rules):
		"""Limits what scripts that are loaded afterwards can use: limit("*", "-group:filesystem"). Without any rule, they can only use the language itself. limit(None) removes the limits."""
		self.check(self.lib.nvgt_engine_set_script_permissions(self.engine, None if rules == (None,) else (c.c_char_p * (len(rules) + 1))(*[r.encode() for r in rules]), c.c_size_t(0 if rules == (None,) else len(rules))))

	def calling_script(self):
		"""Only for a registered function that is being called: the script that has called it. Compare it with those that you have loaded. Raises an exception if none did so directly."""
		script = c.c_void_p()
		self.check(self.lib.nvgt_get_calling_script(c.byref(script)))
		return Script(self, script.value)

	def variable(self, type, x=None):
		handle, (value, keep) = c.c_void_p(), self.pack(x)
		self.check(self.lib.nvgt_variable_create(self.engine, type.encode(), c.byref(value), c.byref(handle)))
		return Variable(self, handle.value)

	def load(self, path):
		script = c.c_void_p()
		self.check(self.lib.nvgt_script_load_file(self.engine, path.encode(), c.byref(script)))
		return Script(self, script.value)

	def compile(self, code, name="script"):
		script, raw = c.c_void_p(), code.encode()
		self.check(self.lib.nvgt_script_load_string(self.engine, name.encode(), raw, c.c_size_t(len(raw)), c.byref(script)))
		return Script(self, script.value)

	def create(self, type, *args, script=None):
		packed = [self.pack(x) for x in args]
		values = (Value * len(args))(*[p[0] for p in packed])
		handle = c.c_void_p()
		self.check(self.lib.nvgt_object_create(self.engine, c.c_void_p(script and script.handle), type.encode(), values, c.c_size_t(len(args)), c.byref(handle)))
		return Object(self, handle.value)


def main(library):
	nvgt = NVGT(library)
	print("NVGT", nvgt.lib.nvgt_get_version().decode())

	# A script
	nvgt.register("int roll(int sides)", lambda sides: sides // 2 + 1)
	script = nvgt.compile("""
		int health = 10;
		string attack(const string&in name) {
			int damage = roll(6);
			health -= damage;
			return name + " does " + damage + " damage";
		}
	""")
	print(script.call("attack", "The dragon"))
	print(script["health"], "health left")

	# Audio
	audio = nvgt.create("audio_engine", NO_DEVICE, 44100, 2)
	sound = audio.call("sound")
	tone = array.array("f", [math.sin(i * 440 * 2 * math.pi / 44100) * 0.5 for i in range(44100)])
	samples = tone.tobytes()
	nvgt.check(nvgt.lib.nvgt_sound_load_pcm(c.c_void_p(sound.handle), samples, c.c_size_t(len(samples)), PCM_FLOAT32, 44100, 1))
	sound.call("play_looped")
	block = (c.c_float * (8820 * 2))()
	for x in (-5.0, 0.0, 5.0):
		sound["spatialization_enabled"] = True
		sound.call("set_position_3d", x, 1.0, 0.0)
		nvgt.check(nvgt.lib.nvgt_audio_read(c.c_void_p(audio.handle), block, c.c_uint64(8820), None))
		print("x = %d: left %.3f, right %.3f" % (x, sum(map(abs, block[::2])) / 8820, sum(map(abs, block[1::2])) / 8820))

	nvgt.close()  # This also releases the script and the sounds.


if __name__ == "__main__":
	main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "release", {"win32": "nvgt.dll", "darwin": "libnvgt.dylib"}.get(sys.platform, "libnvgt.so")))
