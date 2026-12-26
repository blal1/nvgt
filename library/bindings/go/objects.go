package nvgt

// #include <stdlib.h>
// #include "native.h"
import "C"

import (
	"runtime"
	"sync/atomic"
	"time"
	"unsafe"
)

func freeText(p *C.char) { C.free(unsafe.Pointer(p)) }
func newArray(n int) **C.char {
	return (**C.char)(C.calloc(C.size_t(n+1), C.size_t(unsafe.Sizeof(uintptr(0)))))
}
func freeArray(array **C.char) { C.free(unsafe.Pointer(array)) }

// Object is a reference to an object of a script or of NVGT.
//
// Release it when it's no longer needed. References that are forgotten are released on the main thread, by the next [Engine.Update] or call after the garbage collector has found them.
type Object struct {
	engine *Engine
	handle *atomic.Uintptr // Separate from the object, so that it still exists when that has been collected.
}

func newObject(engine *Engine, id C.handle) *Object {
	o := &Object{engine, new(atomic.Uintptr)}
	o.handle.Store(uintptr(id))
	runtime.AddCleanup(o, func(handle *atomic.Uintptr) {
		if id := handle.Swap(0); id != 0 {
			engine.mutex.Lock()
			engine.abandoned = append(engine.abandoned, C.handle(id))
			engine.mutex.Unlock()
		}
	}, o.handle)
	return o
}
func (o *Object) object() *Object { return o }

// id returns 0 after a release, which the library refuses.
func (o *Object) id() C.handle {
	if o == nil {
		return 0
	}
	return C.handle(o.handle.Load())
}

// use calls a function with the handle, and keeps the object from being collected until then.
func (o *Object) use(function func(id C.handle) C.nvgt_result) error {
	defer runtime.KeepAlive(o)
	return check(func() C.nvgt_result { return function(o.id()) })
}
func (o *Object) useTexts(function func(id C.handle, t []C.text) C.nvgt_result, strings ...string) error {
	defer runtime.KeepAlive(o)
	return withTexts(func(t []C.text) C.nvgt_result { return function(o.id(), t) }, strings...)
}

// Release releases this reference. The object itself lives for as long as something else refers to it.
func (o *Object) Release() {
	if id := o.handle.Swap(0); id != 0 {
		C.go_object_release(C.handle(id)) // Only fails if the engine is gone, and the object with it.
	}
}

// Duplicate returns another reference to the same object, which is released separately.
func (o *Object) Duplicate() (*Object, error) {
	raw, err := newValues(o)
	if err != nil {
		return nil, err
	}
	defer raw.free()
	x, err := readValue(o.engine, &raw.values[0])
	if err != nil {
		return nil, err
	}
	return x.(*Object), nil
}

// Call calls a method, see [Script.Call].
func (o *Object) Call(method string, arguments ...any) (any, error) {
	defer runtime.KeepAlive(o)
	return o.engine.call(method, arguments, func(name C.text, values *C.nvgt_value, count C.size_t, result *C.nvgt_value) C.nvgt_result {
		return C.go_object_call(o.id(), name, values, count, result)
	})
}

// Get returns a property.
func (o *Object) Get(property string) (any, error) {
	defer runtime.KeepAlive(o)
	return o.engine.get(property, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_object_get(o.id(), name, value) })
}

// Set changes a property.
func (o *Object) Set(property string, value any) error {
	defer runtime.KeepAlive(o)
	return o.engine.set(property, value, func(name C.text, value *C.nvgt_value) C.nvgt_result { return C.go_object_set(o.id(), name, value) })
}

// Class returns the name of the class.
func (o *Object) Class() (string, error) {
	defer runtime.KeepAlive(o)
	return getString(func(v *C.nvgt_value) C.nvgt_result { return C.go_object_get_type(o.id(), v) })
}

// Variable is what a function must return that is declared to return a reference, such as int&. Scripts can read and change it.
//
// Create it once and return it as often as needed. The type can be that of a number or a boolean, an enumeration, "string", a value type such as "vector", or a handle such as "sound@". Of the methods of [Object], only Release and Duplicate work with it.
type Variable struct{ *Object }

