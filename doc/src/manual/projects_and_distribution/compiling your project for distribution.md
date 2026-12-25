# Compiling your project for distribution
While you develop a game, NVGT reads your .nvgt scripts and runs them directly. Your players don't have NVGT, so before you release the game you compile it. The compiler turns all of the scripts of the project into one program that runs without NVGT, and the bundler puts this program into a package together with the sounds, documents and libraries that the game needs.

By default, compiling mygame.nvgt on Windows produces mygame.zip, which you can give to players as it is. This page explains how to add your sounds to it, how to set the name and identifier of the game, and what the package contains on each system.

## Should you compile?
Compile when you give the game to players:

* They don't need to install NVGT.
* The game keeps working the same way, because it contains the version of NVGT that you compiled it with.
* The source code isn't included, so it can't simply be read or changed. This makes cheating and copying harder, but not impossible.

Share the scripts themselves when others are supposed to read them, for example examples, test scripts for a bug report, or a game with open source code.

## Terms
* An executable is a program file that the operating system can start directly, such as mygame.exe.
* A bundle is a package with everything the game needs, including its executable: a .zip file for Windows, a .tar.gz file for Linux, a disk image for macOS, an .apk file for Android and an .ipa file for iOS.
* A stub is a ready-made program, included with NVGT, to which the compiler attaches your script. There is one for each platform, which is why you can compile for Linux on a Windows computer, for example. If the stub for a platform is missing in NVGT's stub directory, compiling for it fails with a message that names the file. Releases don't contain the one for linux_arm64, and older ones don't contain windows_arm64 either.

## How to compile
There are release and debug builds. A release build is the one to give to players. A debug build also contains debugging information from your scripts, so an error message can tell you where the problem is, but it also makes the program easier for others to analyze.

### Windows
Open the context menu of the main script, the one with the `main` function, in File Explorer. In the Compile Script submenu, choose the platform with release or debug. You can also start nvgtw.exe without a script and choose what to do from its menu.

### macOS
Open the NVGT application. It lets you choose to compile a script in release or debug mode, then the platform, and then the file. In a terminal, use the program inside the application:

```
/Applications/nvgt.app/Contents/MacOS/nvgt -c mygame.nvgt
```

### Command line on any system
```
nvgt -c mygame.nvgt
nvgt -C mygame.nvgt
nvgt -c -p linux mygame.nvgt
```

The first command makes a release build, the second a debug build, and the third a release build for Linux. After `-p` you can write windows, windows_arm64, linux, linux_arm64, mac, android or ios. All of the arguments are listed in Toolkit Configuration.

When it's done, NVGT tells you where it saved the result, normally beside the script and with the same name.

If you package the result as a folder instead of an archive (see the bundle options below), that folder has the name of your script: compiling mygame.nvgt makes a directory called mygame. NVGT replaces this directory if it holds an earlier build. If it holds something else, compilation stops with an error and nothing is deleted. In that case rename the directory, or choose another name for the result with `#pragma compiled_basename`.

## Adding sounds and documents
NVGT can't know which files your scripts load, so you must list them with `#pragma` lines, usually at the top of the main script:

```
#pragma asset "sounds.dat"
#pragma asset "music"
#pragma document "readme.txt"
```

* `asset` is for files that the game uses. If the path is a directory, everything in it is included, as with music in this example.
* `document` is for files that the player should read. The difference matters on macOS, where assets are inside the application but documents are placed beside it in the disk image, where the player finds them. On other systems both are treated the same way.

Relative paths start at the directory of the main script, and the files keep their relative paths in the bundle. To use another path there, write it after a semicolon: `#pragma asset "build/sounds.dat;sounds.dat"`. A path that is absolute or that starts with .. can't be kept, so such a file or directory is stored under its own name: `#pragma asset "../shared/music"` becomes music. Compilation fails if an asset doesn't exist, or if the path after the semicolon is outside of the bundle.

**Put the path in quotes.** They are only necessary if the path contains several spaces in a row or something that looks like a comment, but earlier versions of NVGT also needed them for periods, slashes and hyphens.

Load the files in your script with the same relative path, such as "sounds.dat". This works in the compiled game as well, because it changes to the directory with its assets when it starts.

On Android the assets stay inside the package, and the game starts in its private directory on the device, where they appear as if they were files. You can play and stream them, open packs, use the `file` class, `file_exists`, `find_files`, `glob` and the other functions of this kind, and enter their directories with `chdir`. There are a few differences:
* The package can't be changed. If your game writes to a file with the path of an asset, a real file is created in its private directory, and from then on that one is used. Deleting it makes the asset appear again. An asset itself can't be deleted or moved.
* Capitals matter in the names of assets.
* The dates of assets are not available.
* Databases of the sqlite3 plugin, certificate files, and libraries that open files by themselves need a real file. Copy the asset with `file_copy` first, for example into `DIRECTORY_PREFERENCES`.
* Files with the extensions wav, ogg, opus, mp3, flac, m4a and aac, packs, and other data that hardly gets smaller are stored without compression, so that seeking in them is fast. For any other big file in which you seek, put a dollar sign before the path: `#pragma asset "$world.dat"`.

