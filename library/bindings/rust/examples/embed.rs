//! Uses NVGT from Rust: a script calls a function of this program and is called by it, then a tone is generated and measured.
//! usage: cargo run --example embed -- path_to_the_library, such as release/nvgt.dll, or set the environment variable NVGT_LIBRARY
//! Nothing is heard, because the output of the audio engine is only fetched. Create it without NO_DEVICE to play sounds normally.
use nvgt::{args, AudioEngine, AudioFlags, Engine, Sound};

fn main() -> nvgt::Result<()> {
	if let Some(path) = std::env::args_os().nth(1) {
		nvgt::load(path)?;
	}
	let engine = Engine::with_log(|level, text| eprintln!("{level:?}: {text}"))?;
	println!("NVGT {}", nvgt::version()?);

	// A script
	engine.register("int roll(int sides)", |a| Ok(a[0].to::<i32>()? / 2 + 1))?;
	let script = engine.compile("dragon", r#"
		int health = 10;
		string attack(const string&in name) {
			int damage = roll(6);
			health -= damage;
			return name + " does " + damage + " damage";
		}
	"#)?;
	println!("{}", script.call("attack", args!["The dragon"])?);
	println!("{} health left", script.get("health")?);
	if let Err(e) = script.call("attack", args![1, 2]) {
		println!("{:?}: {e}", e.code);
	}

	// Audio
	let audio = AudioEngine::new(&engine, AudioFlags::NO_DEVICE, 44100, 2)?;
	let sound = Sound::new(&engine, Some(&audio))?;
	let tone: Vec<f32> = (0..44100).map(|i| (i as f32 * 440.0 * std::f32::consts::TAU / 44100.0).sin() * 0.5).collect();
	sound.load_pcm(&tone, 44100, 1)?;
	sound.play_looped()?;
	let mut block = vec![0.0; 8820 * 2];
	for x in [-5.0, 0.0, 5.0] {
		sound.set_position(x, 1.0, 0.0)?;
		audio.read(&mut block)?;
		let loudness = |channel| block.iter().skip(channel).step_by(2).map(|s: &f32| s.abs()).sum::<f32>() / 8820.0;
		println!("x = {x}: left {:.3}, right {:.3}", loudness(0), loudness(1));
	}
	Ok(())
}
