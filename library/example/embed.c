/* Uses NVGT from C: a script calls a function of this program and is called by it, then a tone is generated and moves from left to right.
 * Nothing is heard, because the output of the audio engine is only fetched and measured. Create it without NVGT_AUDIO_NO_DEVICE to play sounds normally.
 * With Visual Studio: cl embed.c /I path_to_nvgt\library path_to\nvgt.lib
 * With GCC on Linux: gcc embed.c -I path_to_nvgt/library -L path_to_nvgt/release -lnvgt -lm -Wl,-rpath,'$ORIGIN'   (the program then finds libnvgt.so in its own directory)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <nvgt_library.h>

#define RATE 44100

static void check(nvgt_result result) {
	if (result == NVGT_OK) return;
	fprintf(stderr, "error %d: %s\n", (int)result, nvgt_get_last_error_text());
	exit(1);
}

static void NVGT_CALL on_log(void* user_data, int32_t level, const char* text) {
	(void)user_data;
	fprintf(stderr, "%s: %s\n", level == NVGT_LOG_ERROR ? "error" : "warning", text);
}

/* Scripts call this as int roll(int sides). */
static nvgt_result NVGT_CALL roll(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	int* rolls = (int*)user_data;
	(void)argument_count;
	if (arguments[0].as.integer < 1) {
		nvgt_set_error(NVGT_ERROR_INVALID_ARGUMENT, "a die needs at least one side");
		return NVGT_ERROR_INVALID_ARGUMENT;
	}
	(*rolls)++;
	*result = nvgt_int(arguments[0].as.integer / 2 + 1);
	return NVGT_OK;
}

static const char* code =
	"int health = 10;\n"
	"string attack(const string&in name) {\n"
	"	int damage = roll(6);\n"
	"	health -= damage;\n"
	"	return name + \" does \" + damage + \" damage\";\n"
	"}\n";

int main(void) {
	nvgt_options options = {sizeof(nvgt_options), 0, on_log, NULL};
	nvgt_engine* engine;
	nvgt_script* script;
	nvgt_object* audio, *sound;
	nvgt_value argument, result;
	static float tone[RATE], block[RATE / 5 * 2];
	int rolls = 0, i, step;

	check(nvgt_engine_create(&options, &engine));
	printf("NVGT %s\n", nvgt_get_version());

	/* A script */
	check(nvgt_engine_register_function(engine, "int roll(int sides)", roll, &rolls));
	check(nvgt_script_load_string(engine, "battle.nvgt", code, SIZE_MAX, &script));
	argument = nvgt_string("The dragon");
	check(nvgt_script_call(script, "attack", &argument, 1, &result));
	printf("%s\n", result.as.string);
	nvgt_value_clear(&result);
	check(nvgt_script_get_global(script, "health", &result));
	printf("%d health left after %d roll\n", (int)result.as.integer, rolls);

	/* Audio */
	check(nvgt_audio_create(engine, NVGT_AUDIO_NO_DEVICE, RATE, 2, &audio));
	check(nvgt_sound_create(engine, audio, &sound));
	for (i = 0; i < RATE; i++) tone[i] = (float)sin(i * 440 * 2 * 3.14159265358979 / RATE) * 0.5f;
	check(nvgt_sound_load_pcm(sound, tone, sizeof(tone), NVGT_PCM_FLOAT32, RATE, 1));
	check(nvgt_sound_play(sound, 1));
	for (step = -1; step <= 1; step++) {
		double left = 0, right = 0;
		uint64_t frames;
		check(nvgt_mixer_set_position(sound, step * 5.0f, 1, 0));
		check(nvgt_audio_read(audio, block, RATE / 5, &frames));
		for (i = 0; i < (int)frames; i++) {
			left += fabs(block[i * 2]);
			right += fabs(block[i * 2 + 1]);
		}
		printf("x = %d: left %.3f, right %.3f\n", step * 5, left / frames, right / frames);
	}

	/* This also releases the script and the sounds. */
	check(nvgt_engine_destroy(engine));
	return 0;
}
