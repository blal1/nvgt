# Toolkit Configuration
You can change how NVGT runs and compiles your scripts in three ways: with command line arguments, with configuration files, and with `#pragma` directives in the script itself. This page lists all of the options.

All of this concerns NVGT itself, that is, the program that runs and compiles scripts. A compiled game doesn't read any of these configuration files, and it receives all of its command line arguments unchanged. If your game needs settings of its own, have it load them itself, for example with the settings.nvgt include or a `json_object`.

## Command line arguments
Most arguments have a short form and a long form.

* The short form is a hyphen and one letter, and the letter's case matters. If the argument takes a value, it follows directly or after a space: `-pwindows` or `-p windows`.
* The long form is two hyphens and a name. If the argument takes a value, it follows an equals sign or a space: `--platform=windows`.

Put a space between arguments, and give the script after them: `nvgt -c -pwindows mygame.nvgt`. Two hyphens on their own end NVGT's arguments. Everything after them is passed to the script, which finds it in the `ARGS` array from index 1 on: `nvgt mygame.nvgt -- first second`.

### Argument list
`nvgt --help` prints the list for the version you have installed.

* -c, --compile: compile the script in release mode.
* -C, --compile-debug: compile the script in debug mode.
* -pplatform, --platform=platform: the platform to compile for: auto (the one you are using, which is the default), windows, windows_arm64, linux, linux_arm64, mac, android or ios. The file for the platform must exist in NVGT's stub directory. See One Game for Every Platform for what each of them needs.
* -q, --quiet: print nothing when compilation succeeds.
* -Q, --silent: print nothing about compilation, not even errors, nor the message about an exception that wasn't caught. Meant for automation, where the exit code tells whether it worked.
* -d, --debug: run the script with the debugger, see Debugging Scripts.
* --dap[=port]: let an editor debug the script with the Debug Adapter Protocol, over stdin and stdout or over a port of this computer, see Debugging Scripts.
* -wlevel, --warnings=level: what to do with script warnings: 0 ignores them (default), 1 prints them, 2 treats them as errors.
* -apath, --asset=path: bundle an asset when compiling, like `#pragma asset`. Can be repeated.
* -Apath, --asset-document=path: bundle a document when compiling, like `#pragma document`. Can be repeated.
* -iscript, --include=script: include an additional script, like `#include`. Can be repeated.
* -Idirectory, --include-directory=directory: add a directory to search for included scripts. Can be repeated.
* -sname=value, --set=name=value: set any of the configuration options listed below, for example `-sbuild.windows_bundle=1`. Can be repeated.
* -Spath, --settings=path: load an additional configuration file. Can be repeated.
* -P[path], --generate-predefined[=path]: write a description of NVGT's functions and classes that code editors can use for completion. The default file name is as.predefined. Because the path is optional, it can't be separated by a space. If you also give a script, as in `nvgt -P mygame.nvgt`, the plugins that it loads are included, and the script must compile without errors.
* --callbacks: run the script with the `app_init`, `app_iterate`, `app_event` and `app_quit` functions.
* --legacy: run the script with its `main` function.
* -V, --version: print version information and exit.
* -h, --help: print the list of arguments.

## Configuration files
Options that you always want can be put in a configuration file, either for one project or for everything you do with NVGT.

### Loaded configuration files
When several files set the same option, the first in this list wins. Options given on the command line, such as with -s, win over all of them. `#pragma config` in the script wins over everything else, including the command line.

1. Files named after the script, in the same directory: mygame.properties, mygame.ini or mygame.json for mygame.nvgt.
2. A file called .nvgtrc, in ini format, in the directory of the script or the nearest parent directory that has one. This is the usual place for the options of a project.
3. Files named after the running NVGT program, in its directory or a parent: for example nvgt.ini, nvgt.json or nvgt.properties, or nvgtw.ini for the version of NVGT without a console on Windows.
4. config.ini, config.properties and config.json in NVGT's own directory. These apply to both programs.

A file given with -S comes after files 1 and 2, but before config.ini and the others in the last place.

If you use more than one format under the same name, all of the files are loaded. Avoid setting the same option in 2 of them.

