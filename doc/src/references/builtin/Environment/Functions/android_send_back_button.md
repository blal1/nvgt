# android_send_back_button
Does the same thing as if the user pressed the back button of an Android device.

`void android_send_back_button();`

## Remarks:
On other platforms, this function does nothing.

NVGT receives the back button of Android as the KEY_AC_BACK key. This function is useful if your game handles this key itself, but has a place where the system should do its usual action.

## Example:
```NVGT
void main() {
	show_window("Back button example");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
		if (key_pressed(KEY_SPACE)) android_send_back_button(); // Only has an effect on Android.
	}
}
```
