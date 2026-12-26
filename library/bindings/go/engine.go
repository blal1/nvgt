package nvgt

// #include "native.h"
import "C"

import (
	"runtime"
	"runtime/cgo"
	"sync"
	"unsafe"
)

// LogLevel tells what a message for the log function is about.
type LogLevel int32

const (
	LogError   LogLevel = 1 // An exception that no call could return, such as one in a coroutine or a thread of the script.
	LogWarning LogLevel = 2 // A warning of the compiler.
)

// Function is a function that scripts can call. It returns nil if it's declared to return nothing. New values of &out and &inout parameters are stored in the slice. An error or a panic becomes an exception in the script.
//
// It runs on the thread of the script that calls it. Objects among the arguments are released when it returns, use [Object.Duplicate] to keep one. An object that it returns still belongs to the program.
type Function func(arguments []any) (any, error)

// Engine is the engine of NVGT. There can only be one at a time in a process.
type Engine struct {
	id        C.handle
	closed    bool
	callbacks []cgo.Handle // Freed when the library can't call anything anymore.

	mutex     sync.Mutex
	abandoned []C.handle // Objects that the garbage collector has found.
}

// Version returns the version of NVGT.
func Version() (string, error) {
	if err := loadDefault(); err != nil {
		return "", err
	}
	return C.GoString(C.go_get_version()), nil
}

// New creates the engine on the current thread, to which the goroutine is locked until the engine is closed.
//
// The log function can be nil. It receives exceptions that no call could return, and warnings of the compiler. It can be called on any thread, but never on 2 at once, and must not use the library.
func New(log func(level LogLevel, message string)) (*Engine, error) {
	if err := loadDefault(); err != nil {
		return nil, err
	}
	e := &Engine{}
	var user cgo.Handle
	if log != nil {
		user = cgo.NewHandle(log)
		e.callbacks = append(e.callbacks, user)
	}
	runtime.LockOSThread()
	var id C.handle
	if err := check(func() C.nvgt_result { return C.go_engine_create(C.uintptr_t(user), &id) }); err != nil {
		runtime.UnlockOSThread()
		e.freeCallbacks()
		return nil, err
	}
	e.id = id
	return e, nil
}
func (e *Engine) freeCallbacks() {
	for _, h := range e.callbacks {
		h.Delete()
	}
	e.callbacks = nil
}

// Close destroys the engine with all scripts and objects. Main thread. If this fails because a thread is still using the engine, it continues to exist.
func (e *Engine) Close() error {
	if e.closed {
		return nil
	}
	if err := check(func() C.nvgt_result { return C.go_engine_destroy(e.id) }); err != nil {
		return err
	}
	e.closed = true
	e.freeCallbacks()
	runtime.UnlockOSThread()
	return nil
}

// The garbage collector works on threads of its own, where the destructor of a script class shouldn't run.
func (e *Engine) releaseAbandoned() {
	e.mutex.Lock()
	var objects []C.handle
	if len(e.abandoned) > 0 && C.go_is_main_thread() != 0 {
		objects, e.abandoned = e.abandoned, nil
	}
	e.mutex.Unlock()
	for _, id := range objects {
		C.go_object_release(id)
	}
}

// Update continues coroutines and collects garbage. Call it regularly. It returns the number of coroutines that still exist. Main thread.
func (e *Engine) Update() (int, error) {
	e.releaseAbandoned()
	var count C.int32_t
	err := check(func() C.nvgt_result { return C.go_engine_update(e.id, &count) })
	return int(count), err
}

// SetOption does the same as #pragma config, for scripts that are loaded afterwards. Main thread.
func (e *Engine) SetOption(name, value string) error {
	return withTexts(func(t []C.text) C.nvgt_result { return C.go_engine_set_option(e.id, t[0], t[1]) }, name, value)
}

// AddIncludeDirectory adds a folder that is searched for the files that scripts include. Main thread.
func (e *Engine) AddIncludeDirectory(path string) error {
	return withTexts(func(t []C.text) C.nvgt_result { return C.go_engine_add_include_directory(e.id, t[0]) }, path)
}

