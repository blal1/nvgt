package nvgt;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodType;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;

/** The functions of library/nvgt_library.h as they are, in the same order. One that a newer minor version adds needs a line here and a method that calls it. Handles and sizes are of the type long, as Java only supports this on systems with 64 bits. */
final class Native {
	static final int API_VERSION = 0x00010002;

	/** Finds functions in the library, which can't be unloaded. */
	private static final SymbolLookup LIBRARY = load();
	private static SymbolLookup load() {
		Path file = Engine.library;
		if (file == null && System.getenv("NVGT_LIBRARY") instanceof String s && !s.isEmpty()) file = Path.of(s);
		if (file == null) System.loadLibrary("nvgt"); // Searches java.library.path.
		else System.load(file.toAbsolutePath().toString());
		return SymbolLookup.loaderLookup();
	}

	/** A function of the library, whose arguments must be of exactly the types that it was declared with. */
	record Function(String name, MethodHandle handle) {
		Object invoke(Object... arguments) {
			try {
				return (Object) handle.invokeExact(arguments);
			} catch (RuntimeException | Error e) {
				throw e;
			} catch (Throwable e) {
				throw new IllegalStateException(name, e);
			}
		}
		/** Throws the last error of the library unless the result is 0. */
		void call(Object... arguments) {
			int result = (int) invoke(arguments);
			if (result == 0) return;
			String message = text((MemorySegment) GET_LAST_ERROR_TEXT.invoke());
			throw new NvgtException(result, message, (int) GET_EXIT_CODE.invoke());
		}
	}
	private static Function find(String name, FunctionDescriptor type) {
		MemorySegment address = LIBRARY.find(name).orElseThrow(() -> new UnsupportedOperationException("the NVGT library has no function " + name));
		int count = type.argumentLayouts().size();
		return new Function(name, Linker.nativeLinker().downcallHandle(address, type).asSpreader(Object[].class, count).asType(MethodType.methodType(Object.class, Object[].class)));
	}
	/** For the functions that return a result. */
	private static Function function(String name, MemoryLayout... arguments) {
		return find(name, FunctionDescriptor.of(JAVA_INT, arguments));
	}

	static final Function GET_API_VERSION = function("nvgt_get_api_version");
	static final Function GET_VERSION = find("nvgt_get_version", FunctionDescriptor.of(ADDRESS));
	static final Function GET_LAST_ERROR_TEXT = find("nvgt_get_last_error_text", FunctionDescriptor.of(ADDRESS));
	static final Function GET_EXIT_CODE = function("nvgt_get_exit_code");
	static final Function SET_ERROR = find("nvgt_set_error", FunctionDescriptor.ofVoid(JAVA_INT, ADDRESS));