// NewVariable creates a variable. nil is the default value of the type.
func (e *Engine) NewVariable(class string, value any) (*Variable, error) {
	raw, err := newValues(value)
	if err != nil {
		return nil, err
	}
	defer raw.free()
	var id C.handle
	if err := withTexts(func(t []C.text) C.nvgt_result { return C.go_variable_create(e.id, t[0], raw.pointer(), &id) }, class); err != nil {
		return nil, err
	}
	return &Variable{newObject(e, id)}, nil
}

// Value returns the current value.
func (v *Variable) Value() (any, error) {
	defer runtime.KeepAlive(v)
	return getValue(v.engine, func(value *C.nvgt_value) C.nvgt_result { return C.go_variable_get(v.id(), value) })
}

// SetValue changes the value.
func (v *Variable) SetValue(value any) error {
	raw, err := newValues(value)
	if err != nil {
		return err
	}
	defer raw.free()
	return v.use(func(id C.handle) C.nvgt_result { return C.go_variable_set(id, raw.pointer()) })
}

// AudioFlags tells how an audio engine works.
type AudioFlags uint32

const (
	DurationsInFrames    AudioFlags = 1
	NoAutoStart          AudioFlags = 2
	NoDevice             AudioFlags = 4 // Plays nothing by itself, the program fetches the output with AudioEngine.Read.
	NoClip               AudioFlags = 8
	PercentageAttributes AudioFlags = 16 // Volumes in decibels, pan and pitch in percent.
)

// AudioEngine is an object of the class audio_engine. For one that a script has returned, use &AudioEngine{object}, and the same for the next types.
type AudioEngine struct{ *Object }

// newOf creates an object of a class that has its own functions.
func (e *Engine) newOf(function func(id *C.handle) C.nvgt_result) (*Object, error) {
	var id C.handle
	if err := check(func() C.nvgt_result { return function(&id) }); err != nil {
		return nil, err
	}
	return newObject(e, id), nil
}

// NewAudioEngine creates an audio engine. 0 chooses the default rate or number of channels.
func (e *Engine) NewAudioEngine(flags AudioFlags, sampleRate, channels int) (*AudioEngine, error) {
	o, err := e.newOf(func(id *C.handle) C.nvgt_result {
		return C.go_audio_create(e.id, C.uint32_t(flags), C.int32_t(sampleRate), C.int32_t(channels), id)
	})
	if err != nil {
		return nil, err
	}
	return &AudioEngine{o}, nil
}

// SetDefault makes sounds of scripts use this audio engine from now on.
func (a *AudioEngine) SetDefault() error {
	return a.use(func(id C.handle) C.nvgt_result { return C.go_audio_set_default(id) })
}

// Read fetches the output of an engine without a device as interleaved samples. The length must be a multiple of the number of channels. It returns the number of frames.
func (a *AudioEngine) Read(samples []float32) (int, error) {
	x, err := a.Get("channels")
	if err != nil {
		return 0, err
	}
	channels, _ := x.(int64)
	if channels == 0 || len(samples) == 0 || len(samples)%int(channels) != 0 {
		return 0, fail(ErrInvalidArgument, "the length must be a multiple of %d", channels)
	}
	var frames C.uint64_t
	err = a.use(func(id C.handle) C.nvgt_result {
		return C.go_audio_read(id, (*C.float)(unsafe.Pointer(&samples[0])), C.uint64_t(len(samples)/int(channels)), &frames)
	})
	return int(frames), err
}

// Vector holds x, y and z.
type Vector [3]float32

func (v *Vector) pointer() *C.float { return (*C.float)(unsafe.Pointer(v)) }

// SetListener changes a listener. nil keeps the current value. The index is 0 if there is only one.
func (a *AudioEngine) SetListener(index int, position, direction, worldUp *Vector) error {
	return a.use(func(id C.handle) C.nvgt_result {
		return C.go_audio_set_listener(id, C.uint32_t(index), position.pointer(), direction.pointer(), worldUp.pointer())
	})
}
func (a *AudioEngine) idOrNone() C.handle {
	if a == nil {
		return 0
	}
	return a.id()
}

