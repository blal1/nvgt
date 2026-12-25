"""Tests the library through ctypes with the classes of the example, without any sound or window. usage: python test.py path_to_the_library
AI-generated.
"""
import ctypes as c
import gc
import os
import subprocess
import sys
import tempfile
import threading
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "example"))
from embed import NVGT, NVGTError, Object, NO_DEVICE  # noqa: E402

LIBRARY = os.path.abspath(sys.argv.pop(1))
UNICODE = "d\u00e9j\u00e0 vu \u65e5\u672c\u8a9e \U0001f600"


def private_memory():
	if sys.platform == "win32":
		class Counters(c.Structure):
			_fields_ = [("cb", c.c_uint32), ("PageFaultCount", c.c_uint32)] + [(n, c.c_size_t) for n in ("PeakWorkingSetSize", "WorkingSetSize", "QuotaPeakPagedPoolUsage", "QuotaPagedPoolUsage", "QuotaPeakNonPagedPoolUsage", "QuotaNonPagedPoolUsage", "PagefileUsage", "PeakPagefileUsage", "PrivateUsage")]
		counters = Counters(c.sizeof(Counters))
		c.windll.kernel32.GetCurrentProcess.restype = c.c_void_p
		c.windll.psapi.GetProcessMemoryInfo(c.c_void_p(c.windll.kernel32.GetCurrentProcess()), c.byref(counters), counters.cb)
		return counters.PrivateUsage
	with open("/proc/self/statm") as f:
		return int(f.read().split()[5]) * 4096


