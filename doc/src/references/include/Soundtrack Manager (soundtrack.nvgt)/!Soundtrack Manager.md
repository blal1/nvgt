# Soundtrack Manager
This include turns text into music. You write the notes of each voice as a string of commands, in a style known as MML (Music Macro Language), and get a sound object or a wave file. It comes from BGT and is useful for jingles, retro style music and placeholder tunes.

`#include "soundtrack.nvgt"`

## Example
```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Soundtrack Demo");
	soundtrack music;
	music.add_channel("t120o4l4CDEFGAB>C2");
	sound@ s = music.write_sound();
	if (@s == null) return;
	s.play();
	while (s.playing) wait(5);
}
```

## Command reference
Commands are written one after another without spaces. Any character that is not a command, including a space, is an error. Note names are uppercase and all other commands are lowercase. A command that changes a setting applies to all notes after it in the same channel.

### Notes and rests
* A to G: play a note. Add + for a sharp or - for a flat, so that F+ is F sharp and B- is B flat.
* A number after a note is its length as a fraction of a whole note, from 1 to 64. C4 is a quarter note and C8 is an eighth note. Without a number, the default length is used.
* A dot after a note, or after its length, makes it one and a half times as long, as in C4. or C.
* p1 to p64: a rest, with its length written like that of a note. The length is required, and a dot is not supported.
* &: placed after a note, makes the next note start at the same time as it. See the section about chords.

### Octaves
* o1 to o6: set the octave. The default is 4.
* `>`: go up one octave, up to 7.
* `<`: go down one octave, down to 1.

The octave changes at C, so a scale that continues past B needs a `>` before the next C.

### Timing
* t60 to t240: set the tempo in quarter notes per minute. The default is 120.
* l1 to l64: set the default note length. The default is 4, a quarter note.
* q1 to q100: set how much of its time each note sounds, in eighths. The default is 8, so that each note lasts until the next one. q4 plays short, separated notes. With values above 8, notes overlap the following ones.

### Sound
* @1 to @4: choose the waveform. The default is 1. 1 is sawtooth, 2 is square, 3 is sine and 4 is triangle.
* v0 to v100: set the volume. The default is 100. The scale is in decibels, so v90 is 10 decibels quieter than v100, and values below about 50 are hard to hear.
* a0 to a100: set how long each note takes to fade in, in hundredths of a second. The default is 1.
* r0 to r100: set how long each note takes to fade out, in hundredths of a second. The default is 1.

### Transposition
* u1 to u11: play all following notes this many semitones higher.
* d1 to d11: play all following notes this many semitones lower.
* n: stop transposing.

### Repetition
* [commands]2 to [commands]100: play the commands in brackets this many times. Brackets can be placed inside of each other. Settings are not restored between repetitions, so if the part ends in a different octave than it began in, the next repetition starts there.

## Chords
Connect notes with an & sign to play them at the same time, so that C&E&G is a C major chord. Other commands may stand between the & and the next note, for example to change the octave, as in G&>C.

The notes can have different lengths. The & only makes sure that they start together, and what follows the chord starts once the last note of it is over, even if other notes of the chord are longer. In "l1C&E&G&>l8CDEFGAG4", a chord that lasts for a whole note is held while a melody is played above it.

## Several voices
Each call to `add_channel()` adds a voice that starts at the beginning of the music, and all of them are played together. Voices with the same tempo stay together, however short their notes are.

Many notes at once can exceed the maximum level and distort, so lower the volume with the v command if you use chords or several channels.
