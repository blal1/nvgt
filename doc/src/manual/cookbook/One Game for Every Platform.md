# One Game for Every Platform

An NVGT script runs on Windows, macOS, Linux, Android and iOS without being rewritten. That doesn't mean that a game written and tested on one of them automatically works well on the others. File names, screen readers, keyboards and the way a game reaches its players all differ.

This guide collects the differences in one place. It tells you what to write from the start, what each system needs, and how to test a game for a system that you don't own.

## The platforms

These are the names that you give to the `-p` argument when you compile, and what a player needs. The minimum versions are those of the programs that NVGT 0.90 puts into your game.

### windows
* **Needs:** 64-bit Windows on an Intel or AMD processor.
* **You get:** a .zip file.
* **Compile it on:** any system.

### windows_arm64
* **Needs:** Windows on an ARM processor. Such computers can normally run the `windows` build as well, so this one is an extra and not a necessity.
* **You get:** a .zip file.
* **Compile it on:** any system, if your copy of NVGT contains the stub (see below).

### linux
* **Needs:** a 64-bit Intel or AMD processor and a distribution that is at least as new as Ubuntu 22.04, on which NVGT is built.
* **You get:** a .tar.gz file.
* **Compile it on:** any system.

### linux_arm64
* **Needs:** a 64-bit ARM processor, as in a Raspberry Pi or a rented ARM server.
* **You get:** a .tar.gz file with _arm64 in its name.
* **Compile it on:** any system, but the releases of NVGT don't contain the stub. You have to build it, as explained in Building NVGT for Linux.

### mac
* **Needs:** macOS 14 or later. One package works on Apple silicon and on Intel processors.
* **You get:** a disk image: .dmg if you compile on a Mac, otherwise .iso.
* **Compile it on:** any system, but signing needs a Mac.

### android
* **Needs:** Android 9 or later and a 64-bit ARM processor, which nearly every current phone has.
* **You get:** an .apk file.
* **Compile it on:** any computer with the Android SDK and Java.

### ios
* **Needs:** iOS or iPadOS 16 or later.
* **You get:** an .ipa file, which can't be installed until it's signed.
* **Compile it on:** any system, but signing and installing need a Mac.

### If a stub is missing

A stub is the ready-made program that your script is attached to. If the message says that a file such as nvgt_windows_arm64.bin wasn't found, your copy of NVGT doesn't contain the stub for this platform. Look into the stub directory of NVGT to see which ones you have. A newer release may contain it, or you build it yourself with the pages about building NVGT.

## Asking where you are

There are two ways to do something on one system only, and they answer different questions.

**While the game runs**, properties tell you about the system: `system_is_windows`, `system_is_unix` for all the others, and `system_is_mobile` for Android and iOS. `OS` gives the exact family, such as `OS_LINUX`. macOS and iOS both report `OS_DARWIN`, so combine it with `system_is_mobile` to distinguish them.

**While the game is compiled**, `#if` leaves out what isn't meant for the target. The words are `windows`, `linux`, `mac`, `android`, `ios`, `desktop` and `mobile`. Use this for a plugin that doesn't exist everywhere, because a `#pragma plugin` can't be decided later.

This program uses both:

```NVGT
#pragma console
#if mobile
const string CONTROLS = "Swipe left and right to move, tap to jump.";
#endif
#if desktop
const string CONTROLS = "Left and right arrow to move, space to jump.";
#endif

string system_name() {
	if (system_is_windows) return "Windows";
	if (OS == OS_DARWIN) return system_is_mobile ? "iOS" : "macOS";
	if (system_is_mobile) return "Android";
	return "Linux";
}

void main() {
	println("You are playing on " + system_name() + ".");
	println(CONTROLS);
}
```

Ask for abilities rather than systems where you can. `touch.available`, `KEYBOARD_AVAILABLE`, `SCREEN_KEYBOARD_SUPPORTED` and `screen_reader_has_speech()` remain right when somebody connects a keyboard to a tablet, and a check for Android doesn't.

## Files

### Reading