To try this without a device, put the script alone into an empty directory and run it with the option `-sapp.asset_directory=path`, where path is the directory that contains the assets.

If you prefer to have the sounds inside of the executable, put them in a pack file and use `#pragma embed "sounds.dat"`. An embedded pack is opened by its file name with an asterisk before it, `"*sounds.dat"`. A lone asterisk opens the pack that was embedded first. See the tutorial about pack files for how to create one.

## Configuring the bundler
Other settings are read from configuration files. The usual place is a file called .nvgtrc in the directory of your project. For example:

```
[build]
product_name = My Game
product_identifier = com.example.mygame
product_version = 1.2
windows_bundle = 3
```

Toolkit Configuration describes the other places for these files and lists every option. The most important ones are explained here.

### Kind of package
`windows_bundle`, `linux_bundle`, `mac_bundle` and `ios_bundle` decide what is produced for each platform. 0 produces only the executable, 1 a directory with everything in it (an .app on macOS and iOS), 2 a single file to distribute, which is the default, and 3 both. While you are testing, 1 is useful, because you can start the game without extracting a package first. If you want to use an installer such as Inno Setup, let NVGT make a directory and have the installer include it.

For Android an .apk file is always produced.

### Name and identifier
`product_name` is the name that the player sees on macOS, iOS and Android. Without it, the name of the script is used.

`product_identifier` identifies the game to those systems. It is written like an internet address in reverse, such as com.example.mygame, though the address doesn't have to exist. On Android, for example, it decides which application is replaced by an update and where the game's data is kept. Follow these rules:

* Use at least 2 parts separated by periods, better 3.
* Use only unaccented letters and digits, and begin each part with a letter.
* Never change it after the first release. The system would treat the next version as another game.

If you don't set it, NVGT uses com.NVGTUser. followed by the name of the script. This is fine for testing but not for a release. If you make several games, you can set only the first part, for example `product_identifier_domain = com.example`, in NVGT's global configuration file, and the name of each script is then added to it.

### Version
`product_version` is the version that users see on iOS and Android, for example 1.2.

`product_version_code` is what the system compares to know whether a version is newer. On Android it's a whole number that must be higher in each release. By default NVGT uses the current time in minutes, so you don't need to do anything. On iOS it's 1.0 unless you set it.

NVGT doesn't write version information into Windows executables or macOS applications. If you need it there, for example because you distribute through a store, add it to Windows executables with other tools, for example in a `prepack_command`. For macOS, write it into a file and set the path of this file with `mac_info_plist`.

### Running your own commands
`precommand`, `prepack_command` and `postcommand` run a command of your choice before the executable is written, between writing and packaging it, and at the end. You can use them to create your pack files first or to sign the executable. If a command fails, so does the compilation.

## What the bundle contains
* Windows and Linux: the executable, the assets and documents beside it, and a directory called lib with libraries, if there are any.
* macOS: an application. Inside its Contents directory, the assets are in Resources and the libraries in Frameworks. In a disk image, the documents are beside the application. If you only produce the .app, they are in Resources as well. The disk image is a .dmg file if you compile on a Mac. On other systems NVGT makes an .iso file.
* Android and iOS: the assets and documents are inside of the package.

### Signing
Current systems may warn about programs from unknown developers, or refuse to start them.

* Android: every .apk file must be signed. If you don't configure a keystore, NVGT creates one in your home directory, in a file called .nvgt_android.keystore, and uses it for all of your games. Make a backup of it: without it you can't release an update that installs over an earlier version. For a published game, create a keystore of your own with a safe password, and set `android_signature_cert` and `android_signature_password`.
* macOS and iOS: NVGT signs the application if you set `mac_signature_identity` or `ios_signature_identity`. This usually needs a Mac. Releasing for macOS and iOS describes it step by step.
* Windows: signing is optional. If you have a certificate, `prepack_command_windows` can sign the executable before it's packaged.

Compiling for Android requires parts of the Android SDK (aapt2, zipalign, apksigner and the android.jar file of a platform) and Java. The options that begin with android in Toolkit Configuration tell NVGT where to find them. NVGT also looks for the tools in a directory called android-tools inside its own directory.

## Libraries
NVGT itself needs no other libraries to run a game. Only plugins do. For each `#pragma plugin` line in your scripts, the bundler copies the library of the plugin and those that it depends on. You don't need to list anything.

This isn't possible for iOS. An application there can only use plugins that were linked into the stub when NVGT was built, and the stub in the releases contains none. NVGT therefore reports an error if a script with a plugin is compiled for iOS. Leave the plugin out for iOS with `#if_not ios`.

