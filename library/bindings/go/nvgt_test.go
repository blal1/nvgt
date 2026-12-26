// Tests the binding for Go without any sound, speech or window. The environment variable NVGT_LIBRARY must be the path of the library.
// AI-generated.
package nvgt

import (
	"bytes"
	"encoding/binary"
	"errors"
	"math"
	"os"
	"path/filepath"
	"reflect"
	"runtime"
	"strings"
	"sync"
	"sync/atomic"
	"testing"
	"time"
)

const unicode = "déjà vu 日本語 \U0001f600"

var logged []string

func newEngine(t *testing.T) *Engine {
	t.Helper()
	e, err := New(func(level LogLevel, message string) {
		logged = append(logged, message)
		if level == LogError {
			panic("this must be ignored")
		}
	})
	ok(t, err)
	audio, err := e.NewAudioEngine(NoDevice, 44100, 2)
	ok(t, err)
	ok(t, audio.SetDefault()) // So that nothing opens a sound device.
	audio.Release()
	t.Cleanup(func() { ok(t, e.Close()) })
	return e
}
func ok(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}
func isTrue(t *testing.T, success bool) {
	t.Helper()
	if !success {
		t.Error("failed")
	}
}

// equal checks the result of a call: equal(t, 5)(script.Call("add", 2, 3))
func equal(t *testing.T, expected any) func(actual any, err error) {
	t.Helper()
	return func(actual any, err error) {
		t.Helper()
		if err != nil {
			t.Error(err)
			return
		}
		if n, isInt := expected.(int); isInt {
			expected = int64(n)
		}
		if !reflect.DeepEqual(actual, expected) {
			t.Errorf("%v (%T) instead of %v (%T)", actual, actual, expected, expected)
		}
	}
}
func fails(t *testing.T, code ErrorCode, err error) *Error {
	t.Helper()
	var e *Error
	if !errors.As(err, &e) || !errors.Is(err, code) || e.Message == "" {
		t.Fatalf("%#v instead of %v", err, code)
	}
	return e
}
func second(_ any, err error) error { return err }
func compile(t *testing.T, e *Engine, code string) *Script {
	t.Helper()
	s, err := e.Compile("test", code)
	ok(t, err)
	return s
}

func TestValues(t *testing.T) {
	e := newEngine(t)
	s := compile(t, e, `
		int health = 10; string text = "abc"; const int fixed = 4;
		int add(int a, int b = fixed * 2) { return a + b; }
		string twice(const string&in x) { return x + x; }
		string over(int x) { return "int"; } string over(double x) { return "double"; } string over(const string&in x) { return "string"; } string over(bool x) { return "bool"; } string over(dictionary@ x) { return x is null ? "null" : "object"; }
		uint8 small(uint8 x) { return x; } uint64 big(uint64 x) { return x; } int64 negative(int64 x) { return -x; } float half(float x) { return x / 2; } bool invert(bool x) { return !x; }
		void outs(int&out a, string&out b, dictionary@&out c, double&inout d, string&inout e, int f) { a = 6; b = "out"; @c = dictionary = {{"k", 8}}; d *= 2; e += "!"; }
		void nothing() {}`)
	equal(t, 5)(s.Call("add", 2, 3))
	equal(t, 10)(s.Call("add", 2))
	equal(t, -1)(s.Call("int add(int, int)", uint8(2), int16(-3)))
	equal(t, unicode+unicode)(s.Call("twice", unicode))
	equal(t, "")(s.Call("twice", ""))
	equal(t, "a\x00\xffa\x00\xff")(s.Call("twice", "a\x00\xff"))
	equal(t, "abab")(s.Call("twice", []byte("ab")))
	for _, x := range [][2]any{{1, "int"}, {1.5, "double"}, {"1", "string"}, {true, "bool"}, {nil, "null"}, {(*Object)(nil), "null"}} {
		equal(t, x[1])(s.Call("over", x[0]))
	}
	equal(t, uint64(255))(s.Call("small", 255))
	fails(t, ErrInvalidArgument, second(s.Call("small", 256)))
	fails(t, ErrInvalidArgument, second(s.Call("small", struct{}{})))
	equal(t, uint64(math.MaxUint64))(s.Call("big", uint64(math.MaxUint64)))
	equal(t, -math.MaxInt64)(s.Call("negative", math.MaxInt64))
	equal(t, 0.25)(s.Call("half", float32(0.5)))
	equal(t, false)(s.Call("invert", true))
	equal(t, nil)(s.Call("nothing"))

	values := []any{nil, nil, nil, 1.5, "in", 5}
	equal(t, nil)(s.Call("outs", values...))
	dictionary := values[2].(*Object)
	values[2] = nil
	isTrue(t, reflect.DeepEqual(values, []any{int64(6), "out", nil, 3.0, "in!", 5}))
	equal(t, true)(dictionary.Call("exists", "k"))

	ok(t, s.Set("text", unicode))
	equal(t, unicode)(s.Get("text"))
	equal(t, 28)(s.Execute("health += 4; return health * 2;", "int"))
	equal(t, nil)(s.Execute("health = 3;", ""))
	equal(t, 3)(s.Get("health"))
	fails(t, ErrAccessDenied, s.Set("fixed", 1))
	fails(t, ErrInvalidArgument, second(s.Call("add\x00", 1)))
	equal(t, false)(e.Get("SCRIPT_COMPILED"))
	ok(t, second(e.Call("ticks")))
}