// Mixer is an object of the class mixer.
type Mixer struct{ *Object }

// NewMixer creates a mixer. It uses the default audio engine if this one is nil.
func (e *Engine) NewMixer(audio *AudioEngine) (*Mixer, error) {
	defer runtime.KeepAlive(audio)
	o, err := e.newOf(func(id *C.handle) C.nvgt_result { return C.go_mixer_create(e.id, audio.idOrNone(), id) })
	if err != nil {
		return nil, err
	}
	return &Mixer{o}, nil
}
func (m *Mixer) SetVolume(volume float32) error {
	return m.use(func(id C.handle) C.nvgt_result { return C.go_mixer_set_volume(id, C.float(volume)) })
}
func (m *Mixer) SetPan(pan float32) error {
	return m.use(func(id C.handle) C.nvgt_result { return C.go_mixer_set_pan(id, C.float(pan)) })
}
func (m *Mixer) SetPitch(pitch float32) error {
	return m.use(func(id C.handle) C.nvgt_result { return C.go_mixer_set_pitch(id, C.float(pitch)) })
}

// SetPosition also enables spatialization.
func (m *Mixer) SetPosition(x, y, z float32) error {
	return m.use(func(id C.handle) C.nvgt_result {
		return C.go_mixer_set_position(id, C.float(x), C.float(y), C.float(z))
	})
}

// SetParent changes the parent, which can be nil and must not be a sound.
func (m *Mixer) SetParent(parent *Mixer) error {
	defer runtime.KeepAlive(parent)
	return m.use(func(id C.handle) C.nvgt_result {
		if parent == nil {
			return C.go_mixer_set_parent(id, 0)
		}
		return C.go_mixer_set_parent(id, parent.id())
	})
}

// Sound is an object of the class sound. The methods of [Mixer] only work while something is loaded.
type Sound struct{ Mixer }

// NewSound creates a sound. It uses the default audio engine if this one is nil.
func (e *Engine) NewSound(audio *AudioEngine) (*Sound, error) {
	defer runtime.KeepAlive(audio)
	o, err := e.newOf(func(id *C.handle) C.nvgt_result { return C.go_sound_create(e.id, audio.idOrNone(), id) })
	if err != nil {
		return nil, err
	}
	return &Sound{Mixer{o}}, nil
}

// Load loads a file from a pack, or from the disk if that is nil.
func (s *Sound) Load(path string, pack *Pack) error {
	defer runtime.KeepAlive(pack)
	return s.useTexts(func(id C.handle, t []C.text) C.nvgt_result { return C.go_sound_load(id, t[0], pack.idOrNone()) }, path)
}

// Stream does the same as [Sound.Load], but reads the file while it plays.
func (s *Sound) Stream(path string, pack *Pack) error {
	defer runtime.KeepAlive(pack)
	return s.useTexts(func(id C.handle, t []C.text) C.nvgt_result { return C.go_sound_stream(id, t[0], pack.idOrNone()) }, path)
}

// LoadMemory loads the content of a file in any supported format.
func (s *Sound) LoadMemory(data []byte) error {
	return s.use(func(id C.handle) C.nvgt_result {
		return C.go_sound_load_memory(id, unsafe.Pointer(unsafe.SliceData(data)), C.size_t(len(data)))
	})
}

