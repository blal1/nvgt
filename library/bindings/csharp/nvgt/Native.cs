// The functions of library/nvgt_library.h as they are, in the same order. Functions that a newer minor version adds only need a line here and a method that calls it: they are looked up when they are called for the first time.
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.Marshalling;
using System.Text;

namespace Nvgt;

[StructLayout(LayoutKind.Explicit, Size = 24)]
internal unsafe struct RawValue {
	public const uint Owned = 1;
	[FieldOffset(0)] public ValueKind Type;
	[FieldOffset(4)] public uint Flags;
	[FieldOffset(8)] public ulong Length;
	[FieldOffset(16)] public ulong Bits; // A boolean or unsigned integer, and all bytes of the other numbers.
	[FieldOffset(16)] public byte* String;
	[FieldOffset(16)] public nint Object;
}

[StructLayout(LayoutKind.Sequential)]
internal unsafe struct RawOptions {
	public uint StructSize;
	public uint Flags;
	public delegate* unmanaged[Cdecl]<void*, int, byte*, void> LogCallback;
	public void* LogUserData;
}

/// <summary>Passes strings as UTF-8, and refuses those that C would cut off.</summary>
[CustomMarshaller(typeof(string), MarshalMode.ManagedToUnmanagedIn, typeof(CString))]
internal static unsafe class CString {
	public static byte* ConvertToUnmanaged(string? text) {
		if (text != null && text.Contains('\0')) throw new ArgumentException("the text must not contain a null character");
		return Utf8StringMarshaller.ConvertToUnmanaged(text);
	}
	public static void Free(byte* text) => Utf8StringMarshaller.Free(text);
}

internal static unsafe partial class Native {
	const string Lib = "nvgt";
	internal static string? LibraryPath;

	static Native() => NativeLibrary.SetDllImportResolver(typeof(Native).Assembly, Resolve);
	static nint Resolve(string name, Assembly assembly, DllImportSearchPath? search) {
		if (name != Lib) return 0;
		string? path = LibraryPath ?? Environment.GetEnvironmentVariable("NVGT_LIBRARY");
		return string.IsNullOrEmpty(path) ? 0 : NativeLibrary.Load(Path.GetFullPath(path)); // 0 means the normal search, which begins beside the program.
	}

	/// <summary>Throws the last error of the library unless the result is 0.</summary>
	public static void Check(int result) {
		if (result != 0) throw new NvgtException((ErrorCode)result, Text(nvgt_get_last_error_text()), nvgt_get_exit_code());
	}
	public static string Text(byte* text) => text == null ? "" : Encoding.UTF8.GetString(MemoryMarshal.CreateReadOnlySpanFromNullTerminated(text));

	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial uint nvgt_get_api_version();
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial byte* nvgt_get_version();
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial byte* nvgt_get_last_error_text();
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_get_exit_code();
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial void nvgt_set_error(int code, string text);

	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_create(RawOptions* options, out nint engine);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_destroy(nint engine);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_update(nint engine, out int coroutineCount);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_set_option(nint engine, string name, string value);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_add_include_directory(nint engine, string path);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_load_plugin(nint engine, string name);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_register_function(nint engine, string declaration, delegate* unmanaged[Cdecl]<void*, RawValue*, nuint, RawValue*, int> callback, void* userData);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_get_argument_type(nuint index, RawValue* type);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_get_calling_script(out nint script);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_set_script_permissions(nint engine, byte** rules, nuint count);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_variable_create(nint engine, string type, RawValue* value, out nint variable);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_variable_get(nint variable, RawValue* value);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_variable_set(nint variable, RawValue* value);

	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_value_copy(RawValue* destination, RawValue* source);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial void nvgt_value_clear(RawValue* value);

	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_load_file(nint engine, string path, out nint script);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_load_string(nint engine, string name, byte* code, nuint length, out nint script);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_release(nint script);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_run(nint script, byte** arguments, nuint count, out int exitCode);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_start(nint script, byte** arguments, nuint count, out int running, out int exitCode);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_iterate(nint script, out int running, out int exitCode);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_stop(nint script, out int exitCode);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_execute(nint script, string code, string? returnType, RawValue* result);

	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_call(nint script, string function, RawValue* arguments, nuint count, RawValue* result);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_call(nint engine, string function, RawValue* arguments, nuint count, RawValue* result);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_get_global(nint script, string name, RawValue* value);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_script_set_global(nint script, string name, RawValue* value);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_get_global(nint engine, string name, RawValue* value);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_engine_set_global(nint engine, string name, RawValue* value);

	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_create(nint engine, nint script, string type, RawValue* arguments, nuint count, out nint obj);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_release(nint obj);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_call(nint obj, string method, RawValue* arguments, nuint count, RawValue* result);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_get(nint obj, string property, RawValue* value);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_set(nint obj, string property, RawValue* value);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_object_get_type(nint obj, RawValue* name);

	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_audio_create(nint engine, AudioFlags flags, int sampleRate, int channels, out nint audio);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_audio_set_default(nint audio);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_audio_read(nint audio, float* frames, ulong count, out ulong read);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_audio_set_listener(nint audio, uint index, float* position, float* direction, float* worldUp);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_create(nint engine, nint audio, out nint mixer);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_create(nint engine, nint audio, out nint sound);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_load(nint sound, string path, nint pack);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_stream(nint sound, string path, nint pack);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_load_memory(nint sound, byte* data, nuint size);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_load_pcm(nint sound, byte* samples, nuint size, PcmFormat format, int sampleRate, int channels);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_play(nint sound, int looping);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_pause(nint sound);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_stop(nint sound);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_seek(nint sound, ulong milliseconds);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_get_time(nint sound, out ulong position, out ulong length);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_sound_get_playing(nint sound, out int playing);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_set_volume(nint mixer, float volume);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_set_pan(nint mixer, float pan);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_set_pitch(nint mixer, float pitch);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_set_position(nint mixer, float x, float y, float z);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_mixer_set_parent(nint mixer, nint parent);

	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_speech_speak(nint engine, string text, int interrupt);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_speech_stop(nint engine);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_speech_get_screen_reader(nint engine, RawValue* name);

	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_open(nint engine, string path, string? key, out nint pack);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_create(nint engine, string path, string? key, out nint pack);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_add_file(nint pack, string path, string name);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_add_memory(nint pack, string name, byte* data, nuint size);
	[LibraryImport(Lib, StringMarshallingCustomType = typeof(CString))][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_read(nint pack, string name, RawValue* data);
	[LibraryImport(Lib)][UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])] public static partial int nvgt_pack_close(nint pack);
}