class LibraryTest(unittest.TestCase):
	def setUp(self):
		self.log = []
		self.nvgt = NVGT(LIBRARY, self.log.append)
		self.audio = self.nvgt.create("audio_engine", NO_DEVICE, 44100, 2)
		self.nvgt.check(self.nvgt.lib.nvgt_audio_set_default(c.c_void_p(self.audio.handle)))

	def tearDown(self):
		self.audio = None
		self.nvgt.close()

	def fails(self, code, function, *args, **kwargs):
		with self.assertRaises(NVGTError) as e:
			function(*args, **kwargs)
		self.assertEqual(e.exception.code, code, str(e.exception))
		self.assertTrue(str(e.exception))
		return str(e.exception)

	def test_unicode(self):
		script = self.nvgt.compile('string twice(const string&in x) { return x + x; } string own = "%s"; void fail(const string&in x) { throw(x); }' % UNICODE)
		self.assertEqual(script.call("twice", UNICODE), UNICODE * 2)
		self.assertEqual(script["own"], UNICODE)
		self.assertIn(UNICODE, self.fails(1002, script.call, "fail", UNICODE))
		self.assertEqual(script.call("twice", b"a\0\xff"), b"a\0\xffa\0\xff")
		self.assertEqual(script.call("twice", ""), "")
		self.nvgt.register("string echo(const string&in x)", lambda x: x)
		self.assertEqual(self.nvgt.compile('string f() { return echo("%s"); }' % UNICODE).call("f"), UNICODE)

	def test_files(self):
		with tempfile.TemporaryDirectory() as folder:
			folder = os.path.join(folder, UNICODE)
			os.makedirs(os.path.join(folder, "lib"))
			with open(os.path.join(folder, "lib", "other.nvgt"), "w") as f:
				f.write("int from_library() { return 5; }")
			with open(os.path.join(folder, "beside.nvgt"), "w") as f:
				f.write("int from_beside() { return 6; }")
			main = os.path.join(folder, "main.nvgt")
			with open(main, "w") as f:
				f.write('#include "other.nvgt"\n#include "beside.nvgt"\nint main() { return from_library() * from_beside(); }')
			before = os.getcwd()
			self.fails(1001, self.nvgt.load, main)
			self.nvgt.check(self.nvgt.lib.nvgt_engine_add_include_directory(self.nvgt.engine, os.path.join(folder, "lib").encode()))
			self.assertEqual(self.nvgt.load(main).run(), 30)
			self.assertEqual(os.getcwd(), before)
			pack = c.c_void_p()
			path = os.path.join(folder, "pack.dat").encode()
			self.nvgt.check(self.nvgt.lib.nvgt_pack_create(self.nvgt.engine, path, None, c.byref(pack)))
			self.nvgt.check(self.nvgt.lib.nvgt_pack_add_file(pack, main.encode(), UNICODE.encode()))
			self.nvgt.check(self.nvgt.lib.nvgt_pack_close(pack))
			self.nvgt.check(self.nvgt.lib.nvgt_pack_open(self.nvgt.engine, path, None, c.byref(pack)))
			self.assertTrue(Object(self.nvgt, pack.value).call("file_exists", UNICODE))
			with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "test", "data", "audio", "carpet_step1.ogg"), "rb") as f:
				data = f.read()
			with open(os.path.join(folder, UNICODE + ".ogg"), "wb") as f:
				f.write(data)
			sound = self.audio.call("sound")
			self.nvgt.check(self.nvgt.lib.nvgt_sound_load(c.c_void_p(sound.handle), os.path.join(folder, UNICODE + ".ogg").encode(), None))
			sound.call("close")

	def test_exception_in_callback(self):
		def fail(x):
			raise ValueError("no " + x)
		self.nvgt.register("void fail(const string&in x)", fail)
		script = self.nvgt.compile('void f() { fail("way"); } string g() { try { fail("1"); } catch { return get_exception_info(); } return ""; }')
		self.assertIn("no way", self.fails(1002, script.call, "f"))
		self.assertEqual(script.call("g"), "no 1")

	def test_objects_of_scripts(self):
		self.nvgt.register("dictionary@ change(dictionary@ d)", lambda d: d.call("set", "added", 5) or d)
		script = self.nvgt.compile("int f() { dictionary d; dictionary@ e = change(d); return int(d['added']) + (e is d ? 1 : 0); }")
		self.assertEqual(script.call("f"), 6)
		sound = self.nvgt.compile("sound s; sound@ get() { return s; }").call("get")
		self.assertFalse(sound["playing"])

	def test_threads(self):
		self.nvgt.register("int twice(int x)", lambda x: x * 2)
		script = self.nvgt.compile("int f(int x) { return twice(x) + 1; } void forever() { while (true) wait(1); } string g(int x) { array<string> a; for (int i = 0; i < x; i++) a.insert_last(string(i)); return join(a, \"\"); }")
		errors = []

		def work(n):
			try:
				for i in range(300):
					if script.call("f", i + n) != (i + n) * 2 + 1 or script.call("g", 3) != "012":
						errors.append(i)
			except Exception as e:
				errors.append(e)
		threads = [threading.Thread(target=work, args=(n,)) for n in range(6)]
		for t in threads:
			t.start()
		for t in threads:
			t.join()
		self.assertEqual(errors, [])
		# The end of the engine aborts a call that would never return.
		result = []

		def stuck():
			try:
				script.call("forever")
			except NVGTError as e:
				result.append(e.code)
		t = threading.Thread(target=stuck)
		t.start()
		t.join(0.2)
		self.assertTrue(t.is_alive())
		self.audio = None
		self.nvgt.close()
		t.join(5)
		self.assertEqual(result, [-12])
		self.setUp()

	def test_script_threads_call_the_program(self):
		names = set()
		self.nvgt.register("void here()", lambda: names.add(threading.get_ident()))
		script = self.nvgt.compile("int f() { here(); return 3; } int g() { async<int> a(f); return a.value; }")
		self.assertEqual(script.call("g"), 3)
		self.assertNotIn(threading.get_ident(), names)
		self.assertEqual(len(names), 1)

	def test_options(self):
		self.fails(1001, self.nvgt.compile, "int f() { return 'a'; }")
		self.nvgt.check(self.nvgt.lib.nvgt_engine_set_option(self.nvgt.engine, b"scripting.use_character_literals", b""))
		self.assertEqual(self.nvgt.compile("int f() { return 'a'; }").call("f"), 97)
		self.audio = None
		self.nvgt.close()
		self.setUp()
		self.fails(1001, self.nvgt.compile, "int f() { return 'a'; }")

	def test_nothing_is_left(self):
		"""Whatever a script leaves behind must not affect the next engine."""
		folder = tempfile.TemporaryDirectory()
		self.addCleanup(folder.cleanup)
		script = self.nvgt.compile("""
			class listener { void on_key_press(int key) {} }
			void pressed(uint key) {}
			int count = 0;
			void co(dictionary@ d) { while (true) { count++; yield(); } }
			mixer m;
			pack_file p, writer;
			class node { node@ other; ~node() { count++; } }
			void f() {
				create_coroutine(co, null);
				@sound_default_mixer = m;
				writer.create(PACK); writer.add_memory("a", "b"); writer.close();
				if (!p.open(PACK)) throw("no pack");
				@sound_default_pack = p;
				node a, b; @a.other = b; @b.other = a;
			}""".replace("PACK", '"%s/left.dat"' % folder.name.replace("\\", "/")))
		script.call("f")
		self.nvgt.check(self.nvgt.lib.nvgt_engine_update(self.nvgt.engine, None))
		self.audio = None
		self.nvgt.close()
		self.setUp()
		count = c.c_int32(9)
		self.nvgt.check(self.nvgt.lib.nvgt_engine_update(self.nvgt.engine, c.byref(count)))
		self.assertEqual(count.value, 0)
		self.assertTrue(self.nvgt.compile("bool f() { return sound_default_mixer is null && sound_default_pack is null; }").call("f"))
		self.assertEqual(self.log, [])

	def test_leaks(self):
		def cycle():
			self.nvgt.register("int twice(int x)", lambda x: x * 2)
			script = self.nvgt.compile("class a { a@ other; string s = 'x'; } int f() { a b; @b.other = b; array<a@> c = {b}; dictionary d = {{'k', b}}; return twice(2); } void co(dictionary@ d) { yield(); } void g() { create_coroutine(co, null); }")
			for i in range(20):
				script.call("f")
			script.call("g")
			sound = self.audio.call("sound")
			sound.call("load_pcm", self.nvgt.create("array<float>", 44100), 44100, 1)
			sound.call("play")
			sound = script = None
			self.audio = None
			self.nvgt.close()
			gc.collect()
			self.setUp()
		for i in range(20):
			cycle()
		before = private_memory()
		for i in range(150):
			cycle()
		growth = (private_memory() - before) / 150
		print("%d bytes per cycle of creating and destroying the engine" % growth)
		self.assertLess(growth, 8192)
		for i in range(1000):
			self.nvgt.compile("int f() { return 1; }").release()
		before = private_memory()
		for i in range(3000):
			self.nvgt.compile("int f() { return 1; }").release()
		growth = (private_memory() - before) / 3000
		print("%d bytes per script" % growth)
		self.assertLess(growth, 1024)

	def test_exit_without_destroying(self):
		code = "import sys; sys.path.insert(0, %r); from embed import *; n = NVGT(%r); a = n.create('audio_engine', 4); s = n.compile('int x = 5; int f() { return x; }'); print(s.call('f'), flush=True)" % (sys.path[0], LIBRARY)
		p = subprocess.run([sys.executable, "-c", code], capture_output=True, timeout=30)
		self.assertEqual((p.returncode, p.stdout.strip(), p.stderr), (0, b"5", b""))


if __name__ == "__main__":
	unittest.main(verbosity=2)
