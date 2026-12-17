# android_send_back_button
Simulates a press of the back button on Android devices.

`void android_send_back_button();`

## Remarks:
This function triggers the Android back button action programmatically. It can be used to implement custom back button behavior or to dismiss system dialogs.

On non-Android platforms, this function does nothing.

## Example:
```nvgt
void main() {
	// In an Android app, this might close the current activity
	// or navigate back in a navigation stack
	android_send_back_button();
}
```