* Write paths with a slash: "sounds/step.ogg". The backslash only works on Windows.
* Use exactly the capitals of the file name. Windows doesn't care whether you write "Step.ogg" or "step.ogg", and Macs usually don't either. Linux, Android and usually iOS do, and so do the names inside a pack on every system. The easiest rule is to use only small letters, in names and in scripts.
* Put the sounds in a pack and embed it with `#pragma embed "sounds.dat"`. An embedded pack is opened in the same way everywhere, as `"*sounds.dat"`. Separate files bundled with `#pragma asset` are found under the same relative path on every system too. On Android they stay inside of the .apk file, which has a few limits, see Compiling your project for distribution.

### Writing

Never write into the directory of the game. It is read-only on phones and inside a Mac application, and often for a player on Windows and Linux too. Ask for the right place instead:

```NVGT
string save_path(const string& in name) {
	string folder = DIRECTORY_PREFERENCES("Example Games", "Night Orchard");
	if (folder.empty()) return ""; // There is no place to save, so go on without.
	return folder + name;
}

void main() {
	string path = save_path("best.txt");
	if (path.empty() || !file_put_contents(path, "120")) {
		alert("Night Orchard", "Your result couldn't be saved.");
		return;
	}
	alert("Your best result", file_get_contents(path));
	file_delete(path); // Only because this is an example.
}
```

A text file from another system may have other line endings. Windows ends lines with "\r\n" and the others with "\n", so cut texts with `split("\r\n", false)`, which accepts both.

## Speech

Use `speak` from speech.nvgt. It speaks through the screen reader if there is one, and through a voice of the system otherwise. This is what stands behind it:

* **Windows:** NVDA, JAWS, Narrator and others. Without a screen reader, the voices of SAPI.
* **macOS:** VoiceOver, otherwise the voices of the system.
* **Linux:** Orca, otherwise Speech Dispatcher. NVGT loads the library libspeechd.so.2 when it starts. If the player's system doesn't have it, install the package that contains it, which is called libspeechd2 on Debian and Ubuntu.
* **Android:** TalkBack and other accessibility services, otherwise the speech engine that the user has chosen.
* **iOS:** VoiceOver, otherwise the voices of the system.

Don't wait for the end of a message with `screen_reader_is_speaking`, which is always false on phones and with some screen readers on Windows. Don't rely on braille output either, as phones have none through NVGT. Speech and Screen Readers in Depth describes the details.

## Controls

### Keyboards

* **Shortcuts of the system win.** Alt+F4 closes a window on Windows and on most Linux desktops, and command+Q ends an application on a Mac. Don't use combinations with alt, the Windows key or the command key in your game.
* **VoiceOver on a Mac** uses control+option with other keys, and control alone stops speech. A game in which control shoots interrupts itself there. Offer another key, best by letting the player choose the keys.
* **JAWS** keeps some keys for itself. `install_keyhook` helps on Windows. On other systems it returns false and does nothing, so you can call it without a condition.
* **Laptops** may lack a number pad, and Macs have no insert key. Don't make either of them the only way to do something.
* **Letters are at other places** on French or German keyboards. For keys that are chosen by position, such as W, A, S and D, let the player change them.

### Touch

Phones have no keys, but the include touch_gestures.nvgt can turn gestures into keys. If your game asks for few and simple keys, it is nearly ready for phones. Making Games for Phones and Touch Screens shows how.

### Gamepads

The `joystick` class works on all systems and has the advantage that a player has the same controls everywhere.

## What doesn't exist everywhere

These functions can be called on every system. Where they aren't supported they do nothing or report a failure, so your game should have an answer to it.

* `install_keyhook`, `next_keyboard_layout`, `clipboard_set_raw_text`: only on Windows.
* `speed_hack_detected` and `memory_scan_detected`: only on Windows.
* `android_request_permission`, `android_show_toast`: only on Android.
* `idle_ticks`: on Windows, macOS and Linux. Don't use it on phones.
* `open_file_dialog`, `save_file_dialog` and `select_folder_dialog`: on computers. iOS has none. On Android the result is an address of the system and not a normal path, so don't build other paths from it. Copy the content into a file of your own if you need it later.
* `library`: it can only load a library made for the system and processor that the game runs on. A .dll file is useless outside of Windows.
* `run` and the `process` class: made for computers. Phones don't let a game start other programs in this way.
* `ssl_verify_certificates`: false by default on phones, so a connection there is encrypted, but nobody checks who is at the other end. Don't send passwords without thinking about this.

### Plugins

A plugin is a library that must exist for the target. The releases of NVGT contain:

