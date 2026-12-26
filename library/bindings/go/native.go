// Package nvgt uses NVGT from Go, through the functions of library/nvgt_library.h.
//
// # Values
//
// Arguments can be nil, a bool, any integer or floating point number, a string, a []byte or an [Object]. Results are nil, or of the type bool, int64, uint64, float64, string or *[Object]. A string can hold any bytes, but normally is UTF-8.
//
// # Threads
//
// The thread that creates the engine is the main thread, and [New] locks the goroutine to it with [runtime.LockOSThread] until the engine is closed. Functions that say "main thread" can only be used by this goroutine, all others by any. Nothing protects the variables of a script from being used by several goroutines at once.
//
// If scripts show windows on macOS, the engine must be created by the main goroutine, after an init function has called runtime.LockOSThread.
package nvgt

// #cgo CFLAGS: -I${SRCDIR}/../..
// #cgo linux LDFLAGS: -ldl
// #include <stdlib.h>
// #include "native.h"
import "C"

import (
	"errors"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"runtime"
	"runtime/cgo"
	"strings"
	"sync"
	"unsafe"
)

// ErrorCode is the reason of an error. Those below 1000 are the same as the ones that get_last_error() returns in scripts.
type ErrorCode int32

const (
	ErrCanceled         ErrorCode = -12
	ErrUnknown          ErrorCode = 1
	ErrInvalidArgument  ErrorCode = 2
	ErrInvalidState     ErrorCode = 3
	ErrNotSupported     ErrorCode = 4
	ErrOutOfMemory      ErrorCode = 5
	ErrNotFound         ErrorCode = 6
	ErrAlreadyExists    ErrorCode = 7
	ErrAccessDenied     ErrorCode = 8
	ErrInUse            ErrorCode = 9
	ErrNotEmpty         ErrorCode = 10
	ErrInvalidPath      ErrorCode = 11
	ErrDiskFull         ErrorCode = 12
	ErrRead             ErrorCode = 13
	ErrWrite            ErrorCode = 14
	ErrInvalidData      ErrorCode = 15
	ErrDecryption       ErrorCode = 16
	ErrTimeout          ErrorCode = 17
	ErrHostNotFound     ErrorCode = 18
	ErrConnectionFailed ErrorCode = 19
	ErrConnectionLost   ErrorCode = 20
	ErrTLS              ErrorCode = 21
	ErrNetwork          ErrorCode = 22
	ErrAudioDevice      ErrorCode = 23
	ErrInvalidHandle    ErrorCode = 1000 // A script, an object or the engine was already released.
	ErrCompilation      ErrorCode = 1001 // The message holds the messages of the compiler.
	ErrException        ErrorCode = 1002 // A script threw an exception that it didn't catch. The message tells where.
	ErrExited           ErrorCode = 1003 // The script called exit(), see Error.ExitCode.
)

func (c ErrorCode) Error() string { return fmt.Sprintf("NVGT error %d", int32(c)) }

// Error is an error of the library or of a script. Use errors.Is(err, nvgt.ErrNotFound) to check for a code. A function that scripts call can return one to choose the code that get_last_error() returns in the script.
type Error struct {
	Code     ErrorCode
	Message  string
	ExitCode int // What the script gave to exit(), if the code is ErrExited.
}

func (e *Error) Error() string { return e.Message }
func (e *Error) Unwrap() error { return e.Code }

func fail(code ErrorCode, format string, arguments ...any) error {
	return &Error{Code: code, Message: fmt.Sprintf(format, arguments...)}
}

// check calls a function of the library and returns its last error if it fails. That belongs to the thread, on which the goroutine must stay in the meantime.
func check(function func() C.nvgt_result) error {
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()
	result := function()
	if result == 0 {
		return nil
	}
	err := &Error{Code: ErrorCode(result), Message: C.GoString(C.go_get_last_error_text())}
	if err.Code == ErrExited {
		err.ExitCode = int(C.go_get_exit_code())
	}
	return err
}

var library struct {
	sync.Mutex
	loaded bool
}

// Load loads the library from a path. It must be called before anything else is used. Otherwise [New] loads the one whose path is in the environment variable NVGT_LIBRARY, or else the one beside the program or in the folders that the system searches. It can't be unloaded.
func Load(path string) error {
	library.Lock()
	defer library.Unlock()
	if library.loaded {
		return fail(ErrAlreadyExists, "the library was already loaded")
	}
	return load(path, true)
}
func load(path string, isFile bool) error {
	if isFile {
		absolute, err := filepath.Abs(path)
		if err != nil {
			return err
		}
		path = absolute
	}
	var texts texts
	defer texts.free()
	flag := C.int(0)
	if isFile {
		flag = 1
	}
	name := texts.add(path)
	if texts.err != nil {
		return texts.err
	}
	if message := C.go_load(name, flag); message != nil {
		defer C.free(unsafe.Pointer(message))
		return fail(ErrNotFound, "unable to load the library: %s", C.GoString(message))
	}
	library.loaded = true
	return nil
}
func loadDefault() error {
	library.Lock()
	defer library.Unlock()
	if library.loaded {
		return nil
	}
	if path := os.Getenv("NVGT_LIBRARY"); path != "" {
		return load(path, true)
	}
	name := map[string]string{"windows": "nvgt.dll", "darwin": "libnvgt.dylib"}[runtime.GOOS]
	if name == "" {
		name = "libnvgt.so"
	}
	if program, err := os.Executable(); err == nil {
		beside := filepath.Join(filepath.Dir(program), name)
		if _, err := os.Stat(beside); err == nil {
			return load(beside, true)
		}
	}
	return load(name, false)
}