### Supported configuration formats
Option names consist of a section and a name, such as `build.windows_bundle`. The three examples below do the same thing in the three formats.

#### ini
```
[application]
quiet

[scripting]
compiler_warnings = 1
allow_multiline_strings
```

An option that is only switched on doesn't need a value. Backslashes have no special meaning, so Windows paths can be written as they are, but it also means that you can't write a line break as \n. Lines that begin with a semicolon are comments. You can also leave out the section line and write the full name, as in `build.windows_bundle = 1`, as long as it comes before the first section.

Upper and lower case are not distinguished in this format, so `quiet` in an ini file or .nvgtrc also counts as `QUIET`.

#### json
```
{
	"application": {
		"quiet": ""
	},
	"scripting": {
		"compiler_warnings": 1,
		"allow_multiline_strings": ""
	}
}
```

This format is convenient when another program writes the file. Every option needs a value, and backslashes in paths must be doubled.

#### properties
```
application.quiet
scripting.compiler_warnings=1
scripting.allow_multiline_strings
```

Each line has the full name of an option. Backslash sequences such as \n are understood, so backslashes in paths must be doubled. Lines that begin with # are comments.

### Available configuration options
There are 2 kinds of options. Those listed below with a type take a value. The others are switches: they are on as soon as they are present, **whatever their value is**. `quiet = 0` and `"quiet": false` switch the option on too. To switch one off, remove it.

#### application
* as_debug: run scripts with the debugger, same as the -d argument.
* compilation_message_template = string: how errors and warnings are written, see the remarks at the end.
* gui: show information in message boxes instead of printing it. This is always on in nvgtw.exe.
* quiet: print nothing when compilation succeeds, same as the -q argument.
* QUIET: print as little as possible, same as the -Q argument.

#### app
* callback_mode = boolean: true runs the script with `app_init` and the other callback functions, false with `main`. Without it, NVGT decides from the functions that the script has. The --callbacks and --legacy arguments do the same.
* asset_directory: treat the files of this directory like the assets in an Android package, to test a game on a computer. They appear in the directory of the script, where a real file with the same path comes first, and are never changed. This only works for scripts that aren't compiled, and not together with no_auto_chdir.
* no_auto_chdir: don't change to the script's directory when it starts, same as `#pragma no_auto_chdir`.

#### build
These options control how a game is compiled and packaged. They are explained in Compiling your project for distribution.

General:

* no_success_message: don't show the message that says that compilation succeeded.
* output_basename = string, default the script's name: the path of the result without its extension. `$platform` in it is replaced with the name of the platform. By default `_arm64` is added when you compile for linux_arm64, so that the package for x64 isn't overwritten. If you set this option, nothing is added.
* microphone_usage = string, default a sentence with the name of the game: the text with which macOS and iOS explain to the user why the game wants to record.
* product_icon = string: the path to a square .png or .bmp file with at least 1024 by 1024 pixels, from which the icon for macOS and iOS is made.
* product_identifier = string, default com.NVGTUser. followed by the script's name: identifies your game on macOS, iOS and Android, such as com.example.mygame.
* product_identifier_domain = string, default com.NVGTUser: the beginning of the default product identifier. Used only if product_identifier isn't set.
* product_name = string, default the script's name: the name of the game as shown to users on macOS, iOS and Android.
* product_version = string, default 1.0: the version shown to users on iOS and Android.
* product_version_code: the version that the system compares to know what is newer. On Android it's an integer that must grow with each release, by default the number of minutes since 1970. On iOS it's a string, by default 1.0.
* shared_library_excludes = string: parts of the names of shared libraries that should not be bundled even though a plugin asks for them, separated by spaces, commas or semicolons.
* shared_library_recopy: delete the library directory of the bundle and copy all of the libraries again, instead of only those that are newer.
* verify_plugins = boolean, default true: whether the compiled program refuses to load a library of a plugin that isn't the one it was compiled with. See Verification of plugins in Compiling your project for distribution.

What to produce:

