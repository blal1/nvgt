# android_request_permission
Request a permission from the Android operating system either synchronously or asynchronously.

`bool android_request_permission(const string&in permission, android_permission_request_callback@ callback = null, const string&in callback_data = "");`

## Arguments:
* const string&in permission: A permission identifier such as android.permission.RECORD_AUDIO.
* android_permission_request_callback@ callback = null: An optional function that should be called when the user responds to the permission request (see remarks).
* const string&in callback_data = "": An arbitrary string that is passed to the given callback function as its user_data argument.

## Returns:
bool: true if the request succeeded (see remarks), false otherwise or if this function was not called on Android.

## Remarks:
The callback signature this function expects is registered as :
`funcdef void android_permission_request_callback(string permission, bool granted, string user_data);`

This function behaves very differently depending on whether you've provided a callback or not. If you do not, this function blocks the thread that called it until the user responds to the permission request, in which case it returns true or false depending on whether the user has actually granted the permission. On the other hand if you do provide a callback, the instant return value of this function only indicates whether the request has been made rather than whether the permission has been granted, as that information will be provided later in the given callback.

Beware that the callback you provide might get invoked on any thread, thus the provision of a more simple, blocking alternative. If you do provide a callback, you are responsible for handling any data races that may result.

Android denies a request immediately, without asking the user, if the permission is not declared in the app's manifest. Compiled games do not declare the microphone permission by default, so a game that records audio must opt in by setting `build.android_permissions = android.permission.RECORD_AUDIO` in its configuration (see the toolkit configuration tutorial). The NVGT runner app already declares this permission, so scripts run with it only need to request it.

## Example:
```
void main() {
	if (ANDROID_SDK_VERSION > 0 && !android_request_permission("android.permission.RECORD_AUDIO")) {
		alert("Error", "This game needs permission to use the microphone.");
		return;
	}
	microphone mic; // Must be created after the permission has been granted.
	alert("Success", "The microphone is recording.");
}
```