func TestErrors(t *testing.T) {
	e := newEngine(t)
	_, err := e.Compile("broken", "int f() { return undefined_name; }")
	isTrue(t, strings.Contains(fails(t, ErrCompilation, err).Message, "undefined_name"))
	s := compile(t, e, "void fail(const string&in x) { throw(x); } void quit(int x) { exit(x); }")
	isTrue(t, strings.Contains(fails(t, ErrException, second(s.Call("fail", unicode))).Message, unicode))
	fails(t, ErrNotFound, second(s.Call("missing")))
	_, err = e.Load("this file doesn't exist.nvgt")
	fails(t, ErrNotFound, err)
	isTrue(t, fails(t, ErrExited, second(s.Call("quit", 21))).ExitCode == 21)
	ok(t, s.Release())
	ok(t, s.Release())
	fails(t, ErrInvalidHandle, second(s.Call("quit", 1)))
	fails(t, ErrAlreadyExists, Load("other"))
}

func TestCallbacks(t *testing.T) {
	e := newEngine(t)
	var s *Script
	var kept, lost *Object
	register := func(declaration string, f Function) { ok(t, e.Register(declaration, f)) }
	register("int game::twice(int x)", func(a []any) (any, error) { return a[0].(int64) * 2, nil })
	register("string echo(const string&in x)", func(a []any) (any, error) { return a[0], nil })
	register("void fail(const string&in x)", func(a []any) (any, error) { return nil, errors.New("no " + a[0].(string)) })
	register("void fail_with_code()", func(a []any) (any, error) { return nil, &Error{Code: ErrTimeout, Message: "too late"} })
	register("void panics()", func(a []any) (any, error) { panic("panic now") })
	register("int wrong()", func(a []any) (any, error) { return "not a number", nil })
	register("string join(const string&in a, string&inout b, int&out c)", func(a []any) (any, error) {
		result := a[0].(string) + "+" + a[1].(string)
		a[1], a[2] = []byte("changed"), 5
		return result, nil
	})
	register("dictionary@ change(dictionary@ d)", func(a []any) (any, error) {
		if a[0] == nil {
			return nil, nil
		}
		lost = a[0].(*Object)
		var err error
		if kept, err = lost.Duplicate(); err != nil {
			return nil, err
		}
		_, err = lost.Call("set", "added", 5)
		return lost, err
	})
	register("void nested(const string&in name)", func(a []any) (any, error) { return s.Call(a[0].(string)) })
	fails(t, ErrAlreadyExists, e.Register("int wrong()", func(a []any) (any, error) { return 0, nil }))
	fails(t, ErrInvalidArgument, e.Register("nonsense", func(a []any) (any, error) { return 0, nil }))
	fails(t, ErrInvalidArgument, e.Register("void f()", nil))
	s = compile(t, e, `
		int doubled(int x) { return game::twice(x); }
		string e(const string&in x) { return echo(x); }
		void uncaught() { fail("way"); }
		string caught() { try { fail("1"); } catch { return get_exception_info(); } return ""; }
		string code() { try { fail_with_code(); } catch { return get_exception_info() + get_last_error(); } return ""; }
		string panicking() { try { panics(); } catch { return get_exception_info(); } return ""; }
		void bad() { wrong(); }
		string joined() { string s = "b"; int o; string r = join("a", s, o); return r + s + o; }
		int objects() { dictionary d; dictionary@ e = change(d); return int(d["added"]) + (e is d ? 1 : 0) + (change(null) is null ? 10 : 0); }
		void leave() { exit(33); } void leave_nested() { nested("leave"); }`)
	for i := range 3 { // The functions must survive a collection.
		runtime.GC()
		equal(t, i*2)(s.Call("doubled", i))
	}
	equal(t, "\xff\x00")(s.Call("e", "\xff\x00"))
	isTrue(t, strings.Contains(fails(t, ErrException, second(s.Call("uncaught"))).Message, "no way"))
	equal(t, "no 1")(s.Call("caught"))
	equal(t, "too late17")(s.Call("code"))
	equal(t, "panic now")(s.Call("panicking"))
	isTrue(t, strings.Contains(fails(t, ErrException, second(s.Call("bad"))).Message, "wrong"))
	equal(t, "a+bchanged5")(s.Call("joined"))
	equal(t, 16)(s.Call("objects"))
	fails(t, ErrInvalidHandle, second(lost.Call("get_size")))
	equal(t, true)(kept.Call("exists", "added"))
	isTrue(t, fails(t, ErrExited, second(s.Call("leave_nested"))).ExitCode == 33)
}

