// Uses NVGT from Go: a script calls a function of this program and is called by it, then a tone is generated and measured.
// usage: go run ./example path_to_the_library, such as release/nvgt.dll, or set the environment variable NVGT_LIBRARY
// Nothing is heard, because the output of the audio engine is only fetched. Create it without NoDevice to play sounds normally.
package main

import (
	"errors"
	"fmt"
	"log"
	"math"
	"os"

	"nvgt.dev/nvgt"
)

func run() error {
	if len(os.Args) > 1 {
		if err := nvgt.Load(os.Args[1]); err != nil {
			return err
		}
	}
	engine, err := nvgt.New(func(level nvgt.LogLevel, message string) { log.Println(level, message) })
	if err != nil {
		return err
	}
	defer engine.Close() // This also releases the script and the sounds.
	version, _ := nvgt.Version()
	fmt.Println("NVGT", version)

	// A script
	err = engine.Register("int roll(int sides)", func(a []any) (any, error) { return a[0].(int64)/2 + 1, nil })
	if err != nil {
		return err
	}
	script, err := engine.Compile("dragon", `
		int health = 10;
		string attack(const string&in name) {
			int damage = roll(6);
			health -= damage;
			return name + " does " + damage + " damage";
		}
	`)
	if err != nil {
		return err
	}
	text, err := script.Call("attack", "The dragon")
	if err != nil {
		return err
	}
	fmt.Println(text)
	health, err := script.Get("health")
	if err != nil {
		return err
	}
	fmt.Println(health, "health left")
	if _, err = script.Call("attack", 1, 2); errors.Is(err, nvgt.ErrInvalidArgument) {
		fmt.Println("invalid argument:", err)
	}

	// Audio
	audio, err := engine.NewAudioEngine(nvgt.NoDevice, 44100, 2)
	if err != nil {
		return err
	}
	sound, err := engine.NewSound(audio)
	if err != nil {
		return err
	}
	tone := make([]float32, 44100)
	for i := range tone {
		tone[i] = float32(math.Sin(float64(i)*440*2*math.Pi/44100) * 0.5)
	}
	if err := errors.Join(sound.LoadPCM(tone, 44100, 1), sound.PlayLooped()); err != nil {
		return err
	}
	block := make([]float32, 8820*2)
	for _, x := range []float32{-5, 0, 5} {
		if err := sound.SetPosition(x, 1, 0); err != nil {
			return err
		}
		if _, err := audio.Read(block); err != nil {
			return err
		}
		var loudness [2]float64
		for i, s := range block {
			loudness[i%2] += math.Abs(float64(s)) / 8820
		}
		fmt.Printf("x = %v: left %.3f, right %.3f\n", x, loudness[0], loudness[1])
	}
	return nil
}

func main() {
	if err := run(); err != nil {
		log.Fatal(err)
	}
}
