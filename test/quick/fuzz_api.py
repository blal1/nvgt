"""Defensive robustness test of NVGT's scripting API (Windows only).

Reads the declarations written by nvgt --generate-predefined, generates small scripts which call the functions, constructors, methods and properties of chosen families with boundary values, and runs them in child processes. A script exception is a pass; an access violation, an abort or a hang is a bug, and gets reported with the statement which caused it.

usage: python fuzz_api.py family... [-s seed] [-n sequences per class] [-j jobs] [-o work directory] [--debugger] [--nvgt path]
Without a family, the available ones are listed. The families are an allow list: anything with an effect outside of the work directory (message boxes, visible windows, sound, speech, the clipboard, keys, programs, the network beyond the loopback interface, power) must stay out of them, see FAMILIES. As a second line of defence children run on a private desktop, in a job which limits their memory and which refuses them other processes and the clipboard.

NonVisual Gaming Toolkit (NVGT), copyright (C) 2022-2026 Sam Tupy. License: zlib (see license.md in the root of the NVGT distribution)
"""
import argparse, collections, concurrent.futures, ctypes, msvcrt, os, random, re, subprocess, sys
from ctypes import wintypes as w

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NVGT = os.path.join(ROOT, "release", "nvgt.exe")
CDB = r"C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe"
MEMORY_LIMIT = 900 << 20

# Child processes

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
u32 = ctypes.WinDLL("user32", use_last_error=True)
class STARTUPINFO(ctypes.Structure):
	_fields_ = [("cb", w.DWORD), ("r1", w.LPWSTR), ("lpDesktop", w.LPWSTR), ("lpTitle", w.LPWSTR), ("x", w.DWORD), ("y", w.DWORD), ("xs", w.DWORD), ("ys", w.DWORD), ("xc", w.DWORD), ("yc", w.DWORD), ("fill", w.DWORD), ("dwFlags", w.DWORD), ("wShowWindow", w.WORD), ("cb2", w.WORD), ("r2", ctypes.c_void_p), ("hStdInput", w.HANDLE), ("hStdOutput", w.HANDLE), ("hStdError", w.HANDLE)]