* **nvgt_sqlite, nvgt_curl, nvgt_phonon, git2nvgt, redis, unicode, systemd_notify:** for computers. The build for Android makes its plugins separately, in a directory called lib_android. If the one that you need is missing there, the game compiles without it and fails when it starts.
* **legacy_sound:** not on Windows with an ARM processor.
* **notifications:** shows something only on Windows 10 and later.
* **iOS:** none at all. An application for iOS can only use plugins that were linked into the stub, and the normal stub contains none. A script with `#pragma plugin nvgt_sqlite` therefore can't be compiled for iOS, and NVGT shows an error.

If your game should run on iPhones, do without plugins, or leave them out there:

```NVGT
#if_not ios
#pragma plugin unicode
#endif
void main() {
	#if plugin_unicode
	alert("Text", "The unicode plugin is part of this build.");
	#endif
	#if_not plugin_unicode
	alert("Text", "This build does without the unicode plugin.");
	#endif
}
```

Remember that everything that uses the plugin has to be left out too. For saved games you hardly need a database: save_game.nvgt, settings.nvgt and JSON work on every platform.

## Playing together

The `network` class and the internet functions use the same data on every platform, so a player on a phone can meet one on a Mac. Two things to remember:

* Compile all versions from the same scripts and give the protocol a number, so that an old version is refused politely. Players don't update on the same day, especially if a store has to approve the update.
* A phone loses its connection whenever the player leaves the game. Let players come back to their place.

## Making all versions

This is a complete set of commands for a script called orchard.nvgt:

```
nvgt -c -p windows orchard.nvgt
nvgt -c -p linux orchard.nvgt
nvgt -c -p mac orchard.nvgt
nvgt -c -p android orchard.nvgt
nvgt -c -p ios orchard.nvgt
```

The names of the results only differ in their extension, so they don't overwrite each other. This isn't true of `windows` and `windows_arm64`, which both make a .zip file. If you make both, add this to the .nvgtrc file of the project:

```
[build]
output_basename = orchard_$platform
```

How players start the result:

* **Windows:** extract the .zip file completely and start the .exe file. Starting it from inside the .zip file fails, because the sounds aren't there. SmartScreen may warn about an unknown publisher; "More info" leads to the button that starts the game.
* **Linux:** extract the archive, for example with `tar xzf orchard.tar.gz`, and start the program in a terminal with `./orchard`. The archive already marks it as executable.
* **macOS:** open the disk image and copy the application to the Applications folder. An unsigned application is blocked at first and has to be allowed under Privacy and Security in the system settings. Releasing for macOS and iOS explains how to avoid this.
* **Android:** open the .apk file on the phone and allow the installation from this source.
* **iOS:** see Releasing for macOS and iOS.

Write these steps into the manual of your game. For a player who has never installed anything outside of a store, they are the hardest part.

## Testing what you can't run

* **Compile for every platform from the first week.** It takes seconds and finds mistakes in the parts between `#if` and `#endif`, which the compiler doesn't even look at for the other targets.
* **Look into the package.** All of them can be opened: .apk and .ipa files are .zip files with another name. Check that your pack or your sounds are in it, with the right capitals.
* **Keep the rules separate from keys, sounds and speech,** as all game projects in this documentation do. Then the rules can be tested on one computer and are right on all.
* **Simulate a phone** by using nothing but the gestures that you have planned, on a computer with a touch screen, or only the four arrows, enter and escape.
* **Simulate Linux** in a virtual machine or with the Windows Subsystem for Linux. This finds wrong capitals in file names at once.
* **Ask for testers** for the rest, and ask precise questions: does it start, does it speak, do you hear the first sound, is your progress there after a restart, does it survive a phone call?
* **Only promise what somebody has tried.** "Windows and Linux; the Mac version is new, please tell me how it works" is honest and brings you helpers.

## Checklist

1. All paths have slashes and the right capitals.
2. Sounds are in an embedded pack.
3. Nothing is written into the game's directory.
4. Every message uses `speak`, and nothing waits for the screen reader.
5. Each action can be reached without alt, control, insert or the number pad, or the keys can be changed.
6. The instructions fit the controls of the platform.
7. Plugins are left out where they don't exist.
8. The game copes with a pause of any length.
9. It was compiled for each platform, and each package was opened once.
10. Somebody has played it on every platform that you name on the page of your game.