// LoadPCM loads interleaved samples, which must be a []uint8, []int16, []int32 or []float32.
func (s *Sound) LoadPCM(samples any, sampleRate, channels int) error {
	var data unsafe.Pointer
	var size int
	var format C.int32_t
	switch x := samples.(type) {
	case []uint8:
		data, size, format = unsafe.Pointer(unsafe.SliceData(x)), len(x), C.NVGT_PCM_UINT8
	case []int16:
		data, size, format = unsafe.Pointer(unsafe.SliceData(x)), len(x)*2, C.NVGT_PCM_INT16
	case []int32:
		data, size, format = unsafe.Pointer(unsafe.SliceData(x)), len(x)*4, C.NVGT_PCM_INT32
	case []float32:
		data, size, format = unsafe.Pointer(unsafe.SliceData(x)), len(x)*4, C.NVGT_PCM_FLOAT32
	default:
		return fail(ErrInvalidArgument, "samples can't be of the type %T", samples)
	}
	return s.use(func(id C.handle) C.nvgt_result {
		return C.go_sound_load_pcm(id, data, C.size_t(size), format, C.int32_t(sampleRate), C.int32_t(channels))
	})
}
func (s *Sound) Play() error {
	return s.use(func(id C.handle) C.nvgt_result { return C.go_sound_play(id, 0) })
}
func (s *Sound) PlayLooped() error {
	return s.use(func(id C.handle) C.nvgt_result { return C.go_sound_play(id, 1) })
}
func (s *Sound) Pause() error {
	return s.use(func(id C.handle) C.nvgt_result { return C.go_sound_pause(id) })
}
func (s *Sound) Stop() error {
	return s.use(func(id C.handle) C.nvgt_result { return C.go_sound_stop(id) })
}
func (s *Sound) Seek(position time.Duration) error {
	return s.use(func(id C.handle) C.nvgt_result {
		return C.go_sound_seek(id, C.uint64_t(max(position, 0)/time.Millisecond))
	})
}

// Time returns the position and the length.
func (s *Sound) Time() (position, length time.Duration, err error) {
	var p, l C.uint64_t
	err = s.use(func(id C.handle) C.nvgt_result { return C.go_sound_get_time(id, &p, &l) })
	return time.Duration(p) * time.Millisecond, time.Duration(l) * time.Millisecond, err
}
func (s *Sound) Playing() (bool, error) {
	var playing C.int32_t
	err := s.use(func(id C.handle) C.nvgt_result { return C.go_sound_get_playing(id, &playing) })
	return playing != 0, err
}

// Pack is an object of the class pack_file.
type Pack struct{ *Object }

func (p *Pack) idOrNone() C.handle {
	if p == nil {
		return 0
	}
	return p.id()
}

// OpenPack opens a pack. The key is empty if it isn't encrypted, here and in the next function.
func (e *Engine) OpenPack(path, key string) (*Pack, error) {
	return e.newPack(path, key, func(t []C.text, key C.text, id *C.handle) C.nvgt_result { return C.go_pack_open(e.id, t[0], key, id) })
}

// CreatePack creates a pack and replaces an existing file. It is complete after [Pack.Close].
func (e *Engine) CreatePack(path, key string) (*Pack, error) {
	return e.newPack(path, key, func(t []C.text, key C.text, id *C.handle) C.nvgt_result { return C.go_pack_create(e.id, t[0], key, id) })
}
func (e *Engine) newPack(path, key string, function func(t []C.text, key C.text, id *C.handle) C.nvgt_result) (*Pack, error) {
	var id C.handle
	err := withTexts(func(t []C.text) C.nvgt_result {
		if key == "" {
			return function(t, nil, &id)
		}
		return function(t, t[1], &id)
	}, path, key)
	if err != nil {
		return nil, err
	}
	return &Pack{newObject(e, id)}, nil
}
func (p *Pack) AddFile(path, name string) error {
	return p.useTexts(func(id C.handle, t []C.text) C.nvgt_result { return C.go_pack_add_file(id, t[0], t[1]) }, path, name)
}
func (p *Pack) Add(name string, data []byte) error {
	return p.useTexts(func(id C.handle, t []C.text) C.nvgt_result {
		return C.go_pack_add_memory(id, t[0], unsafe.Pointer(unsafe.SliceData(data)), C.size_t(len(data)))
	}, name)
}

// Read returns the content of a file.
func (p *Pack) Read(name string) ([]byte, error) {
	value := emptyValue()
	defer value.free()
	if err := p.useTexts(func(id C.handle, t []C.text) C.nvgt_result { return C.go_pack_read(id, t[0], value.pointer()) }, name); err != nil {
		return nil, err
	}
	x, err := readValue(p.engine, &value.values[0])
	s, _ := x.(string)
	return []byte(s), err
}

// Close finishes and closes the file. Release alone doesn't tell about errors.
func (p *Pack) Close() error {
	return p.use(func(id C.handle) C.nvgt_result { return C.go_pack_close(id) })
}
