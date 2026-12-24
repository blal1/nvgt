# get_action
Retrieves the next click on a notification.

`string toast_notifier::get_action();`

## Returns:
string: the action of the button that was clicked, "default" if the notification itself was clicked rather than one of its buttons, or an empty string if there are no more clicks to report.

## Remarks:
Call this regularly, such as in the main loop of your game. Clicks are queued, and each call removes the oldest one.

To know which notification was clicked, include something that identifies it in the actions of its buttons, such as "accept 42".