func TestObjects(t *testing.T) {
	e := newEngine(t)
	s := compile(t, e, `
		int alive = 0;
		class thing { int x = 1; string name; thing(int x, const string&in name = "default") { this.x = x; this.name = name; alive++; } ~thing() { alive--; } int twice() { return x * 2; } }
		int sum(array<int>@ a) { int r = 0; for (uint i = 0; i < a.length(); i++) r += a[i]; return r; }
		sound s; sound@ get() { return s; }`)
	thing, err := s.Create("thing", 5)
	ok(t, err)
	equal(t, 10)(thing.Call("twice"))
	equal(t, "default")(thing.Get("name"))
	ok(t, thing.Set("x", 7))
	class, err := thing.Class()
	equal(t, "thing")(class, err)
	other, err := thing.Duplicate()
	ok(t, err)
	thing.Release()
	thing.Release()
	fails(t, ErrInvalidHandle, second(thing.Call("twice")))
	equal(t, 1)(s.Get("alive"))
	equal(t, 7)(other.Get("x"))
	other.Release()
	equal(t, 0)(s.Get("alive"))
	numbers, err := e.Create("array<int>", 3)
	ok(t, err)
	ok(t, second(numbers.Call("insert_last", 4)))
	equal(t, 4)(s.Call("sum", numbers))
	fails(t, ErrNotFound, second(e.Create("missing")))
	x, err := s.Call("get")
	ok(t, err)
	playing, err := (&Sound{Mixer{x.(*Object)}}).Playing()
	equal(t, false)(playing, err)

	// Objects that nobody releases
	forget := func() {
		for range 100 {
			ok(t, second(s.Create("thing", 1)))
		}
	}
	forget()
	for range 50 {
		runtime.GC()
		time.Sleep(10 * time.Millisecond)
		ok(t, second(e.Update()))
		if n, _ := s.Get("alive"); n == int64(0) {
			break
		}
	}
	equal(t, 0)(s.Get("alive"))
	forget() // These outlive the engine.
}