	static final Function ENGINE_CREATE = function("nvgt_engine_create", ADDRESS, ADDRESS);
	static final Function ENGINE_DESTROY = function("nvgt_engine_destroy", JAVA_LONG);
	static final Function ENGINE_UPDATE = function("nvgt_engine_update", JAVA_LONG, ADDRESS);
	static final Function ENGINE_SET_OPTION = function("nvgt_engine_set_option", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function ENGINE_ADD_INCLUDE_DIRECTORY = function("nvgt_engine_add_include_directory", JAVA_LONG, ADDRESS);
	static final Function ENGINE_LOAD_PLUGIN = function("nvgt_engine_load_plugin", JAVA_LONG, ADDRESS);
	static final Function ENGINE_REGISTER_FUNCTION = function("nvgt_engine_register_function", JAVA_LONG, ADDRESS, ADDRESS, ADDRESS);
	static final Function GET_ARGUMENT_TYPE = function("nvgt_get_argument_type", JAVA_LONG, ADDRESS);
	static final Function GET_CALLING_SCRIPT = function("nvgt_get_calling_script", ADDRESS);
	static final Function ENGINE_SET_SCRIPT_PERMISSIONS = function("nvgt_engine_set_script_permissions", JAVA_LONG, ADDRESS, JAVA_LONG);
	static final Function VARIABLE_CREATE = function("nvgt_variable_create", JAVA_LONG, ADDRESS, ADDRESS, ADDRESS);
	static final Function VARIABLE_GET = function("nvgt_variable_get", JAVA_LONG, ADDRESS);
	static final Function VARIABLE_SET = function("nvgt_variable_set", JAVA_LONG, ADDRESS);

	static final Function VALUE_COPY = function("nvgt_value_copy", ADDRESS, ADDRESS);
	static final Function VALUE_CLEAR = find("nvgt_value_clear", FunctionDescriptor.ofVoid(ADDRESS));

	static final Function SCRIPT_LOAD_FILE = function("nvgt_script_load_file", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function SCRIPT_LOAD_STRING = function("nvgt_script_load_string", JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function SCRIPT_RELEASE = function("nvgt_script_release", JAVA_LONG);
	static final Function SCRIPT_RUN = function("nvgt_script_run", JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function SCRIPT_START = function("nvgt_script_start", JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS);
	static final Function SCRIPT_ITERATE = function("nvgt_script_iterate", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function SCRIPT_STOP = function("nvgt_script_stop", JAVA_LONG, ADDRESS);
	static final Function SCRIPT_EXECUTE = function("nvgt_script_execute", JAVA_LONG, ADDRESS, ADDRESS, ADDRESS);

	static final Function SCRIPT_CALL = function("nvgt_script_call", JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function ENGINE_CALL = function("nvgt_engine_call", JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function SCRIPT_GET_GLOBAL = function("nvgt_script_get_global", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function SCRIPT_SET_GLOBAL = function("nvgt_script_set_global", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function ENGINE_GET_GLOBAL = function("nvgt_engine_get_global", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function ENGINE_SET_GLOBAL = function("nvgt_engine_set_global", JAVA_LONG, ADDRESS, ADDRESS);

	static final Function OBJECT_CREATE = function("nvgt_object_create", JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function OBJECT_RELEASE = function("nvgt_object_release", JAVA_LONG);
	static final Function OBJECT_CALL = function("nvgt_object_call", JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function OBJECT_GET = function("nvgt_object_get", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function OBJECT_SET = function("nvgt_object_set", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function OBJECT_GET_TYPE = function("nvgt_object_get_type", JAVA_LONG, ADDRESS);

	static final Function AUDIO_CREATE = function("nvgt_audio_create", JAVA_LONG, JAVA_INT, JAVA_INT, JAVA_INT, ADDRESS);
	static final Function AUDIO_SET_DEFAULT = function("nvgt_audio_set_default", JAVA_LONG);
	static final Function AUDIO_READ = function("nvgt_audio_read", JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS);
	static final Function AUDIO_SET_LISTENER = function("nvgt_audio_set_listener", JAVA_LONG, JAVA_INT, ADDRESS, ADDRESS, ADDRESS);
	static final Function MIXER_CREATE = function("nvgt_mixer_create", JAVA_LONG, JAVA_LONG, ADDRESS);
	static final Function SOUND_CREATE = function("nvgt_sound_create", JAVA_LONG, JAVA_LONG, ADDRESS);
	static final Function SOUND_LOAD = function("nvgt_sound_load", JAVA_LONG, ADDRESS, JAVA_LONG);
	static final Function SOUND_STREAM = function("nvgt_sound_stream", JAVA_LONG, ADDRESS, JAVA_LONG);
	static final Function SOUND_LOAD_MEMORY = function("nvgt_sound_load_memory", JAVA_LONG, ADDRESS, JAVA_LONG);
	static final Function SOUND_LOAD_PCM = function("nvgt_sound_load_pcm", JAVA_LONG, ADDRESS, JAVA_LONG, JAVA_INT, JAVA_INT, JAVA_INT);
	static final Function SOUND_PLAY = function("nvgt_sound_play", JAVA_LONG, JAVA_INT);
	static final Function SOUND_PAUSE = function("nvgt_sound_pause", JAVA_LONG);
	static final Function SOUND_STOP = function("nvgt_sound_stop", JAVA_LONG);
	static final Function SOUND_SEEK = function("nvgt_sound_seek", JAVA_LONG, JAVA_LONG);
	static final Function SOUND_GET_TIME = function("nvgt_sound_get_time", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function SOUND_GET_PLAYING = function("nvgt_sound_get_playing", JAVA_LONG, ADDRESS);
	static final Function MIXER_SET_VOLUME = function("nvgt_mixer_set_volume", JAVA_LONG, JAVA_FLOAT);
	static final Function MIXER_SET_PAN = function("nvgt_mixer_set_pan", JAVA_LONG, JAVA_FLOAT);
	static final Function MIXER_SET_PITCH = function("nvgt_mixer_set_pitch", JAVA_LONG, JAVA_FLOAT);
	static final Function MIXER_SET_POSITION = function("nvgt_mixer_set_position", JAVA_LONG, JAVA_FLOAT, JAVA_FLOAT, JAVA_FLOAT);
	static final Function MIXER_SET_PARENT = function("nvgt_mixer_set_parent", JAVA_LONG, JAVA_LONG);

	static final Function SPEECH_SPEAK = function("nvgt_speech_speak", JAVA_LONG, ADDRESS, JAVA_INT);
	static final Function SPEECH_STOP = function("nvgt_speech_stop", JAVA_LONG);
	static final Function SPEECH_GET_SCREEN_READER = function("nvgt_speech_get_screen_reader", JAVA_LONG, ADDRESS);

	static final Function PACK_OPEN = function("nvgt_pack_open", JAVA_LONG, ADDRESS, ADDRESS, ADDRESS);
	static final Function PACK_CREATE = function("nvgt_pack_create", JAVA_LONG, ADDRESS, ADDRESS, ADDRESS);
	static final Function PACK_ADD_FILE = function("nvgt_pack_add_file", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function PACK_ADD_MEMORY = function("nvgt_pack_add_memory", JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG);
	static final Function PACK_READ = function("nvgt_pack_read", JAVA_LONG, ADDRESS, ADDRESS);
	static final Function PACK_CLOSE = function("nvgt_pack_close", JAVA_LONG);

	/** Copies a text of the library. */
	static String text(MemorySegment text) {
		return text.address() == 0 ? "" : text.reinterpret(Long.MAX_VALUE).getString(0);
	}
	/** Makes a string for C, which can't hold null characters. Null becomes a null pointer. */
	static MemorySegment string(Arena arena, String text) {
		if (text == null) return MemorySegment.NULL;
		if (text.indexOf('\0') >= 0) throw new IllegalArgumentException("the text must not contain a null character");
		return arena.allocateFrom(text, StandardCharsets.UTF_8);
	}

	interface Creator {
		void create(Arena arena, MemorySegment id);
	}
	/** Calls a function that stores a handle, and returns the handle. */
	static long create(Creator creator) {
		try (Arena arena = Arena.ofConfined()) {
			MemorySegment id = arena.allocate(JAVA_LONG);
			creator.create(arena, id);
			return id.get(JAVA_LONG, 0);
		}
	}

	private Native() {}
}
