using System.Runtime.InteropServices;
using System.Text;
using System.Text.Unicode;

namespace Nvgt;

public enum ErrorCode {
	Canceled = -12,
	None = 0,
	Unknown = 1,
	InvalidArgument = 2,
	InvalidState = 3,
	NotSupported = 4,
	OutOfMemory = 5,
	NotFound = 6,
	AlreadyExists = 7,
	AccessDenied = 8,
	InUse = 9,
	NotEmpty = 10,
	InvalidPath = 11,
	DiskFull = 12,
	Read = 13,
	Write = 14,
	InvalidData = 15,
	Decryption = 16,
	Timeout = 17,
	HostNotFound = 18,
	ConnectionFailed = 19,
	ConnectionLost = 20,
	Tls = 21,
	Network = 22,
	AudioDevice = 23,
	/// <summary>A script, an object or the engine was already released.</summary>
	InvalidHandle = 1000,
	/// <summary>The message holds the messages of the compiler.</summary>
	Compilation = 1001,
	/// <summary>A script threw an exception that it didn't catch. The message tells where.</summary>
	Exception = 1002,
	/// <summary>The script called exit(), see <see cref="NvgtException.ExitCode"/>.</summary>
	Exited = 1003
}

/// <summary>An error of the library or of a script.</summary>
public sealed class NvgtException : Exception {
	public ErrorCode Code { get; }
	/// <summary>What the script gave to exit(). Only means something if the code is <see cref="ErrorCode.Exited"/>.</summary>
	public int ExitCode { get; }
	/// <summary>A function that scripts call can throw this to choose the code that get_last_error() returns in the script.</summary>
	public NvgtException(ErrorCode code, string message) : this(code, message, 0) {}
	internal NvgtException(ErrorCode code, string message, int exitCode) : base(message) {
		Code = code;
		ExitCode = code == ErrorCode.Exited ? exitCode : 0;
	}
}

public enum ValueKind : uint { Null, Bool, Int, UInt, Float, String, Object }