// LoadPlugin does the same as #pragma plugin. Main thread.
func (e *Engine) LoadPlugin(name string) error {
	return withTexts(func(t []C.text) C.nvgt_result { return C.go_engine_load_plugin(e.id, t[0]) }, name)
}

// withTexts calls a function with strings.
func withTexts(function func(t []C.text) C.nvgt_result, strings ...string) error {
	var all texts
	defer all.free()
	pointers := make([]C.text, len(strings))
	for i, s := range strings {
		pointers[i] = all.add(s)
	}
	if all.err != nil {
		return all.err
	}
	return check(func() C.nvgt_result { return function(pointers) })
}

// Register offers a function to scripts that are loaded afterwards. The declaration is that of the script, such as "int twice(int x)". Main thread.
func (e *Engine) Register(declaration string, function Function) error {
	if function == nil {
		return fail(ErrInvalidArgument, "the function must not be nil")
	}
	h := cgo.NewHandle(&hostFunction{e, function})
	err := withTexts(func(t []C.text) C.nvgt_result { return C.go_engine_register_function(e.id, t[0], C.uintptr_t(h)) }, declaration)
	if err != nil {
		h.Delete()
		return err
	}
	e.callbacks = append(e.callbacks, h)
	return nil
}

// ArgumentType can only be used by a function that a script is calling. It returns the type of an argument, counted from 0, such as "uint8", which tells what the script expects from a parameter that is declared as ?&out.
func ArgumentType(index int) (string, error) {
	return getString(func(v *C.nvgt_value) C.nvgt_result { return C.go_get_argument_type(C.size_t(index), v) })
}

// CallingScript can only be used by a function that a script is calling. It returns the script that has called it, which you can compare with [Script.Is] to those that you have loaded. While a script initializes its global variables, [Engine.Load] and [Engine.Compile] haven't returned yet, but this is already the same script. It fails with ErrNotFound if no script did so directly, for example because the function was passed to async. Refuse what isn't for every script in this case.
func (e *Engine) CallingScript() (*Script, error) {
	var id C.handle
	if err := check(func() C.nvgt_result { return C.go_get_calling_script(&id) }); err != nil {
		return nil, err
	}
	return &Script{engine: e, id: id}, nil
}

// SetScriptPermissions limits what the scripts that are loaded afterwards can use, with the rules of script_module::set_permissions, such as "*", "-group:filesystem" or the name of a registered function. Without any rule, they can only use the language itself. A script that uses anything else, or #include or #pragma, isn't loaded, which fails with ErrAccessDenied. Load plugins and register functions before you name them in a rule. This doesn't limit time or memory. Main thread.
func (e *Engine) SetScriptPermissions(rules ...string) error {
	return withArray(rules, func(array **C.char) C.nvgt_result {
		return C.go_engine_set_script_permissions(e.id, array, C.size_t(len(rules)))
	})
}

// RemoveScriptPermissions lets the scripts that are loaded afterwards use everything again. Main thread.
func (e *Engine) RemoveScriptPermissions() error {
	return check(func() C.nvgt_result { return C.go_engine_set_script_permissions(e.id, nil, 0) })
}

// Load loads a script and initializes its global variables. Main thread.
func (e *Engine) Load(path string) (*Script, error) {
	return e.newScript(func(t []C.text, id *C.handle) C.nvgt_result { return C.go_script_load_file(e.id, t[0], id) }, path)
}

// Compile compiles the text of a script. The name appears in messages, and relative includes are searched for in its folder. Main thread.
func (e *Engine) Compile(name, code string) (*Script, error) {
	text := C.CString(code)
	defer freeText(text)
	return e.newScript(func(t []C.text, id *C.handle) C.nvgt_result {
		return C.go_script_load_string(e.id, t[0], text, C.size_t(len(code)), id)
	}, name)
}
func (e *Engine) newScript(function func(t []C.text, id *C.handle) C.nvgt_result, name string) (*Script, error) {
	var id C.handle
	if err := withTexts(func(t []C.text) C.nvgt_result { return function(t, &id) }, name); err != nil {
		return nil, err
	}
	return &Script{engine: e, id: id}, nil
}

