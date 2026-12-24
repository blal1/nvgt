# install_shortcut
Creates the shortcut in the user's start menu that Windows needs to show the notifications of a program.

`bool toast_notifier::install_shortcut(const string&in app_id, const string&in name);`

## Arguments:
* const string&in app_id: the app id of your program, such as "MyCompany.MyGame". It can have up to 128 characters and can't contain spaces, control characters or backslashes.
* const string&in name: the name of the shortcut, which is also what Windows shows as the source of the notifications. It must be valid as a filename.

## Returns:
bool: true if the shortcut was created or already exists, false otherwise, in which case the `last_error` property tells why.

## Remarks:
On success, this also sets the `app_id` property.

The shortcut opens the running executable, which is NVGT itself when a script is run from source. It is safe to call this each time your game starts: a shortcut that is already right is left alone, and one with the same app id is updated if your game was moved. If a shortcut with this name but another app id exists, it is not replaced and this method fails.

Windows can take a few seconds to notice a new shortcut, and might not show notifications until then. The shortcut is not removed automatically, so an uninstaller should delete it.