* windows_bundle = integer, default 2: 0 only the executable, 1 a folder, 2 a .zip file, 3 both the folder and the .zip file. With 1 or 3, a folder left by an earlier build is replaced. If a folder of that name doesn't contain the executable of an earlier build, compiling fails and nothing is deleted.
* linux_bundle = integer, default 2: 0 only the executable, 1 a folder, 2 a .tar.gz file, 3 both the folder and the .tar.gz file. The same rule about an existing folder applies.
* mac_bundle = integer, default 2: 0 only the executable, 1 an .app, 2 a disk image, 3 both. The disk image is a .dmg file when you compile on a Mac and an .iso file otherwise. With 1 or 3, an .app of the same name is replaced without a question.
* ios_bundle = integer, default 2: 0 only the executable, 1 an .app, 2 an .ipa file, 3 both.
* windows_console: produce a console program on Windows, same as `#pragma console`.

Commands to run while compiling:

* precommand = string: a system command to run before the compiled program is written.
* prepack_command = string: a system command to run after the program has been written but before it's packaged.
* postcommand = string: a system command to run after everything else.

If one of the commands fails, compilation stops with an error. Each of them also exists for one platform, and for one platform in debug or release mode, for example `precommand_windows` and `precommand_windows_release`. Only the most specific one that is set is run.

Android:

* android_home = string, default the ANDROID_HOME environment variable: the directory of the Android SDK. If neither is set, NVGT looks where Android Studio and Visual Studio install it.
* android_install = integer, default 1: whether to install the game on a connected device after it has been signed: 0 no, 1 ask, 2 without asking if exactly one device is connected. NVGT can only ask when it shows message boxes, so when it runs in a terminal, 1 doesn't install anything.
* android_java_home = string, default the JAVA_HOME environment variable: the directory of a Java installation.
* android_manifest = string: the path to an AndroidManifest.xml file to use instead of the one that comes with NVGT.
* android_path = string, default the PATH environment variable: where to look for the Android tools. NVGT also looks in a directory called android-tools inside its own directory.
* android_permissions = string: permissions to add to the manifest, separated by spaces, commas or semicolons, such as android.permission.RECORD_AUDIO for a game that uses the microphone.
* android_signature_cert = string, default a file called .nvgt_android.keystore in your home directory: the keystore used to sign the game. The default one is created when it's first needed.
* android_signature_password = string, default pass:android: the password of the keystore, preceded by `pass:`.
* android_signature_info = string, default cn=NVGT: the name put in the keystore when NVGT creates it.

macOS and iOS. All of these are explained in Releasing for macOS and iOS. Paths are relative to the directory of the script:

* apple_tools = string, default /usr/bin on a Mac: the directory that contains codesign, ditto, xattr and xcrun.
* ios_devices = string, default iphone, ipad: the devices that the game is made for, separated by spaces, commas or semicolons.
* ios_info_plist = string: the path to a property list whose entries are added to the Info.plist file of the application. They replace entries of NVGT with the same name.
* ios_minimum_version = string, default the oldest version that the stub supports: the oldest version of iOS that the game can be installed on. Compiling fails if the stub needs a newer one.
* ios_motion_usage = string: the text with which iOS explains why the game reads data about motion.
* ios_orientations = string, default portrait, portrait_upside_down, landscape_left, landscape_right: how the device can be held, separated by spaces, commas or semicolons.
* ios_plugins = string: the names of plugins that are linked into your own stub for iOS, separated by spaces, commas or semicolons. If a script uses any other plugin, it can't be compiled for iOS.
* ios_provisioning_profile = string: the path to the .mobileprovision file for the game. Needed to sign it.
* ios_signature_entitlements = string, default what the profile permits: the path to a property list with the entitlements of the game.
* ios_signature_identity = string: the name of the certificate to sign the game with. If it isn't set, the game isn't signed.
* mac_info_plist = string: like ios_info_plist, for macOS.
* mac_notary_profile = string: the name under which the command `xcrun notarytool store-credentials` stored your password. If it's set, the signed game is notarized by Apple.
* mac_signature_entitlements = string, default a list made by NVGT: the path to a property list with the entitlements of the game.
* mac_signature_identity = string: the name of the certificate to sign the game with, or a hyphen to sign without a certificate, which is only useful on your own Mac. If it isn't set, the game isn't signed.
* rcodesign = string: the path to the program rcodesign, which then signs instead of Apple's tools, also on Windows and Linux. The options for the identities and the notary profile are then paths to files.
* rcodesign_password_file = string: the path to a text file with the password of the certificate, for rcodesign.

