# last_error
Describes why the last call to show() or install_shortcut() failed.

`const string last_error;`

## Remarks:
This is empty if the last call succeeded. It can also be set shortly after show() returned true, if Windows then fails to show the notification.

Messages that come from Windows are in the language of the user's system, so this is better suited to being logged or displayed than compared.