// Call calls a function that is built into NVGT, such as "ticks".
func (e *Engine) Call(function string, arguments ...any) (any, error) {
	return e.call(function, arguments, func(name C.text, values *C.nvgt_value, count C.size_t, result *C.nvgt_value) C.nvgt_result {
		return C.go_engine_call(e.id, name, values, count, result)
	})
}

// Get returns a variable or property that is built into NVGT, such as "sound_master_volume".
func (e *Engine) Get(name string) (any, error) {
	return e.get(name, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_engine_get_global(e.id, name, value) })
}

// Set changes a variable or property that is built into NVGT.
func (e *Engine) Set(name string, value any) error {
	return e.set(name, value, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_engine_set_global(e.id, name, value) })
}

// Create creates an object of a class that is built into NVGT.
func (e *Engine) Create(class string, arguments ...any) (*Object, error) {
	return e.create(0, class, arguments)
}

// Speak speaks and brailles through the screen reader that is running. It fails with ErrNotFound if there is none.
func (e *Engine) Speak(text string, interrupt bool) error {
	return withTexts(func(t []C.text) C.nvgt_result { return C.go_speech_speak(e.id, t[0], toInt(interrupt)) }, text)
}

// StopSpeech silences the screen reader.
func (e *Engine) StopSpeech() error {
	return check(func() C.nvgt_result { return C.go_speech_stop(e.id) })
}

// ScreenReader returns the name of the screen reader that is running, or an empty string.
func (e *Engine) ScreenReader() (string, error) {
	return getString(func(v *C.nvgt_value) C.nvgt_result { return C.go_speech_get_screen_reader(e.id, v) })
}

func toInt(x bool) C.int32_t {
	if x {
		return 1
	}
	return 0
}

func (e *Engine) call(name string, arguments []any, function func(name C.text, values *C.nvgt_value, count C.size_t, result *C.nvgt_value) C.nvgt_result) (any, error) {
	e.releaseAbandoned()
	values, err := newValues(arguments...)
	if err != nil {
		return nil, err
	}
	defer values.free()
	result := emptyValue()
	defer result.free()
	if err := withTexts(func(t []C.text) C.nvgt_result {
		return function(t[0], values.pointer(), C.size_t(len(arguments)), result.pointer())
	}, name); err != nil {
		return nil, err
	}
	if err := values.update(e, arguments); err != nil {
		return nil, err
	}
	return readValue(e, &result.values[0])
}
func (e *Engine) get(name string, function func(name C.text, value *C.nvgt_value) C.nvgt_result) (any, error) {
	value := emptyValue()
	defer value.free()
	if err := withTexts(func(t []C.text) C.nvgt_result { return function(t[0], value.pointer()) }, name); err != nil {
		return nil, err
	}
	return readValue(e, &value.values[0])
}
func (e *Engine) set(name string, x any, function func(name C.text, value *C.nvgt_value) C.nvgt_result) error {
	value, err := newValues(x)
	if err != nil {
		return err
	}
	defer value.free()
	return withTexts(func(t []C.text) C.nvgt_result { return function(t[0], value.pointer()) }, name)
}
func (e *Engine) create(script C.handle, class string, arguments []any) (*Object, error) {
	values, err := newValues(arguments...)
	if err != nil {
		return nil, err
	}
	defer values.free()
	var id C.handle
	if err := withTexts(func(t []C.text) C.nvgt_result {
		return C.go_object_create(e.id, script, t[0], values.pointer(), C.size_t(len(arguments)), &id)
	}, class); err != nil {
		return nil, err
	}
	object := newObject(e, id)
	return object, values.update(e, arguments)
}

// Script is a script that was loaded. It stays loaded until it's released or the engine is closed, even if the program forgets it.
type Script struct {
	engine   *Engine
	id       C.handle
	released bool
}