func TestThreads(t *testing.T) {
	e := newEngine(t)
	ok(t, e.Register("int twice(int x)", func(a []any) (any, error) { return a[0].(int64) * 2, nil }))
	var onMain atomic.Int32
	onMain.Store(-1)
	ok(t, e.Register("void here()", func(a []any) (any, error) {
		_, err := e.Compile("a", "")
		if errors.Is(err, ErrInvalidState) {
			onMain.Store(0)
		}
		return nil, nil
	}))
	s := compile(t, e, "int f(int x) { return twice(x) + 1; } void fail(const string&in x) { throw(x); } void forever() { while (true) wait(1); } int child() { here(); return 3; } int g() { async<int> a(child); return a.value; }")
	var wrong atomic.Int32
	var group sync.WaitGroup
	for n := range 16 {
		group.Add(1)
		go func() {
			defer group.Done()
			text := strings.Repeat("x", n+1) + "."
			for i := range 200 {
				if x, err := s.Call("f", i); err != nil || x != int64(i*2+1) {
					wrong.Add(1)
				}
				if err := second(s.Call("fail", text)); err == nil || !strings.Contains(err.Error(), text) || strings.Contains(err.Error(), "x"+text) { // The error of this goroutine and not that of another.
					wrong.Add(1)
				}
			}
		}()
	}
	group.Wait()
	isTrue(t, wrong.Load() == 0)
	equal(t, 3)(s.Call("g"))
	isTrue(t, onMain.Load() == 0)
	result := make(chan error, 1)
	go func() { result <- second(s.Call("forever")) }()
	select {
	case err := <-result:
		t.Fatal("this must not return", err)
	case <-time.After(300 * time.Millisecond):
	}
	ok(t, e.Close()) // Aborts the call that would never return.
	fails(t, ErrCanceled, <-result)
}

func TestRun(t *testing.T) {
	e := newEngine(t)
	s := compile(t, e, "int n = 0; void co(dictionary@ d) { n += 10; yield(); n += 10; } int main() { create_coroutine(co, null); yield(); yield(); yield(); if (ARGS.length() == 3) n += ARGS[2].length(); return n; }")
	code, err := s.Run("one", "é")
	isTrue(t, code == 22 && err == nil)
	code, err = s.Run()
	isTrue(t, code == 42 && err == nil)
	_, err = s.Run("a\x00b")
	fails(t, ErrInvalidArgument, err)
	_, err = compile(t, e, `void main() { throw("main failed"); }`).Run()
	isTrue(t, strings.Contains(fails(t, ErrException, err).Message, "main failed"))
	folder := t.TempDir()
	sub, main := filepath.Join(folder, unicode), filepath.Join(folder, "main.nvgt")
	ok(t, os.Mkdir(sub, 0o755))
	ok(t, os.WriteFile(filepath.Join(sub, "other.nvgt"), []byte("int from_other() { return 5; }"), 0o644))
	ok(t, os.WriteFile(main, []byte("#include \"other.nvgt\"\nint main() { return from_other() * 6; }"), 0o644))
	_, err = e.Load(main)
	fails(t, ErrCompilation, err)
	ok(t, e.AddIncludeDirectory(sub))
	s, err = e.Load(main)
	ok(t, err)
	code, err = s.Run()
	isTrue(t, code == 30 && err == nil)
}

func TestReferences(t *testing.T) {
	e := newEngine(t)
	score, err := e.NewVariable("int", 5)
	ok(t, err)
	name, err := e.NewVariable("string", unicode)
	ok(t, err)
	ok(t, e.Register("int& score()", func(a []any) (any, error) { return score, nil }))
	ok(t, e.Register("string& name()", func(a []any) (any, error) { return name, nil }))
	s := compile(t, e, "int f() { score() += 2; name() += '!'; return score(); }")
	equal(t, 7)(s.Call("f"))
	equal(t, 7)(score.Value())
	equal(t, unicode+"!")(name.Value())
	ok(t, score.SetValue(40))
	equal(t, 42)(s.Call("f"))
	fails(t, ErrInvalidArgument, score.SetValue("text"))
	fails(t, ErrInvalidArgument, second(score.Call("f")))
	empty, err := e.NewVariable("bool", nil)
	ok(t, err)
	equal(t, false)(empty.Value())
}