class PROCESS_INFORMATION(ctypes.Structure):
	_fields_ = [("hProcess", w.HANDLE), ("hThread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]
class BASIC_LIMITS(ctypes.Structure):
	_fields_ = [("t1", ctypes.c_int64), ("t2", ctypes.c_int64), ("LimitFlags", w.DWORD), ("minws", ctypes.c_size_t), ("maxws", ctypes.c_size_t), ("ActiveProcessLimit", w.DWORD), ("aff", ctypes.c_size_t), ("prio", w.DWORD), ("sched", w.DWORD)]
class EXTENDED_LIMITS(ctypes.Structure):
	_fields_ = [("basic", BASIC_LIMITS), ("io", ctypes.c_uint64 * 6), ("ProcessMemoryLimit", ctypes.c_size_t), ("JobMemoryLimit", ctypes.c_size_t), ("peak1", ctypes.c_size_t), ("peak2", ctypes.c_size_t)]
for f in ("CreateJobObjectW", "GetCurrentProcess"): getattr(k32, f).restype = w.HANDLE
u32.CreateDesktopW.restype = w.HANDLE
u32.CreateDesktopW.argtypes = [w.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p, w.DWORD, w.DWORD, ctypes.c_void_p]
k32.SetInformationJobObject.argtypes = [w.HANDLE, ctypes.c_int, ctypes.c_void_p, w.DWORD]
k32.AssignProcessToJobObject.argtypes = [w.HANDLE, w.HANDLE]
k32.TerminateJobObject.argtypes = [w.HANDLE, w.UINT]
k32.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
k32.GetExitCodeProcess.argtypes = [w.HANDLE, ctypes.POINTER(w.DWORD)]
k32.ResumeThread.argtypes = k32.CloseHandle.argtypes = [w.HANDLE]
k32.CreateProcessW.argtypes = [w.LPCWSTR, w.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, w.BOOL, w.DWORD, ctypes.c_void_p, w.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p]
DESKTOP = "nvgt_fuzz_%d" % os.getpid()

def run(args, cwd, log, timeout, processes=1):
	"""Returns the exit code of a program, or None if it had to be stopped."""
	job = k32.CreateJobObjectW(None, None)
	limits = EXTENDED_LIMITS()
	limits.basic.LimitFlags = 0x2000 | 0x100 | 0x8 | 0x400 # kill on close, process memory, active processes, no crash dialogs
	limits.basic.ActiveProcessLimit = processes
	limits.ProcessMemoryLimit = MEMORY_LIMIT
	if not k32.SetInformationJobObject(job, 9, ctypes.byref(limits), ctypes.sizeof(limits)): raise ctypes.WinError(ctypes.get_last_error())
	ui = w.DWORD(0xff & ~0x1) # Clipboard, system parameters, display settings, global atoms, desktops, exiting Windows
	if not k32.SetInformationJobObject(job, 4, ctypes.byref(ui), 4): raise ctypes.WinError(ctypes.get_last_error())
	with open(log, "wb") as out, open(os.devnull, "rb") as nul:
		so, si = (msvcrt.get_osfhandle(f.fileno()) for f in (out, nul))
		os.set_handle_inheritable(so, True); os.set_handle_inheritable(si, True)
		st = STARTUPINFO(); st.cb = ctypes.sizeof(st); st.lpDesktop = "WinSta0\\" + DESKTOP
		st.dwFlags = 0x100; st.hStdInput = si; st.hStdOutput = st.hStdError = so
		pi = PROCESS_INFORMATION()
		cmd = ctypes.create_unicode_buffer(subprocess.list2cmdline(args))
		if not k32.CreateProcessW(None, cmd, None, None, True, 0x4 | 0x08000000, None, cwd, ctypes.byref(st), ctypes.byref(pi)): raise ctypes.WinError(ctypes.get_last_error())
		if not k32.AssignProcessToJobObject(job, pi.hProcess):
			ctypes.WinDLL("kernel32").TerminateProcess(w.HANDLE(pi.hProcess), 1)
			raise ctypes.WinError(ctypes.get_last_error())
		k32.ResumeThread(pi.hThread)
		result = None
		if k32.WaitForSingleObject(pi.hProcess, int(timeout * 1000)) == 0:
			code = w.DWORD(); k32.GetExitCodeProcess(pi.hProcess, ctypes.byref(code)); result = code.value
		else:
			k32.TerminateJobObject(job, 1); k32.WaitForSingleObject(pi.hProcess, 5000)
		for h in (pi.hThread, pi.hProcess, job): k32.CloseHandle(h)
	return result

# Declarations

Function = collections.namedtuple("Function", "ret name params const")
Param = collections.namedtuple("Param", "type name default")
def split_params(text):
	parts, depth, quote, cur = [], 0, None, ""
	for c in text:
		if quote: quote = None if c == quote else quote
		elif c in "\"'": quote = c
		elif c in "(<[": depth += 1
		elif c in ")>]": depth -= 1
		if c == "," and depth == 0 and not quote: parts.append(cur); cur = ""
		else: cur += c
	return [p.strip() for p in parts + [cur] if p.strip()]
def parse_param(p):
	default = None
	if " = " in p: p, default = p.split(" = ", 1)
	m = re.match(r"^((?:const )?[\w:]+(?:<[^>]*>)?(?:::\w+)?(?:\[\]|@)*(?:const)?(?:&(?:in|out|inout)?)?|(?:const )?\?&(?:in|out)(?:\.\.\.)?)\s*(\w*)$", p)
	return Param(m.group(1), m.group(2), default) if m else Param(p, "", default)
def parse_function(line):
	m = re.match(r"^(.*?)([~\w]+)\((.*)\)( const)?;$", line)
	return Function(m.group(1).strip(), m.group(2), [parse_param(p) for p in split_params(m.group(3))], bool(m.group(4))) if m else None
class Api:
	def __init__(self, path):
		self.functions, self.classes, self.enums, self.properties = [], collections.OrderedDict(), {}, collections.OrderedDict()
		kind = name = ns = None
		for line in open(path, encoding="utf-8"):
			line = line.strip()
			m = re.match(r"^(class|enum|namespace) ([\w<>]+) \{$", line)
			if m:
				if m.group(1) == "namespace": ns = m.group(2); continue
				kind, name = m.groups()
				full = (ns + "::" if ns else "") + name
				if kind == "class": self.classes[full] = []; self.properties[full] = []
				else: self.enums[full] = []
			elif line == "}":
				if kind: kind = None
				else: ns = None
			elif kind == "enum": self.enums[full].append((full.rsplit("::", 1)[0] + "::" if "::" in full else "") + line.split(" ")[0])
			elif line.startswith("funcdef") or line.startswith("//") or not line: continue
			elif "(" in line:
				line = re.sub(r"^namespace (\w+) \{ (.*) \}$", r"\2", line)
				f = parse_function(line)
				if f: (self.classes[full] if kind else self.functions).append(f)
			elif kind == "class":
				m = re.match(r"^(const )?(\S+) (\w+);$", line)
				if m: self.properties[full].append(m.groups())
		self.values = set()
	def is_value(self, name): return name in self.values or "spec::" + name in self.values

# Values

PRELUDE = r'''
#pragma console
string BIG, sink_s; float NANF, INFF; double NAND, INFD; double sink_d; dictionary@ self_dict; array<any@> keep;
class obj { int x = 1; obj@ other; string s = "s"; int opCmp(const obj&in o) const { return x - o.x; } }
class thrower { thrower() {} int opCmp(const thrower&in o) const { throw("cmp"); return 0; } }
any SINK; funcdef int target(int a, const string&in b); target@ cb_target = @sink_target;
bool less_throw(const int&in a, const int&in b) { throw("less"); return true; }
bool less_true(const int&in a, const int&in b) { return true; }
void cb_args(dictionary@ args) { }
void cb_args_throw(dictionary@ args) { throw("callback"); }
uint cb_timer(string id, string data) { return 0; }
uint cb_timer_throw(string id, string data) { throw("callback"); return 1; }
void prepare() {
	BIG.resize(300000); for (uint i = 0; i < BIG.length(); i += 7) BIG[i] = "x";
	INFF = fp_from_IEEE(0x7f800000); NANF = fp_from_IEEE(0x7fc00000); INFD = INFF; NAND = NANF;
}
'''
INTS = {"int8": ("-128", "127"), "uint8": ("0", "255"), "int16": ("-32768", "32767"), "uint16": ("0", "65535"), "int": ("(-2147483647 - 1)", "2147483647"), "uint": ("0", "0xffffffff"), "int64": ("int64(0x8000000000000000)", "0x7fffffffffffffff"), "uint64": ("0", "0xffffffffffffffff")}
STRINGS = ['""', '"a"', '"abc\\n12, 3 \\0 def"', '"%s%n%d%%{}{"', '"\\xff\\xfe\\xc3"', 'BIG', '"-1"', '"\\0"']
PATHS = ['""', '"missing/none.txt"', '"in.txt"', '"tmp.dat"', '"\\0"', '"in.txt\\0x"', '"\\xff\\xfe"', '"<>|:*?"', 'BIG']
HOSTS = ['""', '"127.0.0.1"', '"::1"', '"127.0.0.1:99999"', '"\\0"']
PATH_NAMES = {"path", "file", "filename", "file_on_disk", "source", "destination", "directory", "pattern", "workdir"}
HOST_NAMES = {"host", "addr", "address", "host_and_port", "addr_in"}
OBJECTS = {
	"any": ["any()", "any(5)", "any(BIG)"],
	"dictionary": ["dictionary()", "filled_dictionary()"],
	"obj": ["obj()"],
	"json_object": ["cast<json_object@>(parse_json('{\"a\":[1,null,{\"b\":2.5}],\"\":\"x\"}'))", "json_object()"],
	"json_array": ["cast<json_array@>(parse_json('[1,null,\"x\",[2],{\"a\":true}]'))", "json_array()"],
	"var": ["var()", "var(5)", "var('x')", "var(-1.5)", "parse_json('{\"a\":[1]}')", "parse_json('[1,2]')", "parse_json('null')"],
	"datastream": ["datastream()", "datastream('abc\\n\\0\\xff 12')", "datastream(BIG)", "closed_stream()"],
	"file": ["file('in.txt', 'rb')", "file('tmp.dat', 'wb')", "file('in.txt', 'r+')", "file('missing/none.txt', 'r')", "file('tmp.dat', 'a', 'utf16')", "file()"],
	"script_function": ["script_get_module('nvgt_game').get_function_by_name('sink_target')", "script_get_module('nvgt_game').get_function_by_name('cb_args_throw')"],
	"script_module": ["script_get_module('nvgt_game')", "script_get_module('scratch', 2)"],
	"regexp": ["regexp('(a)|(b*)')", "regexp('')", "regexp('(')", "regexp('(a+)+$')"],
	"graphic": ["create_surface(4, 4, PIXELFORMAT_RGBA32)", "create_surface(1, 1, PIXELFORMAT_INDEX8)", "text_font('Arial', 12).render_text_solid('x', 1, 2, 3)"],
	"text_font": ["text_font('Arial', 12)", "text_font('missing', 12)"],
	"game_window": ["game_window('fuzz', 20, 20, WINDOW_FLAG_HIDDEN)"],
	"graphics_renderer": ["graphics_renderer()", "hidden_window().get_renderer()"],
	"graphics_texture": ["texture()"],
	"pack_file": ["pack_file()", "filled_pack()"],
	"library_function": ["library_function_of('uint GetTickCount()')"],
}
HELPERS = r'''
int sink_target(int a, const string&in b) { return a; }
datastream@ closed_stream() { datastream d("abc"); d.close(); return d; }
dictionary@ filled_dictionary() { dictionary d; d["a"] = 1; d["b"] = "x"; d[""] = 2.5; obj o; @d["o"] = @o; return d; }
'''
WINDOW_HELPERS = r'''
game_window@ hidden_window() { return game_window("fuzz", 20, 20, WINDOW_FLAG_HIDDEN); }
graphics_renderer@ RENDERER;
graphics_texture@ texture() { if (@RENDERER == null) @RENDERER = hidden_window().get_renderer(); return RENDERER.create_texture(create_surface(4, 4, PIXELFORMAT_RGBA32)); }
'''
PACK_HELPERS = 'pack_file@ filled_pack() { pack_file p; p.create("fuzz.pack"); p.add_memory("a", "abc"); p.add_memory("b", BIG); p.close(); p.open("fuzz.pack"); return p; }'
LEAK_HELPERS = r'''
uint64 leak_buffer = memory_allocate_units(1, 80);
library leak_library;
int64 private_bytes() {
	if (!leak_library.active) leak_library.load("kernel32.dll");
	leak_library.call("int K32GetProcessMemoryInfo(int64, void*, uint)", int64(-1), leak_buffer, uint(80));
	uint64 result; memory_reader m(leak_buffer + 72, 8); m >> result; return result;
}
funcdef void leak_case();
void repeat(leak_case@ f, int count) { for (int i = 0; i < count; i++) { try { f(); } catch { sink_s = get_exception_info(); } } garbage_collect(); }
void check_leak(int n, leak_case@ f) {
	repeat(f, 20); int64 a = private_bytes(); repeat(f, 100); int64 b = private_bytes(); // Caches may grow at first.
	if (b - a < 20000) return;
	repeat(f, 300); int64 c = private_bytes(); repeat(f, 300); int64 d = private_bytes();
	if (c - b > 20000 and d - c > 20000) println("LEAK @" + n + " " + (d - b) / 600);
}
'''
LIBRARY_HELPERS = 'library_function@ library_function_of(const string&in s) { library l; l.load("kernel32.dll"); return l.get(s); }'

# Families: class names, global functions (regular expressions which must match whole names), members left out. The members left out are mostly ones that can legitimately wait forever, end the process or work on raw addresses.
STREAMS = "datastream hex_decoder hex_encoder base32_decoder base32_encoder base64_decoder base64_encoder random_reader discarding_writer duplicating_reader duplicating_writer deflating_reader deflating_writer inflating_reader inflating_writer counting_reader counting_writer line_converting_reader line_converting_writer asset_encryptor asset_decryptor".split()
FAMILIES = {
	"strings": (["string"], r"format_\w+|parse_(int|float|double)|parseUInt|join|string_(distance|to_hex|base32_\w+|base64_\w+|recode)|hex_to_string|natural_number_sort|utf8\w+|character_to_ascii|ascii_to_character|number_to_words|\w+_to_bytes|bytes_to_\w+|round|tinyexpr|font_\w+|get_function_signature|fnmatch|random_character", {"get_address"}),
	"containers": (["any", "array<T>", "dictionary", "dictionaryValue", "grid<T>", "ref", "weakref<T>", "const_weakref<T>", "combination", "complex", "refstring"], None, set()),
	"json": (["var", "json_object", "json_array"], r"parse_json|deserialize", set()),
	"streams": (STREAMS, None, set()),
	"file": (["file"], r"file_(exists|copy|get_size|get_date_\w+|get_contents|put_contents|touch)|directory_exists|find_\w+|glob", set()),
	"math": ([], r"fp_\w+|fp\w+IEEE|close_to|absf?|fmod|remainder|remquo|fma|fmax|fmin|fdim|dmax|dmin|lerp|exp2?|expm1|log|logf|log10|log2|log1p|powf?|sqrtf?|cbrt|hypot|a?(sin|cos|tan)(f|h)?|atan2f?|erfc?|calculate_\w+|ceilf?|floorf?|trunc|nearbyint|rint|frexp|ldexp|modf|scalbn|ilogb|logb|nextafter|nexttoward|copysign|fpclassify|is_(finite|inf|nan|normal|negative|greater|greater_equal|less|less_equal|less_greater|unordered)|bit_width|count_\w+|popcount|round|random|random64|random_bool|datetime_\w+", set()),
	"compression": ([], r"string_(deflate|inflate|aes_\w+|hash_\w+)|crc32|adler32|HOTP|random_bytes", set()),
	"text": (["regexp", "spec::path", "spec::uri", "uuid", "name_value_collection", "internet_message_header"], r"regexp_\w+|uuid_\w+|url_(en|de)code|html_entities_decode|validate_email_address|parse_email_message|http_status_reason|http_credentials_\w+", set()),
	"time": (["timer_queue", "timer", "calendar", "datetime", "timespan", "timestamp"], r"datetime_\w+|parse_datetime|timestamp_from_UTC_time|get_(TIME|DATE)\w+", set()),
	"graphics": (["graphic", "text_font", "graphics_texture", "graphics_renderer"], r"load_(bmp|png|surface)|create_surface|get_font", {"present", "set_vsync"}),
	"window": (["game_window"], None, {"show", "raise", "maximize", "minimize", "restore", "set_fullscreen", "set_keyboard_grab", "set_mouse_grab", "set_mouse_relative_mode", "show_system_menu", "flash", "set_modal", "set_progress_state", "set_progress_value", "get_native_window"}),
	"scripting": (["script_function", "script_module"], r"script_(dump_engine_configuration|get_module)", {"set_bytecode"}),
	"library": (["library", "library_function"], None, set()),
	"sockets": (["spec::ip_address", "socket_address", "socket", "stream_socket"], None, {"connect", "connect_nonblocking", "bind"}),
	"http": (["http_request", "http_response", "http_credentials", "mail_message", "mail_recipient"], None, set()),
	"pack": (["pack_file"], None, set()),
	"keys": ([], r"get_key_(code|name)|set_key_name|key_(pressed|repeating|down|released|up)|mouse_(pressed|down|released|up)|get_(keyboard|mouse|touch_device)_(name|type)|query_touch_device", set()),
	"threads": (["thread_event", "atomic_int", "atomic_uint64", "atomic_bool", "atomic_double"], None, {"wait"}),
	"vectors": (["vector", "quaternion", "aabb", "plane", "physics_transform"], r"rotate|boxes_intersect|quaternion_\w+|clamp", set()),
}
TEMPLATES = {"array<T>": ["int", "string", "obj@", "array<int>@", "thrower"], "grid<T>": ["int", "string", "obj@"], "weakref<T>": ["obj"], "const_weakref<T>": ["obj"]}
ASSIGN = {"opAssign": "=", "opHndlAssign": "=", "opAddAssign": "+=", "opSubAssign": "-=", "opMulAssign": "*=", "opDivAssign": "/=", "opModAssign": "%="}

class Generator:
	def __init__(self, api, family, rng, sequences):
		self.api, self.rng, self.sequences = api, rng, sequences
		self.classes, self.pattern, self.skip = FAMILIES[family]
		self.family, self.cases = family, []
	def substitute(self, t, sub): return re.sub(r"\bT\b", sub, t) if sub else t
	def scalar(self, t):
		if t in INTS:
			lo, hi = INTS[t]; v = ["0", "1", "2", lo, hi, "100" if t in ("int8", "uint8") else "1000"]
			if not t.startswith("u"): v.append("-1")
			return v
		if t == "float": return ["0.0f", "1.5f", "-1.0f", "NANF", "INFF", "-INFF", "3e38f"]
		if t == "double": return ["0.0", "1.5", "-1.0", "NAND", "INFD", "-INFD", "1e300"]
		if t == "bool": return ["true", "false"]
		if t in self.api.enums or "spec::" + t in self.api.enums:
			t = t if t in self.api.enums else "spec::" + t
			names = self.api.enums[t]
			return [names[0], names[-1]] + ["%s(%s)" % (t, n) for n in ("-1", "9999", "2147483647")]
	def constructors(self, cls, sub, depth):
		concrete = self.substitute(cls, sub)
		if concrete in OBJECTS: return OBJECTS[concrete]
		if sub is None and "<" in cls: cls = re.sub(r"<.*>", "<T>", cls); sub = concrete[concrete.index("<") + 1:-1]
		bare = cls.split("::")[-1].split("<")[0]
		found = [f for f in self.api.classes.get(cls, []) if f.name == bare and not f.ret]
		out = []
		for f in found:
			params = f.params[1:] if "<" in cls else f.params
			if any(p.type.startswith("int&in") for p in f.params[:1]) and "<" not in cls: params = f.params
			if "uint64 address" in str(f): continue
			for i in range(1 if depth else 4 if params else 1):
				args = [self.value(p, sub, depth + 1, i > 0) for p in params if depth == 0 or p.default is None]
				if None not in [a[0] for a in args] and not any(a[1] for a in args): out.append("%s(%s)" % (concrete, ", ".join(a[0] for a in args)))
		return out
	def value(self, p, sub, depth=0, vary=True):
		"""Returns an expression and a list of declarations it needs."""
		t = self.substitute(p.type, sub)
		out = re.search(r"&(inout|out|)$", t)
		base = re.sub(r"^const |&(in|out|inout)?(\.\.\.)?$", "", t)
		if base == "?": 
			if out: 
				kind = self.rng.choice(["int", "string", "obj@", "dictionary@", "double", "array<int>@"]); n = "v%d" % self.rng.randrange(1 << 30)
				return ("@" if kind.endswith("@") else "") + n, ["%s %s;" % (kind, n)]
			return self.rng.choice(["5", "null", "'x'", "BIG", "1.5", "@obj()", "obj()", "dictionary()", "array<int>(3)", "true", "@cb_target"]), []
		vals = self.scalar(base)
		if vals is None and base == "string": vals = PATHS if p.name in PATH_NAMES else HOSTS if p.name in HOST_NAMES else STRINGS
		handle = base.endswith("@")
		if vals is None and base.endswith("callback@"):
			vals = {"timer_callback@": ["@cb_timer", "@cb_timer_throw", "null"]}.get(base, ["@cb_args", "@cb_args_throw", "null"])
		if vals is None:
			name = base.rstrip("@")
			m = re.match(r"^(.*)\[\]$", name)
			if m:
				inner = m.group(1); name = "array<%s>" % inner
				vals = [name + "()", name + "(1)", name + "(3)"]
			elif name.endswith("::less"): vals = ["@less_throw", "@less_true", "null"]
			elif name in ("int", "string"): vals = self.scalar(name) or STRINGS
			elif name.startswith("T") and len(name) == 1: return None, []
			else:
				if name not in self.api.classes and "spec::" + name in self.api.classes: name = "spec::" + name
				if depth > 2: vals = []
				else: vals = self.constructors(name, None, depth + 1)
			if handle: vals = list(vals) + ["null"]
			if not vals: return None, []
		v = self.rng.choice(vals) if vary else vals[0]
		if out:
			n = "v%d" % self.rng.randrange(1 << 30)
			return n, ["%s %s = %s;" % (base, n, v)] if not handle else ["%s %s = %s;" % (base, n, v)]
		return v, []
	def call(self, f, sub, target, own=None):
		args = [self.value(p, sub) for p in f.params]
		for i, p in enumerate(f.params): # An object is also a value to give to its own methods.
			if own and self.rng.random() < 0.3 and "out" not in p.type and re.sub(r"^const |&in$|@$|&inout$", "", self.substitute(p.type, sub)) in own: args[i] = ("o", [])
		if any(a[0] is None for a in args): return None
		a = [x[0] for x in args]; decls = " ".join(d for x in args for d in x[1])
		if target is None: expr = "%s(%s)" % (f.name, ", ".join(a))
		elif f.name == "get_opIndex": expr = "%s[%s]" % (target, ", ".join(a))
		elif f.name == "set_opIndex": return decls + "%s[%s] = %s;" % (target, a[0], a[1])
		elif f.name in ASSIGN: return decls + ("@" if f.name == "opHndlAssign" else "") + "%s %s %s;" % (target, ASSIGN[f.name], a[0])
		else: expr = "%s.%s(%s)" % (target, f.name, ", ".join(a))
		ret = re.sub(r"^const |&$", "", self.substitute(f.ret, sub))
		if ret in ("void", ""): return decls + expr + ";"
		if ret == "string": return decls + "sink_s = %s;" % expr
		if self.scalar(ret): return decls + "SINK.store(%s);" % expr
		return decls + "auto%s r%d = %s;" % ("" if self.api.is_value(ret) else "@", self.rng.randrange(1 << 30), expr)
	def add(self, body): self.cases.append(body)
	def functions(self, repeat):
		for f in self.api.functions:
			if not self.pattern or not re.fullmatch(self.pattern, f.name) or f.name in self.skip: continue
			for i in range(repeat if f.params else 1):
				c = self.call(f, None, None)
				if c: self.add([c])
	def members(self, repeat):
		steps_of, orphans = {}, []
		for cls in self.classes:
			for sub in TEMPLATES.get(cls, [None]):
				concrete = self.substitute(cls, sub)
				objects = self.constructors(cls, sub, 0) or []
				methods = [f for f in self.api.classes[cls] if f.ret and not f.name.startswith("~") and f.name not in self.skip and f.name not in ("opCast", "opImplCast", "opForBegin", "opForEnd", "opForNext", "opForValue0", "opForValue1")]
				value_type = cls in self.api.values
				declare = lambda: "%s%s o = %s;" % (concrete, "" if value_type else "@", self.rng.choice(objects))
				if not objects: print("no way to construct", concrete); continue
				for o in objects: self.add(["%s%s o = %s;" % (concrete, "" if value_type else "@", o)])
				steps = []
				for f in methods:
					for i in range(repeat):
						c = self.call(f, sub, "o", (concrete, concrete.replace("array<", "").replace(">", "[]"), cls.split("::")[-1], "?"))
						if not c: continue
						self.add([declare(), c]); steps.append(c)
						m = re.match(r"^(?:const )?([\w:]+)[@&]$", f.ret) # What a temporary object returns must survive it.
						if m and m.group(1) in self.api.classes and re.search(r"auto@? r\d+ = o\.", c): orphans.append((m.group(1), c.split("auto")[0] + "%s%s o = %s" % (m.group(1), "" if self.api.is_value(m.group(1)) else "@", c.split(" = ", c.count(" = "))[-1].replace("o.", self.rng.choice(objects) + ".", 1))))
				for const, t, name in self.api.properties[cls]:
					t = self.substitute(t, sub)
					steps.append("SINK.store(o.%s);" % name)
					for v in [] if const else self.scalar(t) or (STRINGS if t == "string" else []): steps.append("o.%s = %s;" % (name, v))
				for i in range(self.sequences if steps else 0): self.add([declare()] + [self.rng.choice(steps) for _ in range(self.rng.randint(3, 10))])
				if sub is None: steps_of[cls] = steps
		for cls, declaration in orphans:
			if steps_of.get(cls): self.add([declaration] + [self.rng.choice(steps_of[cls]) for _ in range(4)])
	def source(self, cases, prelude, leaks=False):
		lines = prelude.count("\n"); where, out = [], [prelude]
		for i, body in cases:
			text = "void t%d() { " % i
			body = ["{%s}" % b if not b.count(" o = ") else b for b in body]
			text += body[0] + " " + " ".join("try %s catch { sink_s = get_exception_info(); }" % b if b.startswith("{") else b for b in body[1:]) + " }\n"
			out.append(text); lines += 1; where.append((lines, i))
		blocks = [cases[i:i + 500] for i in range(0, len(cases), 500)] # The compiler limits the size of a function.
		for n, block in enumerate(blocks): out.append("void run%d(int first, int last) {\n%s}\n" % (n, "".join("if (first <= %d && last >= %d) { println(\"@%d\"); %s }\n" % (i, i, i, "check_leak(%d, t%d);" % (i, i) if leaks else "try { t%d(); } catch { sink_s = get_exception_info(); }" % i) for i, _ in block)))
		out.append("void main() {\nprepare(); int first = parse_int(ARGS[1]), last = parse_int(ARGS[2]);\n%sprintln(\"@end\");\n}\n" % "".join("run%d(first, last);\n" % n for n in range(len(blocks))))
		return "".join(out), dict(where)

def compile_errors(log): return [int(n) for n in re.findall(r"line: (\d+) \(\d+\)\s*ERROR", log)]

def fuzz(family, api, opts):
	rng = random.Random("%s %d" % (family, opts.seed))
	g = Generator(api, family, rng, opts.sequences)
	g.functions(opts.repeat); g.members(opts.repeat)
	work = os.path.join(opts.output, family); os.makedirs(work, exist_ok=True)
	open(os.path.join(work, "in.txt"), "w").write("hello\nworld\n")
	prelude = PRELUDE + HELPERS + (WINDOW_HELPERS if family in ("graphics", "window") else "") + (PACK_HELPERS if family == "pack" else "") + (LIBRARY_HELPERS if family == "library" else "") + (LEAK_HELPERS if opts.leaks else "") + "\n"
	cases, script, log = list(enumerate(g.cases)), os.path.join(work, "fuzz.nvgt"), os.path.join(work, "fuzz.log")
	total, dropped = len(cases), []
	for _ in range(40):
		text, where = g.source(cases, prelude, opts.leaks)
		open(script, "w", newline="\n").write(text)
		code = run([opts.nvgt, "-q", script, "--", "1", "0"], work, log, 60)
		output = open(log, errors="replace").read()
		if "@end" in output: break
		bad = {where[n] for n in compile_errors(output) if n in where}
		if not bad: print(family, "can't compile, exit code", code, "\n", output[-3000:]); return []
		dropped += [c for c in cases if c[0] in bad]; cases = [c for c in cases if c[0] not in bad]
	open(os.path.join(work, "dropped.txt"), "w").write("\n".join(" ".join(c[1]) for c in dropped))
	bugs, first, bodies = [], 0, dict(cases)
	while first < total:
		args = [opts.nvgt, "-q", script, "--", str(first), str(total)]
		if opts.debugger: args = [CDB, "-G", "-c", "sxi eh;g;.echo CRASH;.ecxr;kc 30;q"] + args
		code = run(args, work, log, opts.timeout * (4 if opts.debugger or opts.leaks else 1), 2 if opts.debugger else 1)
		output = open(log, errors="replace").read()
		for n, size in re.findall(r"^LEAK @(\d+) (\d+)", output, re.M): print("LEAK %s %s: %s bytes each time: %s" % (family, n, size, " ".join(bodies[int(n)])[:400]), flush=True)
		seen = [int(n) for n in re.findall(r"^@(\d+)", output, re.M)]
		if "@end" in output and code == 0 and "CRASH" not in output: break
		if not seen: print(family, "no output, exit code", code, output[-1000:]); break
		last = seen[-1]
		if code is None and len(seen) > 1: # Perhaps only slow as a whole: give the last statement its own time.
			first = last; continue
		bugs.append((last, code, " ".join(bodies[last]))); print("BUG %s %d %s: %s" % (family, last, "hang" if code is None else "end" if "@end" in output else hex(code), " ".join(bodies[last])[:600]), flush=True)
		if "CRASH" in output: print(output[output.index("CRASH"):][:1500])
		if "@end" in output: break
		first = last + 1
	print("%s: %d cases, %d dropped by the compiler, %d bugs" % (family, len(cases), len(dropped), len(bugs)), flush=True)
	return bugs

def main():
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("families", nargs="*"); parser.add_argument("-s", "--seed", type=int, default=1)
	parser.add_argument("-n", "--sequences", type=int, default=30); parser.add_argument("-r", "--repeat", type=int, default=6)
	parser.add_argument("-j", "--jobs", type=int, default=2); parser.add_argument("-t", "--timeout", type=float, default=15)
	parser.add_argument("-o", "--output", default=os.path.join(ROOT, "build", "scratch", "fuzz")); parser.add_argument("--debugger", action="store_true")
	parser.add_argument("--leaks", action="store_true", help="repeat each case and report the ones that keep using more memory")
	parser.add_argument("--nvgt", default=NVGT, help="another executable to test")
	opts = parser.parse_args()
	if not opts.families: print("families:", ", ".join(FAMILIES)); return
	opts.nvgt, opts.output = os.path.abspath(opts.nvgt), os.path.abspath(opts.output); os.makedirs(opts.output, exist_ok=True)
	k32.SetErrorMode(0x8003) # Inherited by children: no crash dialogs.
	desktop = u32.CreateDesktopW(DESKTOP, None, None, 0, 0x10000000, None)
	if not desktop: raise ctypes.WinError(ctypes.get_last_error())
	predefined = os.path.join(opts.output, "api.predefined"); open(os.path.join(opts.output, "empty.nvgt"), "w").write("#pragma console\nvoid main() {}\n")
	run([opts.nvgt, "--generate-predefined=" + predefined], opts.output, os.path.join(opts.output, "predefined.log"), 60)
	api = Api(predefined)
	plain = [c for c in api.classes if "<" not in c] # Value types are the ones which can't have a handle.
	open(os.path.join(opts.output, "values.nvgt"), "w").write("#pragma console\n" + "".join("%s@ v%d;\n" % (c, i) for i, c in enumerate(plain)) + "void main() {}\n")
	run([opts.nvgt, "-q", os.path.join(opts.output, "values.nvgt")], opts.output, os.path.join(opts.output, "values.log"), 60)
	api.values = {plain[n - 2] for n in compile_errors(open(os.path.join(opts.output, "values.log"), errors="replace").read())}
	with concurrent.futures.ThreadPoolExecutor(min(opts.jobs, 3)) as pool: results = list(pool.map(lambda f: fuzz(f, api, opts), opts.families))
	sys.exit(1 if any(results) else 0)
if __name__ == "__main__": main()