// Is returns whether both are the same script.
func (s *Script) Is(other *Script) bool { return other != nil && s.id == other.id }

// Release unloads the script. It fails with ErrInUse while the script is running. Main thread.
func (s *Script) Release() error {
	if s.released {
		return nil
	}
	err := check(func() C.nvgt_result { return C.go_script_release(s.id) })
	s.released = err == nil
	return err
}

// Run runs main() until it and all coroutines have ended, then on_exit(). A script with app_iterate() instead of main() is run until it ends. The arguments become ARGS. It returns the exit code. Main thread.
func (s *Script) Run(arguments ...string) (int, error) {
	var code C.int32_t
	err := withArray(arguments, func(array **C.char) C.nvgt_result {
		return C.go_script_run(s.id, array, C.size_t(len(arguments)), &code)
	})
	return int(code), err
}

// Start starts a script with app_iterate(), which is then run by the loop of the program. It calls app_init(), and returns whether the script continues, and otherwise its exit code. Main thread.
func (s *Script) Start(arguments ...string) (running bool, exitCode int, err error) {
	var r, code C.int32_t
	err = withArray(arguments, func(array **C.char) C.nvgt_result {
		return C.go_script_start(s.id, array, C.size_t(len(arguments)), &r, &code)
	})
	return r != 0, int(code), err
}

// Iterate processes events, continues coroutines and calls app_iterate() once. Use it instead of [Engine.Update] after [Script.Start]. It returns the same as that. Main thread.
func (s *Script) Iterate() (running bool, exitCode int, err error) {
	var r, code C.int32_t
	err = check(func() C.nvgt_result { return C.go_script_iterate(s.id, &r, &code) })
	return r != 0, int(code), err
}

// Stop ends a script early that was started with [Script.Start], and returns its exit code. Main thread.
func (s *Script) Stop() (int, error) {
	var code C.int32_t
	err := check(func() C.nvgt_result { return C.go_script_stop(s.id, &code) })
	return int(code), err
}

// withArray calls a function with an array of strings, in memory of C as it holds pointers.
func withArray(strings []string, function func(array **C.char) C.nvgt_result) error {
	return withTexts(func(t []C.text) C.nvgt_result {
		array := newArray(len(t))
		defer freeArray(array)
		copy(unsafe.Slice(array, len(t)), *(*[]*C.char)(unsafe.Pointer(&t)))
		return function(array)
	}, strings...)
}

// Execute compiles and executes statements. The type can be empty if they return nothing: script.Execute("return health * 2;", "int"). Main thread.
func (s *Script) Execute(code, returnType string) (any, error) {
	if returnType == "" {
		returnType = "void"
	}
	value := emptyValue()
	defer value.free()
	if err := withTexts(func(t []C.text) C.nvgt_result { return C.go_script_execute(s.id, t[0], t[1], value.pointer()) }, code, returnType); err != nil {
		return nil, err
	}
	return readValue(s.engine, &value.values[0])
}

// Call calls a function. Give its declaration instead of the name if several suit the arguments. If parameters are declared as &out or &inout, pass a slice, as in Call("f", arguments...), in which their new values are stored.
func (s *Script) Call(function string, arguments ...any) (any, error) {
	return s.engine.call(function, arguments, func(name C.text, values *C.nvgt_value, count C.size_t, result *C.nvgt_value) C.nvgt_result {
		return C.go_script_call(s.id, name, values, count, result)
	})
}

// Get returns a global variable.
func (s *Script) Get(name string) (any, error) {
	return s.engine.get(name, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_script_get_global(s.id, name, value) })
}

// Set changes a global variable.
func (s *Script) Set(name string, value any) error {
	return s.engine.set(name, value, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_script_set_global(s.id, name, value) })
}

// Create creates an object of a class of this script or of NVGT.
func (s *Script) Create(class string, arguments ...any) (*Object, error) {
	return s.engine.create(s.id, class, arguments)
}
