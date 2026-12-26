// Uses NVGT from C#: a script calls a function of this program and is called by it, then a tone is generated and measured.
// usage: dotnet run -- path_to_the_library, such as release/nvgt.dll, or set the environment variable NVGT_LIBRARY
// Nothing is heard, because the output of the audio engine is only fetched. Create it without NoDevice to play sounds normally.
using Nvgt;

if (args.Length > 0) Engine.LibraryPath = args[0];
using var engine = new Engine((level, text) => Console.Error.WriteLine($"{level}: {text}"));
Console.WriteLine($"NVGT {Engine.Version}");

// A script
engine.Register("int roll(int sides)", a => (int)a[0] / 2 + 1);
using Script script = engine.Compile("""
	int health = 10;
	string attack(const string&in name) {
		int damage = roll(6);
		health -= damage;
		return name + " does " + damage + " damage";
	}
	""");
Console.WriteLine(script.Call("attack", "The dragon"));
Console.WriteLine($"{script["health"]} health left");
try {
	script.Call("attack", 1, 2);
} catch (NvgtException e) {
	Console.WriteLine($"{e.Code}: {e.Message}");
}

// Audio
using var audio = new AudioEngine(engine, AudioFlags.NoDevice, 44100, 2);
using var sound = new Sound(engine, audio);
var tone = new float[44100];
for (int i = 0; i < tone.Length; i++) tone[i] = MathF.Sin(i * 440 * 2 * MathF.PI / 44100) * 0.5f;
sound.LoadPcm<float>(tone, 44100, 1);
sound.Play(looping: true);
var block = new float[8820 * 2];
foreach (float x in new[] { -5f, 0f, 5f }) {
	sound.SetPosition(x, 1, 0);
	audio.Read(block);
	float left = 0, right = 0;
	for (int i = 0; i < block.Length; i += 2) {
		left += MathF.Abs(block[i]) / 8820;
		right += MathF.Abs(block[i + 1]) / 8820;
	}
	Console.WriteLine($"x = {x}: left {left:F3}, right {right:F3}");
}
