# voicename
A string storing the current voice name setting.

`string voicename;`

## Remarks:
This variable stores a label for the current voice configuration. It defaults to "SR" (screen reader). This is primarily used for display purposes in configuration dialogs.

## Example:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Voice Name Demo");
	speak("Current voice setting: " + voicename);
	wait(2000);
}
```
