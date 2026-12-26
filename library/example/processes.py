"""Runs each script in a process of its own, as there can only be one engine in a process. A script that crashes, never ends or uses too much memory then only affects its own process, which is ended and started again here.
usage: python processes.py path_to_the_library
"""
import multiprocessing
import os
import sys

from embed import NVGT, NVGTError

SCRIPT = """
	int counter = 0;
	int count() { return ++counter; }
	void hang() { while (true) {} }
"""


def serve(library, code, connection):
	"""The process of a script: calls the functions that the program asks for, until it closes the connection."""
	nvgt = NVGT(library)
	script = nvgt.compile(code)
	while True:
		try:
			function, args = connection.recv()
		except EOFError:
			break
		try:
			connection.send((True, script.call(function, *args)))
		except NVGTError as e:
			connection.send((False, str(e)))
	nvgt.close()


class ScriptProcess:
	"""A script in another process. Arguments and results can be numbers, booleans, strings and None, but not objects, which only exist in the process that has created them."""

	def __init__(self, library, code):
		context = multiprocessing.get_context("spawn")  # A copy of this process, which fork creates, could contain half an engine.
		self.connection, other = context.Pipe()
		self.process = context.Process(target=serve, args=(library, code, other), daemon=True)
		self.process.start()
		other.close()  # So that the connection breaks when the process ends.

	def call(self, function, *args, timeout=30):
		try:
			self.connection.send((function, args))
			if not self.connection.poll(timeout):
				self.kill()
				raise RuntimeError("the script needed more than %d second%s" % (timeout, "" if timeout == 1 else "s"))
			success, result = self.connection.recv()
		except (EOFError, OSError):
			raise RuntimeError("the process of the script has ended")
		if not success:
			raise RuntimeError(result)
		return result

	def kill(self):
		self.process.kill()
		self.process.join()

	def close(self):
		self.connection.close()
		self.process.join()


def main(library):
	first, second = ScriptProcess(library, SCRIPT), ScriptProcess(library, SCRIPT)
	for i in range(3):
		count = first.call("count")
	print("first has counted to %d, second to %d" % (count, second.call("count")))
	try:
		first.call("hang", timeout=1)
	except RuntimeError as e:
		print("first failed:", e)
	print("second still works and has counted to", second.call("count"))
	first = ScriptProcess(library, SCRIPT)
	print("first was started again and has counted to", first.call("count"))
	first.close()
	second.close()


if __name__ == "__main__":  # Needed because each new process imports this file.
	main(os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "release", {"win32": "nvgt.dll", "darwin": "libnvgt.dylib"}.get(sys.platform, "libnvgt.so")))