// texts are strings for C, which can't hold null characters.
type texts struct {
	pointers []unsafe.Pointer
	err      error
}

func (t *texts) add(s string) C.text {
	if strings.IndexByte(s, 0) >= 0 {
		t.err = fail(ErrInvalidArgument, "the text must not contain a null character")
		return nil
	}
	p := C.CString(s)
	t.pointers = append(t.pointers, unsafe.Pointer(p))
	return p
}
func (t *texts) free() {
	for _, p := range t.pointers {
		C.free(p)
	}
}

// rawValue is nvgt_value, whose union Go only knows as bytes.
type rawValue struct {
	kind   uint32
	flags  uint32
	length uint64
	bits   uint64
}

func init() {
	if unsafe.Sizeof(rawValue{}) != unsafe.Sizeof(C.nvgt_value{}) {
		panic("nvgt: unexpected size of nvgt_value")
	}
}

// reference is implemented by Object and everything that contains one.
type reference interface{ object() *Object }

// rawValues is an array for the library, in memory of C, because the library stores pointers in it.
type rawValues struct {
	values []rawValue
	given  []rawValue // Tells which ones the library has replaced.
	texts  []unsafe.Pointer
	keep   []any
}

func newValues(arguments ...any) (*rawValues, error) {
	v := &rawValues{keep: arguments}
	size := C.size_t(unsafe.Sizeof(rawValue{}))
	memory := C.calloc(C.size_t(len(arguments)+1), size)
	if memory == nil {
		panic("nvgt: out of memory")
	}
	v.values = unsafe.Slice((*rawValue)(memory), len(arguments)+1)[:len(arguments)]
	for i, x := range arguments {
		if err := v.write(&v.values[i], x); err != nil {
			v.free()
			return nil, err
		}
	}
	v.given = append(v.given, v.values...)
	return v, nil
}
func emptyValue() *rawValues {
	v, _ := newValues(nil)
	return v
}
func (v *rawValues) pointer() *C.nvgt_value {
	return (*C.nvgt_value)(unsafe.Pointer(unsafe.SliceData(v.values)))
}
func (v *rawValues) write(raw *rawValue, x any) error {
	signed := func(n int64) { *raw = rawValue{kind: C.NVGT_TYPE_INT, bits: uint64(n)} }
	unsigned := func(n uint64) { *raw = rawValue{kind: C.NVGT_TYPE_UINT, bits: n} }
	bytes := func(length int, pointer unsafe.Pointer) {
		v.texts = append(v.texts, pointer)
		*raw = rawValue{kind: C.NVGT_TYPE_STRING, length: uint64(length), bits: uint64(uintptr(pointer))}
	}
	switch x := x.(type) {
	case nil:
	case bool:
		raw.kind = C.NVGT_TYPE_BOOL
		if x {
			raw.bits = 1
		}
	case int:
		signed(int64(x))
	case int8:
		signed(int64(x))
	case int16:
		signed(int64(x))
	case int32:
		signed(int64(x))
	case int64:
		signed(x)
	case uint:
		unsigned(uint64(x))
	case uint8:
		unsigned(uint64(x))
	case uint16:
		unsigned(uint64(x))
	case uint32:
		unsigned(uint64(x))
	case uint64:
		unsigned(x)
	case float32:
		*raw = rawValue{kind: C.NVGT_TYPE_FLOAT, bits: math.Float64bits(float64(x))}
	case float64:
		*raw = rawValue{kind: C.NVGT_TYPE_FLOAT, bits: math.Float64bits(x)}
	case string:
		bytes(len(x), unsafe.Pointer(C.CString(x))) // Copies all bytes and adds a 0.
	case []byte:
		bytes(len(x), unsafe.Pointer(C.CString(string(x))))
	case reference:
		o := x.object()
		if o == nil {
			return nil
		}
		*raw = rawValue{kind: C.NVGT_TYPE_OBJECT, bits: uint64(o.id())}
	default:
		return fail(ErrInvalidArgument, "scripts don't understand values of the type %T", x)
	}
	return nil
}

