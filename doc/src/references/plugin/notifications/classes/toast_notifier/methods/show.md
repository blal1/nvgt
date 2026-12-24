# show
Shows a notification.

1. `bool toast_notifier::show(const string&in title, const string&in body);`
2. `bool toast_notifier::show(const string&in title, const string&in body, const string&in buttons, const string&in actions);`

## Arguments (1):
* const string&in title: the title of the notification.
* const string&in body: the text of the notification.

## Arguments (2):
* const string&in title: the title of the notification.
* const string&in body: the text of the notification.
* const string&in buttons: the labels of up to 5 buttons, separated by vertical bars, such as "Yes|No".
* const string&in actions: what get_action() returns for each of the buttons, separated by vertical bars, such as "yes|no".

## Returns:
bool: true if the notification was given to Windows, false otherwise, in which case the `last_error` property tells why.

## Remarks:
There must be as many actions as buttons, and none of them can be empty.

This returns true even if the user does not get to see the notification right away, for example because do not disturb is turned on. Windows can also refuse a notification after this method returned, which sets `last_error` a moment later.