func TestAnyType(t *testing.T) {
	e := newEngine(t)
	var seen []any
	ok(t, e.Register("void see(const ?&in x)", func(a []any) (any, error) {
		name, err := ArgumentType(0)
		seen = append(seen, a[0], name)
		return nil, err
	}))
	ok(t, e.Register("void fill(?&out x)", func(a []any) (any, error) {
		name, err := ArgumentType(0)
		a[0] = 5
		if name == "string" {
			a[0] = unicode
		}
		return nil, err
	}))
	equal(t, unicode+"5")(compile(t, e, "string f() { see(1); see(0.5f); see('a'); see(true); int i; string s; fill(i); fill(s); return s + i; }").Call("f"))
	isTrue(t, reflect.DeepEqual(seen, []any{int64(1), "int", 0.5, "float", "a", "string", true, "bool"}))
	_, err := ArgumentType(0)
	isTrue(t, err != nil)
}

func TestLimitedScripts(t *testing.T) {
	e := newEngine(t)
	var callers []*Script
	ok(t, e.Register("int secret()", func(a []any) (any, error) {
		caller, err := e.CallingScript()
		callers = append(callers, caller)
		return 5, err
	}))
	ok(t, e.Register("int allowed()", func(a []any) (any, error) { return 6, nil }))
	first := compile(t, e, "int early = secret(); int f() { return secret(); }")
	second := compile(t, e, "int f() { return secret(); } int g() { async<int> a(secret); a.wait(); return a.failed ? 1 : 0; }")
	equal(t, 5)(second.Call("f"))
	equal(t, 5)(first.Call("f"))
	isTrue(t, len(callers) == 3 && callers[0].Is(first) && callers[1].Is(second) && callers[2].Is(first) && !first.Is(second))
	equal(t, 1)(second.Call("g"))
	_, err := e.CallingScript()
	fails(t, ErrInvalidState, err)
	ok(t, e.SetScriptPermissions("group:core", "allowed"))
	_, err = e.Compile("a", "int f() { return secret(); }")
	isTrue(t, strings.Contains(fails(t, ErrAccessDenied, err).Message, "secret"))
	_, err = e.Compile("a", "#include \"a.nvgt\"")
	fails(t, ErrAccessDenied, err)
	fails(t, ErrInvalidArgument, e.SetScriptPermissions("nonsense"))
	equal(t, 6)(compile(t, e, "int f() { return allowed(); }").Call("f"))
	ok(t, e.SetScriptPermissions())
	_, err = e.Compile("a", "int f() { return allowed(); }")
	fails(t, ErrAccessDenied, err)
	ok(t, e.RemoveScriptPermissions())
	equal(t, 5)(compile(t, e, "int f() { return secret(); }").Call("f"))
}

func TestApplicationCallbacks(t *testing.T) {
	e := newEngine(t)
	s := compile(t, e, "int n = 0; string state; string[] args; app_result app_init() { args = ARGS; n = 0; state = 'started'; return APP_CONTINUE; } bool app_iterate() { return ++n < 5; } void app_quit(app_result r) { state = 'result ' + int(r); }")
	running, _, err := s.Start("a", unicode)
	isTrue(t, running && err == nil)
	equal(t, unicode)(s.Execute("return args[2];", "string"))
	_, err = e.Update()
	fails(t, ErrInvalidState, err)
	count := 0
	for running {
		running, _, err = s.Iterate()
		ok(t, err)
		count++
	}
	isTrue(t, count == 5)
	equal(t, "result 1")(s.Get("state"))
	_, _, err = s.Iterate()
	fails(t, ErrInvalidState, err)
	_, _, err = s.Start()
	ok(t, err)
	code, err := s.Stop()
	isTrue(t, code == 0 && err == nil)
	code, err = s.Run()
	isTrue(t, code == 0 && err == nil)
	equal(t, 5)(s.Get("n"))
	failing := compile(t, e, "bool app_iterate() { throw('failed'); return true; }")
	_, _, err = failing.Start()
	ok(t, err)
	_, _, err = failing.Iterate()
	isTrue(t, strings.Contains(fails(t, ErrException, err).Message, "failed"))
	_, _, err = s.Start() // Left running when the engine is closed.
	ok(t, err)
}

