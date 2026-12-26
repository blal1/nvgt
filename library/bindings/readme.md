# Bindings for other languages
These use NVGT as a shared library (nvgt.dll, libnvgt.so or libnvgt.dylib) from other languages, through the functions of nvgt_library.h. The page "Using NVGT from Other Languages" of the documentation explains the library itself. For Python there are the classes in library/example/embed.py.

| Language | Folder | Needs | Tested with |
| --- | --- | --- | --- |
| C# | csharp | .NET 9 or newer | .NET 9 and 10 |
| Rust | rust | Rust 1.80 or newer, no crates | Rust 1.98 |
| Java | java | a JDK 22 or newer with 64 bits | JDK 25 and 26 |
| Go | go | Go 1.24 or newer and a C compiler for cgo | Go 1.26 with GCC on Windows |

They have been tested on Windows with x64 processors. The code for Linux and macOS is there, but test it with your system first.

## Adding one to your program
* C#: add a reference to the project, `dotnet add reference path/to/bindings/csharp/nvgt/nvgt.csproj`. The namespace is Nvgt.
* Rust: `cargo add nvgt --path path/to/bindings/rust`
* Java: copy the folder java/src/nvgt into your sources. The package is nvgt. Start your program with `--enable-native-access=ALL-UNNAMED`.
* Go: `go mod edit -require nvgt.dev/nvgt@v0.0.0 -replace nvgt.dev/nvgt=path/to/bindings/go`, and import "nvgt.dev/nvgt". The file nvgt_library.h must stay in the folder above bindings.

Each folder also contains an example, which calls a script, is called by it, and measures a sound without playing it.

## Finding the library
A path that the program gives comes first: `Engine.LibraryPath` in C#, `nvgt::load` in Rust, `Engine.setLibrary` in Java and `nvgt.Load` in Go. Then comes the environment variable NVGT_LIBRARY. Without both, C#, Rust and Go look beside the program and then in the folders that the system searches (Rust only does the latter on Linux and macOS), and Java looks in java.library.path. The library stays loaded until the program ends.

## What they have in common
| | C# | Rust | Java | Go |
| --- | --- | --- | --- | --- |
| A function fails | NvgtException | Result | NvgtException | error |
| Release an object | Dispose | drop | close | Release |
| Release a script | Release or Dispose | release or drop | close | Release |
| End the engine | Close or Dispose | close or drop | close | Close |
| A string that isn't UTF-8 | byte[] | Value::Bytes | byte[] | string |

* **Errors** have the code and the text of the library, and the exit code if the script called exit().
* **Values** are converted in both directions. New values of &out and &inout parameters are stored in the array of arguments that you pass (`call_mut` in Rust).
* **Objects** that you forget to release in C#, Java and Go are released on the main thread, by the next update or call after the garbage collector has found them. Don't rely on this for sounds, as it can take long.
* **Functions for scripts** stay alive until the engine has ended. An exception, an error or a panic in one becomes an exception in the script and never reaches the library. In Rust this needs `panic = "unwind"`, which is the default. Objects among the arguments are released when the function returns, so make a duplicate (a clone in Rust) to keep one.

## Threads
The thread that creates the engine is the main thread. Creating, updating and ending the engine, its options, plugins and functions, and loading, running, executing and releasing scripts are only possible there, and otherwise fail with the error "invalid state". Everything else works on any thread, but nothing protects the variables of a script from being used by several at once.

* C#: in a program without a synchronization context, such as one for the console, the code after an `await` usually continues on another thread. Don't use the engine there, or keep it on a thread of its own.
* Rust: engines, scripts and objects can't be given to other threads, because that could be unsafe. `Shared::new` allows it where you know that it isn't.
* Java: use platform threads instead of virtual ones. If scripts show windows on macOS, start Java with -XstartOnFirstThread.
* Go: the goroutine that creates the engine is locked to its thread until it closes the engine. If scripts show windows on macOS, this must be the main goroutine, and an init function must call runtime.LockOSThread.

## Tests
```
python test.py path_to_the_library
```
This tests all bindings whose tools are installed, and tells which ones it skipped. `--require csharp,rust` makes it fail if the tools for these languages are missing. Nothing is played or spoken: the functions that make the screen reader speak or stop aren't tested.

## Changing them
The functions of the library are declared in one place per language: csharp/nvgt/Native.cs, rust/src/sys.rs, java/src/nvgt/Native.java and go/native.h. After adding a function there, add a method that calls it and a check to the test. The bindings need at least the version of the interface that is noted beside these declarations (that of the header for Go), and work with newer ones that have the same major number.
