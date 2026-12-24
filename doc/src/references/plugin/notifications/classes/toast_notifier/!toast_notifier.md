# toast_notifier
Shows notifications and reports what the user clicked on them.

`toast_notifier();`

## Remarks:
Windows identifies the program that a notification comes from by an app id, which must belong to a shortcut in the start menu. Call install_shortcut() to create one, or set the `app_id` property if the installer of your game already created a shortcut with an app id.

Clicks are only reported for as long as the toast_notifier that showed the notification exists, so it should usually be a global variable or a property of a long lived object. A notification stays in the notification center after your game exits, but clicking it is not reported to the game's next run. The 20 most recent notifications of each toast_notifier are tracked, which is as many as Windows keeps for a program.

## Example:
```nvgt
#pragma plugin notifications
void main() {
	toast_notifier notifier;
	notifier.install_shortcut("MyCompany.MyGame", "My game");
	if (!notifier.show("Hello", "This is a notification.")) alert("Error", notifier.last_error);
}
```