func TestEngine(t *testing.T) {
	logged = nil
	e := newEngine(t)
	_, err := New(nil)
	fails(t, ErrAlreadyExists, err)
	s := compile(t, e, `int n = 0; void co(dictionary@ d) { for (int i = 0; i < 3; i++) { n++; yield(); } } void start() { create_coroutine(co, null); } void bad(dictionary@ d) { throw("lost"); } void start_bad() { create_coroutine(bad, null); }`)
	ok(t, second(s.Call("start")))
	for range 10 {
		n, err := e.Update()
		ok(t, err)
		if n == 0 {
			break
		}
	}
	equal(t, 3)(s.Get("n"))
	ok(t, second(s.Call("start_bad")))
	ok(t, second(e.Update()))
	isTrue(t, len(logged) == 1 && strings.Contains(logged[0], "lost"))
	_, err = e.Compile("a", "int f() { return 'a'; }")
	fails(t, ErrCompilation, err)
	ok(t, e.SetOption("scripting.use_character_literals", ""))
	equal(t, 97)(compile(t, e, "int f() { return 'a'; }").Call("f"))
	fails(t, ErrNotFound, e.LoadPlugin("missing"))
	_, err = e.ScreenReader()
	ok(t, err)
	left, err := e.Create("dictionary")
	ok(t, err)
	ok(t, e.Close())
	ok(t, e.Close())
	left.Release()
	fails(t, ErrInvalidHandle, second(s.Call("start")))
	_, err = e.Compile("a", "")
	fails(t, ErrInvalidHandle, err)
	for range 20 {
		next, err := New(nil)
		ok(t, err)
		ok(t, next.Register("int twice(int x)", func(a []any) (any, error) { return a[0].(int64) * 2, nil }))
		equal(t, 4)(compile(t, next, "int f() { return twice(2); }").Call("f"))
		ok(t, next.Close())
	}
}

func loudness(samples []float32, channel int) (sum float64) {
	for i := channel; i < len(samples); i += 2 {
		sum += math.Abs(float64(samples[i]))
	}
	return sum / float64(len(samples)/2)
}
func TestAudio(t *testing.T) {
	e := newEngine(t)
	audio, err := e.NewAudioEngine(NoDevice, 44100, 2)
	ok(t, err)
	sound, err := e.NewSound(audio)
	ok(t, err)
	fails(t, ErrInvalidState, sound.Play())
	tone := make([]float32, 44100)
	for i := range tone {
		tone[i] = float32(math.Sin(float64(i)*440*2*math.Pi/44100) * 0.5)
	}
	ok(t, sound.LoadPCM(tone, 44100, 1))
	ok(t, sound.Play())
	playing := func(expected bool) {
		t.Helper()
		x, err := sound.Playing()
		equal(t, expected)(x, err)
	}
	playing(true)
	block := make([]float32, 8192*2)
	read := func() {
		t.Helper()
		n, err := audio.Read(block)
		isTrue(t, n == 8192 && err == nil)
	}
	read()
	isTrue(t, loudness(block, 0) > 0.1)
	position, length, err := sound.Time()
	isTrue(t, err == nil && length == time.Second && position > 100*time.Millisecond && position < 250*time.Millisecond)
	_, err = audio.Read(block[:3])
	fails(t, ErrInvalidArgument, err)
	ok(t, audio.SetListener(0, &Vector{}, nil, nil))
	ok(t, sound.SetPosition(-5, 0, 0))
	read()
	read()
	isTrue(t, loudness(block, 0) > loudness(block, 1)*1.5)
	ok(t, audio.SetListener(0, &Vector{-10}, nil, nil))
	read()
	read()
	isTrue(t, loudness(block, 1) > loudness(block, 0)*1.5)
	ok(t, sound.Pause())
	playing(false)
	ok(t, sound.Seek(500*time.Millisecond))
	position, _, _ = sound.Time()
	isTrue(t, position == 500*time.Millisecond)
	ok(t, sound.PlayLooped())
	mixer, err := e.NewMixer(audio)
	ok(t, err)
	ok(t, sound.SetParent(mixer))
	ok(t, mixer.SetVolume(0))
	read()
	read()
	isTrue(t, loudness(block, 0)+loudness(block, 1) < 0.0002)
	playing(true)
	fails(t, ErrInvalidArgument, mixer.SetParent(&sound.Mixer))
	fails(t, ErrInvalidArgument, mixer.SetVolume(float32(math.NaN())))
	ok(t, errors.Join(sound.SetParent(nil), sound.SetPan(0), sound.SetPitch(2), sound.Stop()))
	playing(false)
	for _, samples := range []any{make([]int16, 882), make([]int32, 882), make([]uint8, 882)} {
		ok(t, sound.LoadPCM(samples, 44100, 1))
		_, length, _ = sound.Time()
		isTrue(t, length == 20*time.Millisecond)
	}
	fails(t, ErrInvalidArgument, sound.LoadPCM([]float64{0}, 44100, 1))
	fails(t, ErrInvalidArgument, (&Sound{*mixer}).Play())
}