// readValue copies a value that stays the property of the library.
func readValue(engine *Engine, raw *rawValue) (any, error) {
	switch raw.kind {
	case C.NVGT_TYPE_NULL:
		return nil, nil
	case C.NVGT_TYPE_BOOL:
		return raw.bits != 0, nil
	case C.NVGT_TYPE_INT:
		return int64(raw.bits), nil
	case C.NVGT_TYPE_UINT:
		return raw.bits, nil
	case C.NVGT_TYPE_FLOAT:
		return math.Float64frombits(raw.bits), nil
	case C.NVGT_TYPE_STRING:
		text := *(**byte)(unsafe.Pointer(&raw.bits))
		return string(unsafe.Slice(text, raw.length)), nil
	case C.NVGT_TYPE_OBJECT:
		copied := emptyValue()
		defer copied.free()
		if err := check(func() C.nvgt_result { return C.go_value_copy(copied.pointer(), (*C.nvgt_value)(unsafe.Pointer(raw))) }); err != nil {
			return nil, err
		}
		id := copied.values[0].bits
		copied.values[0] = rawValue{} // Now belongs to the object.
		return newObject(engine, C.handle(id)), nil
	}
	return nil, fail(ErrNotSupported, "the library returned a value of an unknown type")
}

// update stores the values that the library has replaced in the arguments.
func (v *rawValues) update(engine *Engine, arguments []any) error {
	for i := range v.values {
		if v.values[i] == v.given[i] {
			continue
		}
		x, err := readValue(engine, &v.values[i])
		if err != nil {
			return err
		}
		arguments[i] = x
	}
	return nil
}

// free clears the values, which does nothing to those that belong to the program.
func (v *rawValues) free() {
	for i := range v.values {
		C.go_value_clear((*C.nvgt_value)(unsafe.Pointer(&v.values[i])))
	}
	for _, p := range v.texts {
		C.free(p)
	}
	C.free(unsafe.Pointer(unsafe.SliceData(v.values)))
	runtime.KeepAlive(v.keep)
}

// getValue calls a function that stores a value.
func getValue(engine *Engine, function func(value *C.nvgt_value) C.nvgt_result) (any, error) {
	v := emptyValue()
	defer v.free()
	if err := check(func() C.nvgt_result { return function(v.pointer()) }); err != nil {
		return nil, err
	}
	return readValue(engine, &v.values[0])
}
func getString(function func(value *C.nvgt_value) C.nvgt_result) (string, error) {
	x, err := getValue(nil, function) // Only objects need the engine.
	s, _ := x.(string)
	return s, err
}

type hostFunction struct {
	engine   *Engine
	function Function
}

func (h *hostFunction) call(raw []rawValue, result *C.nvgt_value) (err error) {
	defer func() {
		if p := recover(); p != nil { // A panic must not reach the library.
			err = fail(ErrUnknown, "%v", p)
		}
	}()
	arguments := make([]any, len(raw))
	for i := range raw {
		x, err := readValue(h.engine, &raw[i])
		if err != nil {
			return err
		}
		if o, ok := x.(*Object); ok {
			defer o.Release()
		}
		arguments[i] = x
	}
	given := append([]any(nil), arguments...)
	x, err := h.function(arguments)
	if err != nil {
		return err
	}
	if err := giveValue(result, x); err != nil {
		return err
	}
	for i := range raw {
		if _, isBytes := arguments[i].([]byte); !isBytes && arguments[i] == given[i] {
			continue
		}
		changed := emptyValue()
		if err := giveValue(changed.pointer(), arguments[i]); err != nil {
			changed.free()
			return err
		}
		C.go_value_clear((*C.nvgt_value)(unsafe.Pointer(&raw[i])))
		raw[i] = changed.values[0]
		changed.values[0] = rawValue{}
		changed.free()
	}
	return nil
}

// giveValue stores a copy that belongs to the library.
func giveValue(target *C.nvgt_value, x any) error {
	v, err := newValues(x)
	if err != nil {
		return err
	}
	defer v.free()
	return check(func() C.nvgt_result { return C.go_value_copy(target, v.pointer()) })
}

//export nvgtGoCall
func nvgtGoCall(user C.uintptr_t, arguments *C.nvgt_value, count C.size_t, result *C.nvgt_value) C.int32_t {
	err := cgo.Handle(user).Value().(*hostFunction).call(unsafe.Slice((*rawValue)(unsafe.Pointer(arguments)), int(count)), result)
	if err == nil {
		return 0
	}
	code := ErrUnknown
	if e := (*Error)(nil); errors.As(err, &e) && e.Code != 0 {
		code = e.Code
	}
	message := C.CString(strings.ReplaceAll(err.Error(), "\x00", " "))
	defer C.free(unsafe.Pointer(message))
	C.go_set_error(C.int32_t(code), message)
	return C.int32_t(code)
}

//export nvgtGoLog
func nvgtGoLog(user C.uintptr_t, level C.int32_t, message *C.char) {
	defer func() { _ = recover() }() // There is nobody to tell.
	cgo.Handle(user).Value().(func(LogLevel, string))(LogLevel(level), C.GoString(message))
}