If an identity is set, but the game can't be signed on this computer, compiling fails. To compile without a signature, add `-sbuild.mac_signature_identity=` or `-sbuild.ios_signature_identity=` to the command.

#### scripting
These options change the AngelScript engine. Leave them alone unless you have a reason, because included scripts are written for the default settings. The [AngelScript documentation](https://www.angelcode.com/angelscript/sdk/docs/manual/doc_adv_custom_options.html) describes the underlying properties.

Switches:

* allow_implicit_handle_types: experimental, treat every variable of a class type as if it were declared as a handle.
* allow_multiline_strings: let ordinary strings span several lines.
* allow_unicode_identifiers: allow characters outside of ASCII in the names of variables and functions.
* disable_bool_conversion_mode: where a condition is expected, don't use the `opConv` conversion to bool of a class.
* disable_foreach: don't treat `foreach` as a keyword, for old scripts that use it as a name.
* disable_integer_division: make the division of 2 integers produce a floating point result.
* disable_script_class_gc: exclude classes written in scripts from garbage collection. Objects that refer to each other in a circle are then never freed.
* disallow_empty_list_elements: make an empty item in a list such as `{1, , 3}` an error.
* disallow_global_vars: make global variables an error.
* disallow_value_assign_for_ref_type: make assigning the value of an object of a reference type an error.
* do_not_optimize_bytecode: switch off the optimization of the compiled code.
* expand_default_array_to_template: write `array<string>` instead of `string[]` in error messages.
* ignore_duplicate_shared_interface: allow a shared interface to be declared more than once.
* private_prop_as_protected: let child classes access the private properties of their parent.
* require_enum_scope: require the name of the enum before its values, as in `enumname::value`.
* use_character_literals: make a character in single quotes, such as 'a', an integer with its code instead of a string.

Options with an integer:

* alter_syntax_named_args, default 2: how to write named arguments in a function call: 0 allows only a colon, 1 also allows an equals sign but gives a warning, 2 allows both.
* always_impl_default_construct, always_impl_default_copy and always_impl_default_copy_construct, default 0: whether classes automatically get a default constructor, an assignment operator and a copy constructor: 0 follows the rules of the language, 1 always, 2 never.
* compiler_warnings, default 0: same as the -w argument.
* heredoc_trim_mode, default 1: when to remove the blank beginning and end of strings in triple quotes: 0 never, 1 if the string has several lines, 2 always.
* init_call_stack_size, default 10: the initial size of the call stack of each script context.
* init_stack_size, default 4096: the initial size in bytes of the stack of each script context.
* max_call_stack_size, default 100000: how many calls of script functions can be nested in each script context before a stack overflow exception is thrown, which stops a function that calls itself forever. 0 removes this limit, though the script engine itself may still stop at 1,000,000 calls.
* max_nested_calls, default 10000: how deeply NVGT and the script can call each other in turn, for example a sort callback that sorts with another callback, before a stack overflow exception is thrown. It doesn't limit script functions that call script functions directly: use max_call_stack_size for this.
* max_stack_size, default 268435456 (256 MB): the maximum size in bytes of the stack of each script context, 0 for no limit.
* member_init_mode, default 0: when class members that are given a value in their declaration receive it: 0 after the constructor of the parent class has been called, 1 at the beginning of the constructor.
* property_accessor_mode, default 3: how `get_` and `set_` functions can be used as properties: 0 not at all, 1 only for those built into NVGT, 2 for script functions as well, 3 for script functions declared with the `property` keyword.

## `#pragma` directives
A `#pragma` line in a script gives NVGT an instruction that isn't part of the program's code. It can appear in the main script or in any script that it includes, and it applies to the whole program. An unknown directive is a compilation error.

**Put quotes around any value that contains spaces.** Other values work without quotes, but quotes never do any harm, so the simplest habit is to put them around every path. Earlier versions of NVGT split a value without quotes into words at every period, slash or hyphen, so scripts that should also compile with them need the quotes.

```
#pragma asset "sounds.dat"
#pragma document "documents/readme.txt;readme.txt"
#pragma plugin nvgt_curl
#pragma config "build.product_version = 1.2"
```

### Available directives
* `#pragma asset "<path>"`: add a file or directory that the game uses to the bundle. Relative paths start at the directory of the main script. To give it another name in the bundle, write that name after a semicolon: `"data/sounds.dat;sounds.dat"`. A dollar sign before the path, as in `#pragma asset "$music"`, stores it without compression in .zip, .apk and .ipa packages. In an .apk, sounds, packs and other data that hardly gets smaller are always stored this way.
* `#pragma document "<path>"`: the same for files meant for the player to read, such as a manual.
* `#pragma embed "<packname>"`: put a pack file into the executable itself.
* `#pragma include "<directory>"`: search for included scripts in this directory as well.
* `#pragma plugin <name>`: load a plugin, by the name of its library without the extension.
* `#pragma stub <name>`: choose the stub to compile with, see the remarks below.
* `#pragma compiled_basename "<name>"`: the name of the result without its extension, same as the option build.output_basename. `"*"` goes back to the default.
* `#pragma bytecode_compression <level>`: how strongly the compiled script is compressed, from 0 for not at all to 9.
* `#pragma config "<name> = <value>"`: set one of the configuration options from this page, such as those of the build section.
* `#pragma console`: produce a console program on Windows, for games or tools that print text.
* `#pragma namespace sound <namespace>`: put NVGT's built in sound system in a namespace, so that its names are free for something else. `sound` is the only part of NVGT that this works for. See the remarks below.
* `#pragma no_auto_chdir`: don't change to the script's or program's directory when it starts. Relative paths then start at the directory that the user started it from, which is what command line tools usually need.

### Conditional compilation
`#if <word>` and `#endif` include the lines between them only if the word is defined. NVGT defines the name of the platform you compile for, or of the one you are using when you just run the script, and `plugin_<name>` for each `#pragma plugin` that comes earlier in the script. More words are listed in Operator Precedence and CLI Reference.

## Remarks on complex options

### application.compilation_message_template
This option controls the format of errors and warnings. The default is:

`file: %s\r\nline: %u (%u)\r\n%s: %s\r\n`

The codes that begin with a percent sign are replaced, in this order, with the file name, the line, the column, the type of the message and the message itself. The codes for the line and the column must be `%u`, the others `%s`. To use another order, put the number of the value in square brackets, counting from 0:

`%[1]u %[2]u %[0]s; %[3]s: %[4]s`

This writes the line, the column, the file name, the type and the message on one line. NVGT adds a line break after each message by itself. \r\n only means a line break in a .properties or .json file.

### platform and stub selection
NVGT compiles a game by attaching the compiled script to a program that has been built in advance, the stub. The platform decides for which system that program is, and the stub which variant of it is used. The files are in the stub directory of your NVGT installation and are called nvgt_, the platform, and if a variant is chosen, an underscore and its name, followed by .bin. For platform windows, `#pragma stub nc` therefore selects nvgt_windows_nc.bin.

* Without `#pragma stub`, the default stub is used.
* nc doesn't contain the script compiler, so the game can't compile further scripts while it runs. It's available for desktop platforms and Android.
* upx is compressed with UPX. It exists only for x64 Windows, and only if whoever built NVGT enabled it.

If the file for a platform isn't in the directory, you can't compile for that platform. The stub must have the same version as the compiler: a program made with a stub of another version shows an error that says so when it starts, and ends with exit code 65.

### using the legacy sound plugin
The legacy_sound plugin defines classes with the same names as NVGT's own sound system, so the two can't be used together unless one of them is moved out of the way:

```
#pragma namespace sound new_audio
#pragma plugin legacy_sound
```

After this, `sound` means the class of the plugin, and `new_audio::sound` the one that is built into NVGT. You can choose any name for the namespace.

### bundle naming and versioning
The product options decide how the system and the user see your game. Set at least product_identifier and product_name before you release a game for macOS, iOS or Android, and don't change the identifier afterwards, because the system would then treat the next version as a different application. See Compiling your project for distribution.
