import java.nio.file.Path;
import nvgt.AudioEngine;
import nvgt.Engine;
import nvgt.NvgtException;
import nvgt.Script;
import nvgt.Sound;

/**
 * Uses NVGT from Java: a script calls a function of this program and is called by it, then a tone is generated and measured.
 * usage: java --enable-native-access=ALL-UNNAMED -cp the_classes Embed path_to_the_library, such as release/nvgt.dll, or set the environment variable NVGT_LIBRARY
 * Nothing is heard, because the output of the audio engine is only fetched. Create it without NO_DEVICE to play sounds normally.
 */
public class Embed {
	public static void main(String[] args) {
		if (args.length > 0) Engine.setLibrary(Path.of(args[0]));
		try (var engine = new Engine((level, text) -> System.err.println(level + ": " + text))) {
			System.out.println("NVGT " + Engine.version());

			// A script
			engine.register("int roll(int sides)", a -> (long) a[0] / 2 + 1);
			Script script = engine.compile("dragon", """
				int health = 10;
				string attack(const string&in name) {
					int damage = roll(6);
					health -= damage;
					return name + " does " + damage + " damage";
				}
				""");
			System.out.println(script.call("attack", "The dragon"));
			System.out.println(script.get("health") + " health left");
			try {
				script.call("attack", 1, 2);
			} catch (NvgtException e) {
				System.out.println(e.code() + ": " + e.getMessage());
			}

			// Audio
			try (var audio = new AudioEngine(engine, AudioEngine.NO_DEVICE, 44100, 2); var sound = new Sound(engine, audio)) {
				var tone = new float[44100];
				for (int i = 0; i < tone.length; i++) tone[i] = (float) Math.sin(i * 440 * 2 * Math.PI / 44100) * 0.5f;
				sound.loadPcm(tone, 44100, 1);
				sound.playLooped();
				var block = new float[8820 * 2];
				for (float x : new float[] {-5, 0, 5}) {
					sound.setPosition(x, 1, 0);
					audio.read(block);
					double left = 0, right = 0;
					for (int i = 0; i < block.length; i += 2) {
						left += Math.abs(block[i]) / 8820;
						right += Math.abs(block[i + 1]) / 8820;
					}
					System.out.printf("x = %.0f: left %.3f, right %.3f%n", x, left, right);
				}
			}
		} // This also releases the script.
	}
}
