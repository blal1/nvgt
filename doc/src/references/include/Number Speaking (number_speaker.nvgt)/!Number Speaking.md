# Number Speaking (number_speaker.nvgt)
This include provides the `number_speaker` class, which speaks a number by playing recordings of its parts, such as three, hundred and fifty. Use it in a game that has recorded voices instead of a screen reader.

`#include "number_speaker.nvgt"`

## Requirements
You need the recordings, which the include doesn't contain. The page of the class lists the files. It works on all platforms and needs no plugin. If the script uses `#pragma plugin legacy_sound`, the class uses the sound and pack objects of that plugin.

`speak_wait()` returns when the number has been spoken. To do something else in the meantime, start with `speak()` and then call `speak_next()` in every pass of your loop until the number is complete. Without these calls only the first recording is heard.

If phrases and numbers must follow each other, have a look at `voiceover` in voiceover.nvgt, which has a queue for both.

## Example
```NVGT
#include "number_speaker.nvgt"

void main() {
	number_speaker number;
	number.prepend = "sounds/numbers/";
	number.append = ".ogg";
	number.include_and = true;
	number.speak_wait(random(1, 1000));
}
```