/// <summary>A value that is passed to or received from a script. Everything that a script understands is converted implicitly, and a cast converts it back: int sum = (int)script.Call("add", 2, 3);</summary>
/// <remarks>A cast to a type that can't hold the value throws InvalidCastException or OverflowException.</remarks>
public readonly struct Value : IEquatable<Value> {
	readonly ulong bits;
	readonly object? reference; // A string, the bytes of one that isn't valid UTF-8, or a ScriptObject.
	public ValueKind Kind { get; }
	Value(ValueKind kind, ulong bits, object? reference = null) {
		Kind = kind;
		this.bits = bits;
		this.reference = reference;
	}

	public static Value Null => default;
	public bool IsNull => Kind == ValueKind.Null;

	public static implicit operator Value(bool x) => new(ValueKind.Bool, x ? 1u : 0u);
	public static implicit operator Value(sbyte x) => (long)x;
	public static implicit operator Value(short x) => (long)x;
	public static implicit operator Value(int x) => (long)x;
	public static implicit operator Value(long x) => new(ValueKind.Int, (ulong)x);
	public static implicit operator Value(byte x) => (ulong)x;
	public static implicit operator Value(ushort x) => (ulong)x;
	public static implicit operator Value(uint x) => (ulong)x;
	public static implicit operator Value(ulong x) => new(ValueKind.UInt, x);
	public static implicit operator Value(float x) => (double)x;
	public static implicit operator Value(double x) => new(ValueKind.Float, BitConverter.DoubleToUInt64Bits(x));
	public static implicit operator Value(string? x) => x == null ? default : new(ValueKind.String, 0, x);
	/// <summary>A string in a script can hold any bytes. They aren't copied before the call.</summary>
	public static implicit operator Value(byte[]? x) => x == null ? default : new(ValueKind.String, 0, x);
	/// <summary>The object still belongs to the caller.</summary>
	public static implicit operator Value(ScriptObject? x) => x == null ? default : new(ValueKind.Object, 0, x);

	public static explicit operator bool(Value x) => x.Kind == ValueKind.Bool ? x.bits != 0 : throw x.CantBe("a boolean");
	public static explicit operator long(Value x) => x.Kind switch {
		ValueKind.Int => (long)x.bits,
		ValueKind.UInt => checked((long)x.bits),
		_ => throw x.CantBe("an integer")
	};
	public static explicit operator ulong(Value x) => x.Kind switch {
		ValueKind.Int => checked((ulong)(long)x.bits),
		ValueKind.UInt => x.bits,
		_ => throw x.CantBe("an integer")
	};
	public static explicit operator int(Value x) => checked((int)(long)x);
	public static explicit operator uint(Value x) => checked((uint)(ulong)x);
	public static explicit operator double(Value x) => x.Kind switch {
		ValueKind.Float => BitConverter.UInt64BitsToDouble(x.bits),
		ValueKind.Int => (long)x.bits,
		ValueKind.UInt => x.bits,
		_ => throw x.CantBe("a number")
	};
	public static explicit operator float(Value x) => (float)(double)x;
	public static explicit operator string?(Value x) => x.IsNull ? null : x.reference as string ?? throw (x.Kind == ValueKind.String ? new InvalidCastException("the string isn't valid UTF-8, cast it to byte[]") : x.CantBe("a string"));
	/// <summary>The bytes of a string.</summary>
	public static explicit operator byte[]?(Value x) => x.IsNull ? null : x.reference switch {
		string s => Encoding.UTF8.GetBytes(s),
		byte[] b => b,
		_ => throw x.CantBe("a string")
	};
	/// <summary>Whoever received the value disposes the object.</summary>
	public static explicit operator ScriptObject?(Value x) => x.IsNull ? null : x.reference as ScriptObject ?? throw x.CantBe("an object");

	InvalidCastException CantBe(string what) => new($"a value of the kind {Kind} isn't {what}");
	public bool Equals(Value x) => Kind == x.Kind && bits == x.bits && (reference is byte[] a && x.reference is byte[] b ? a.AsSpan().SequenceEqual(b) : Equals(reference, x.reference));
	public override bool Equals(object? x) => x is Value v && Equals(v);
	public override int GetHashCode() => HashCode.Combine(Kind, bits, reference is byte[] b ? b.Length : reference);
	public static bool operator ==(Value a, Value b) => a.Equals(b);
	public static bool operator !=(Value a, Value b) => !a.Equals(b);
	public override string ToString() => Kind switch {
		ValueKind.Null => "null",
		ValueKind.Bool => bits != 0 ? "true" : "false",
		ValueKind.Int => ((long)bits).ToString(),
		ValueKind.UInt => bits.ToString(),
		ValueKind.Float => BitConverter.UInt64BitsToDouble(bits).ToString(),
		_ => reference is byte[] b ? Encoding.UTF8.GetString(b) : reference!.ToString()!
	};

	/// <summary>Fills a value that the library only reads. A string must be freed with NativeMemory.Free.</summary>
	internal unsafe void Write(RawValue* raw) {
		*raw = new RawValue { Type = Kind, Bits = bits };
		if (reference is ScriptObject o) raw->Object = o.Id;
		else if (Kind == ValueKind.String) {
			string? text = reference as string;
			int size = text != null ? Encoding.UTF8.GetByteCount(text) : ((byte[])reference!).Length;
			raw->Bits = 0;
			raw->String = (byte*)NativeMemory.Alloc((nuint)size + 1);
			raw->Length = (ulong)size;
			var target = new Span<byte>(raw->String, size);
			if (text != null) Encoding.UTF8.GetBytes(text, target);
			else ((byte[])reference!).CopyTo(target);
			raw->String[size] = 0;
		}
	}
	/// <summary>Stores a copy that belongs to the library, for the results of functions that scripts call.</summary>
	internal unsafe void Give(RawValue* target) {
		RawValue raw;
		Write(&raw);
		try {
			Native.Check(Native.nvgt_value_copy(target, &raw));
		} finally {
			if (raw.Type == ValueKind.String) NativeMemory.Free(raw.String);
			GC.KeepAlive(reference);
		}
	}
	/// <summary>Copies a value that stays the property of the library.</summary>
	internal static unsafe Value Read(Engine engine, RawValue* raw) {
		if (raw->Type == ValueKind.String) {
			var text = new ReadOnlySpan<byte>(raw->String, checked((int)raw->Length));
			return new Value(ValueKind.String, 0, Utf8.IsValid(text) ? Encoding.UTF8.GetString(text) : text.ToArray());
		}
		if (raw->Type == ValueKind.Object) {
			RawValue copy;
			Native.Check(Native.nvgt_value_copy(&copy, raw));
			return new Value(ValueKind.Object, 0, new ScriptObject(engine, copy.Object));
		}
		if (raw->Type > ValueKind.Object) throw new NotSupportedException("the library returned a value of an unknown type");
		return new Value(raw->Type, raw->Bits);
	}
	/// <summary>Converts a value that the library has stored for us, and clears it.</summary>
	internal static unsafe Value Take(Engine engine, RawValue* raw) {
		try {
			return Read(engine, raw);
		} finally {
			Native.nvgt_value_clear(raw);
		}
	}
}

/// <summary>The arguments of a call in the form that the library needs.</summary>
internal unsafe ref struct Arguments {
	readonly Value[] values;
	readonly RawValue* given; // Kept to free the strings, as the library replaces those in Pointer.
	public readonly RawValue* Pointer;
	int count;
	public Arguments(Value[] values) {
		this.values = values;
		Pointer = (RawValue*)NativeMemory.AllocZeroed((nuint)values.Length * 2 + 1, (nuint)sizeof(RawValue));
		given = Pointer + values.Length;
		try {
			for (; count < values.Length; count++) {
				values[count].Write(given + count);
				Pointer[count] = given[count];
			}
		} catch {
			Dispose();
			throw;
		}
	}
	public readonly nuint Count => (nuint)values.Length;
	/// <summary>Stores the new values of parameters that are declared as &amp;out or &amp;inout in the array.</summary>
	public readonly void Update(Engine engine) {
		for (int i = 0; i < count; i++) {
			if (!Same(Pointer + i, given + i)) values[i] = Value.Read(engine, Pointer + i);
		}
	}
	public static bool Same(RawValue* a, RawValue* b) => a->Type == b->Type && a->Flags == b->Flags && a->Length == b->Length && a->Bits == b->Bits;
	public readonly void Dispose() {
		for (int i = 0; i < count; i++) {
			Native.nvgt_value_clear(Pointer + i); // Only releases new values.
			if (given[i].Type == ValueKind.String) NativeMemory.Free(given[i].String);
		}
		NativeMemory.Free(Pointer);
		GC.KeepAlive(values);
	}
}
