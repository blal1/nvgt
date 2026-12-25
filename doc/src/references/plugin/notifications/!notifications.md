# notifications
The notifications plugin shows Windows toast notifications, the messages that pop up in the corner of the screen and are then kept in the notification center. They can have buttons, and your script can find out what the user clicked.

This suits games that keep running in the background, for example to tell the user about an invitation or a private message. Screen readers announce notifications by themselves.

To activate it, add the following line to your script:

`#pragma plugin notifications`

The plugin can be loaded on every platform except iOS, but notifications are currently only supported on Windows 10 and later. Elsewhere, the `available` property of the `toast_notifier` class is false and its methods fail without doing anything. On Android, see the `android_show_toast` function instead.

To show an icon in the system tray, use the `system_tray` class, which is built into NVGT.

The plugin adds the `toast_notifier` class to the script engine.

## Example:
```nvgt
#pragma plugin notifications
void main() {
	toast_notifier notifier;
	if (!notifier.available or !notifier.install_shortcut("MyCompany.MyGame", "My game")) {
		alert("Error", notifier.last_error);
		return;
	}
	show_window("My game");
	notifier.show("Invitation", "Sam wants to play with you.", "Accept|Refuse", "accept|refuse");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		string action = notifier.get_action();
		if (action == "accept") screen_reader_speak("Joining the game");
		else if (action == "refuse") screen_reader_speak("Invitation refused");
	}
}
```

## Requirements
A compiled game contains the library of the plugin (notifications.dll on Windows). It needs no other libraries.

Windows reports clicks in the background, and the plugin stores them until your script asks for them. So nothing is lost if you call `get_action()` less often, but call it regularly, as in this example.

## Credits
This plugin is based on the notifications plugin of Power Plugins for NVGT by Aman Kumar Gupta and Aryan Choudhary, and was altered for its inclusion in NVGT.

It is under the zlib license. You may use it in any game without mentioning it, but may not claim to have written it.