func wave() []byte { // A tenth of a second of noise in a file of the format wav.
	var b bytes.Buffer
	write := func(x ...any) {
		for _, x := range x {
			_ = binary.Write(&b, binary.LittleEndian, x)
		}
	}
	write([]byte("RIFF"), int32(8856), []byte("WAVEfmt "), int32(16), int16(1), int16(1), int32(44100), int32(88200), int16(2), int16(16), []byte("data"), int32(8820))
	for i := range 4410 {
		write(int16(i*7919%20000 - 10000))
	}
	return b.Bytes()
}
func TestPacks(t *testing.T) {
	folder := t.TempDir()
	e := newEngine(t)
	data, file, path := wave(), filepath.Join(folder, unicode+".wav"), filepath.Join(folder, "test.dat")
	ok(t, os.WriteFile(file, data, 0o644))
	pack, err := e.CreatePack(path, "key")
	ok(t, err)
	ok(t, pack.AddFile(file, "noise.wav"))
	ok(t, pack.Add("text", []byte("a\x00b")))
	fails(t, ErrNotFound, pack.AddFile("missing", "x"))
	ok(t, pack.Close())
	fails(t, ErrInvalidState, pack.Close())
	pack, err = e.OpenPack(path, "key")
	ok(t, err)
	text, err := pack.Read("text")
	isTrue(t, err == nil && string(text) == "a\x00b")
	content, err := pack.Read("noise.wav")
	isTrue(t, err == nil && bytes.Equal(content, data))
	_, err = pack.Read("missing")
	fails(t, ErrNotFound, err)
	sound, err := e.NewSound(nil)
	ok(t, err)
	for _, load := range []func() error{
		func() error { return sound.Load("noise.wav", pack) }, func() error { return sound.Load(file, nil) }, func() error { return sound.LoadMemory(data) },
		func() error { return sound.Stream(file, nil) }, func() error { return sound.Stream("noise.wav", pack) },
	} {
		ok(t, load())
		_, length, err := sound.Time()
		isTrue(t, err == nil && length == 100*time.Millisecond)
	}
	isTrue(t, sound.LoadMemory([]byte("not a sound")) != nil)
	sound.Release()
	ok(t, pack.Close())
	_, err = e.OpenPack(path, "wrong")
	isTrue(t, err != nil)
	_, err = e.OpenPack(filepath.Join(folder, "missing.dat"), "")
	fails(t, ErrNotFound, err)
}