If you have switched the bundler off and create the package yourself, copy the libraries from the lib directory of NVGT to a directory called lib beside your executable, or directly beside it. For another platform, take them from the directory for that platform, such as lib_linux, lib_mac, lib_windows or lib_android. These are the names on Windows:

* git2nvgt.dll and git2.dll: `#pragma plugin git2nvgt`, access to git repositories.
* legacy_sound.dll, bass.dll, bassmix.dll and bass_fx.dll: `#pragma plugin legacy_sound`, the sound system of earlier versions of NVGT.
* notifications.dll: `#pragma plugin notifications`, toast notifications on Windows.
* nvgt_curl.dll: `#pragma plugin nvgt_curl`, internet requests.
* nvgt_phonon.dll and phonon.dll: `#pragma plugin nvgt_phonon`, simulation of acoustics with Steam Audio.
* nvgt_sqlite.dll: `#pragma plugin nvgt_sqlite`, databases.
* redis.dll: `#pragma plugin redis`, connections to a Redis server.
* systemd_notify.dll: `#pragma plugin systemd_notify`, for services on Linux.
* unicode.dll: `#pragma plugin unicode`, additional functions for Unicode text.

archive.dll and plist-2.0.dll in the same directory are used by the compiler and are not needed by games.

### Verification of plugins
A plugin has access to everything in the script engine, including the code of your game. Somebody could therefore replace the library of a plugin with a modified one that reads what you want to keep private. To make this harder, the compiler stores a digest of each library that the plugins need in the encrypted part of the program. When the program starts, it compares the files with these digests before any of their code runs. If a file next to the program or in its lib directory isn't the right one, or a file that is needed is missing, the program shows an error with the name of the file, suggests to reinstall it, and ends.

Usually you don't need to do anything for this. If you change libraries yourself, these are the rules:

* You can sign libraries after compiling. On Windows and macOS, the digest leaves out the signature and what signing changes in the file, so that a signed library is still accepted. Signing doesn't have to happen before compiling, and NVGT doesn't check whether the signature is valid.
* Any other change needs a new compilation, for example a newer version of a plugin, or a library compressed with UPX or processed with strip. Put the changed library in the lib directory of NVGT for the platform you compile for, or bundle your own copy with a line such as `#pragma asset "mylibs/myplugin.dll;lib/myplugin.dll"`. If there are several, the program accepts each of them.
* If you create the package yourself, take the libraries from the same installation of NVGT that compiled the game.
* If the compiler doesn't find the library of a plugin for the platform you compile for, it shows a warning. The program then loads this library without verifying it.
* Plugins that are linked into the stub have no library that could be replaced.

If you want to replace libraries without compiling the game again, for example while you develop a plugin, turn the verification off with `#pragma config build.verify_plugins=0`. Scripts that you run without compiling them never verify their plugins.

This doesn't make it impossible to read or change your game. Somebody with enough knowledge can still change the program itself so that it doesn't check anything, make the system load other code into the program, or read its memory while it runs. On Windows, the files can't be changed between the check and the moment at which the plugins are loaded. On other systems, there is a very short time in which this is possible. Only the libraries of plugins and those that a plugin declares as needed are verified, not libraries of the system and not those that a script opens with the `library` class.

## Checking what is available at startup
A script can contain a function called `preglobals`, which runs before the global variables are created and before `main`. If it returns false or calls `exit`, the program ends. You can use it to check something without which the game can't run, and to tell the player about it.

The properties `SCREEN_READER_AVAILABLE`, `KEYBOARD_AVAILABLE` and `MOUSE_AVAILABLE` tell whether these parts are available.

```NVGT
bool preglobals() {
	if (!SCREEN_READER_AVAILABLE) {
		alert("Error", "The screen reader components could not be loaded.");
		return false;
	}
	return true;
}
void main() {
	alert("Hello", "Everything is available.");
}
```

## Before you release
1. Make a release build.
2. Copy the package to another directory, or better to another computer without NVGT, and extract it there. A forgotten asset isn't noticed on your own computer if the script finds the file in your project directory.
3. Start the game and play through all of its parts, especially those that load a sound for the first time.
4. Check that saving works. Players may put the game in a directory that they can't write to, so save in a directory of your own rather than beside the program. `DIRECTORY_PREFERENCES("My Company", "My Game")` returns one that is right for the system the game is running on.
5. Read the documents in the bundle once, and check the version number.

## Crediting open source libraries
NVGT contains open source libraries, and the licenses of some of them require that you mention them in your product. Official releases of NVGT contain a document that does this, 3rd_party_licenses.html, in the lib directory. Include it with your game, for example with `#pragma document` and the path to a copy in your project.

The document lists the libraries in NVGT and its plugins, also those that don't require it. It's generated by the script make_osl_document.py in doc/OSL of the source code. The BASS library, which is only used by the legacy_sound plugin, isn't open source. Read its license before you sell a game that uses this plugin.
