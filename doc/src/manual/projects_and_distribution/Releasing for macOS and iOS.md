# Releasing for macOS and iOS

NVGT creates applications for Macs, iPhones and iPads on any computer. To run on other people's devices without trouble, they need a signature. It tells the system who made a program and that nobody has changed it. Without one, a Mac warns the player and an iPhone refuses completely.

This page leads from the script to a signed application. You can prepare everything on Windows or Linux. For the signature itself, you need a Mac, or a separate program that is described in Signing without a Mac. If you tell NVGT which certificate to use, it signs the application each time you compile. Without this, it makes unsigned applications.

**How far this has been tested:** Compiling and the content of the packages were checked. The commands with which NVGT signs were only tested with replacements for Apple's tools, not on a Mac. They follow Apple's documentation, as does the way to an iPhone, which wasn't tried with an NVGT game yet. If a step doesn't work as described, please report it.

## What you need

* **To let friends try a game on a Mac:** nothing. They can allow an unsigned application by themselves.
* **To release for macOS without warnings:** a Mac with Xcode, and a paid membership in the Apple Developer Program.
* **To try a game on your own iPhone:** a Mac with Xcode, a cable, and an Apple account. The free account is enough, but its permission expires after 7 days, and you then have to sign and install the game again.
* **To give it to other people with iPhones:** the paid membership.

## Preparing the game

Do this on the computer on which you develop. Create a file called .nvgtrc in the directory of your project:

```
[build]
product_name = Night Orchard
product_identifier = com.example.nightorchard
product_version = 1.0
product_version_code = 1
```

The identifier connects the game with your certificate, so choose it once and keep it. Use a name that nobody else has, best based on an internet address of your own. Use only letters, digits and periods. Raise `product_version_code` with each package that you give away.

Embed your sounds with `#pragma embed`. Leave out all plugins for iOS, because the application can't load them there. NVGT reports an error if the script uses one. One Game for Every Platform explains both.

### The icon

The icon is a picture that you set with the option `product_icon`, for example `product_icon = icon.png`. NVGT makes all the sizes that macOS and iOS want from this one file. It must be a square .png or .bmp file with at least 1024 by 1024 pixels. On iOS nothing in an icon can be transparent, so such places become white, and the system rounds the corners by itself. Android has its own icon, which this option doesn't change.

If you can't see the picture, ask somebody to describe the result, best on the home screen of a real phone, where it's small.

### Texts about permissions

macOS and iOS only let a program record if it says why. The system shows this text when the game opens a microphone for the first time. NVGT writes a general sentence with the name of the game. If your game records, write a better one that says what happens with the recording:

```
microphone_usage = Night Orchard records your voice for the high score list.
```

Reading `motion_sensor` doesn't need a text according to Apple's documentation, which asks for one for step counters and similar functions. If iOS or the App Store demands it nevertheless, set `ios_motion_usage`.

### Compiling

Now compile the game:

```
nvgt -c -p mac orchard.nvgt
nvgt -c -p ios orchard.nvgt
```

The first command makes orchard.dmg on a Mac and orchard.iso on another system, the second orchard.ipa.

If you compiled on another computer, copy these files to the Mac as they are. Don't extract them on Windows, because the permission to run the program would be lost.

## Playing an unsigned game on a Mac

1. Open the disk image and copy the application to the Applications folder.
2. Open it. macOS says that it can't check the application. Close the message.
3. Open the system settings, go to Privacy and Security, find the message about the application near the end, and choose to open it anyway.
4. Confirm with your password.

This is necessary only once. The wording changes from one version of macOS to the next, so describe the way to your players in general terms.

## Signing for macOS

Apple calls the complete procedure notarization. You sign the application, Apple's computers examine it automatically, and you attach the result. It isn't a review of the content, and it usually takes minutes.

### Once: certificate and password

1. In the settings of Xcode, add your Apple account. Under Manage Certificates, create a certificate of the type Developer ID Application.
2. List your certificates in the terminal. The name in quotation marks is what you need below:

```bash
security find-identity -v -p codesigning
```

3. On the website of your Apple account, create a password for applications. Then store it under a name of your choice, here nvgt-notary, so that you never have to write it into a script. The team ID is the code in parentheses in the name of your certificate:

```bash
xcrun notarytool store-credentials "nvgt-notary" --apple-id "you@example.com" --team-id ABCDE12345
```

The command asks for the password.

### Once: the entitlements

Signed programs run with additional protection, called the hardened runtime. What a program may do in spite of it is written in a list of entitlements. NVGT uses the same ones as for itself:

* `com.apple.security.cs.allow-jit` and `com.apple.security.cs.disable-executable-page-protection` for the script engine.
* `com.apple.security.device.audio-input` for the microphone.

If your game needs others, write a list of your own. It replaces the one of NVGT, so repeat what you want to keep. Save it, for example, as entitlements.plist in the directory of your project, and set `mac_signature_entitlements = entitlements.plist`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>com.apple.security.cs.allow-jit</key>
		<true/>
	<key>com.apple.security.cs.disable-executable-page-protection</key>
		<true/>
</dict>
</plist>
```

### For each release

Tell NVGT the name of your certificate and the name under which you stored the password, in the .nvgtrc file on your Mac:

```
[build]
mac_signature_identity = Developer ID Application: Your Name (ABCDE12345)
mac_notary_profile = nvgt-notary
```

Then compile on the Mac as usual:

```bash
nvgt -c -p mac orchard.nvgt
```

NVGT now does the following before it makes the disk image:

1. It signs the libraries and other programs in the application, then the application itself.
2. It checks the signature.
3. It sends the application to Apple and waits for the answer.
4. It attaches the result to the application.

If Apple refuses, compiling fails, and the error contains Apple's explanation. Without `mac_notary_profile`, NVGT only signs, which is enough to try the game on your own Mac.

The disk image itself isn't signed. macOS examines the application in it.

Finally, download the file from the place where your players will get it, best on another Mac, and open it. Only a downloaded file is examined like that of a player.

### Signing without NVGT

You can also do the same steps yourself, for example if you compiled on another system. Copy the application from the disk image to an empty directory, because the image itself can't be changed, and open a terminal there. This needs the file entitlements.plist from above:

```bash
# 1. Sign the libraries, if there are any, and then the application.
codesign --force --options runtime --timestamp -s "Developer ID Application: Your Name (ABCDE12345)" orchard.app/Contents/Frameworks/*.dylib
codesign --force --options runtime --timestamp --entitlements entitlements.plist -s "Developer ID Application: Your Name (ABCDE12345)" orchard.app
# 2. Check the signature.
codesign --verify --deep --strict --verbose=2 orchard.app
# 3. Make a new disk image and sign it too.
hdiutil create -srcfolder orchard.app orchard.dmg
codesign --force --timestamp -s "Developer ID Application: Your Name (ABCDE12345)" orchard.dmg
# 4. Send it to Apple and wait for the answer.
xcrun notarytool submit orchard.dmg --keychain-profile "nvgt-notary" --wait
# 5. Attach the result.
xcrun stapler staple orchard.dmg
```

If you have documents for the player, such as a manual, put the application and the documents into one directory and give this to `hdiutil` instead of orchard.app.

If step 4 ends with the status Invalid, ask for the reasons. The answer to step 4 contains the id:

```bash
xcrun notarytool log <id> --keychain-profile "nvgt-notary"
```

Every change to the application makes its signature invalid. Change first, then sign.

### Signing without a Mac

[rcodesign](https://gregoryszorc.com/docs/apple-codesign/stable/) is a free program by other developers that can sign and notarize on Windows and Linux. NVGT doesn't contain it, but uses it if you tell it where it is. It reads files instead of the keychain of a Mac:

```
[build]
rcodesign = C:\tools\rcodesign.exe
rcodesign_password_file = C:\keys\password.txt
mac_signature_identity = C:\keys\developer-id.p12
mac_notary_profile = C:\keys\api-key.json
```

* `mac_signature_identity` and `ios_signature_identity` are here the paths of files with a certificate and its private key, either .p12 or .pem.
* `rcodesign_password_file` is a text file that contains nothing but the password of the .p12 file.
* `mac_notary_profile` is the file that the command `rcodesign encode-app-store-connect-api-key` makes from an API key of App Store Connect.

Whoever has these files can sign in your name. Keep them outside of the directory of your project, and never publish them or put them into an archive with your source code.

## Getting a game onto an iPhone

An iPhone runs an application only if it contains a provisioning profile. This is a file from Apple which says: this developer may run this identifier on these devices until this day. The easiest way to get one is to let Xcode make it for an empty application with the same identifier.

### Once: the profile

1. Connect the iPhone to the Mac with a cable, unlock it, and trust the computer.
2. In Xcode, create a new project from the template for an iOS app. The name doesn't matter.
3. In the section Signing and Capabilities of the target, switch on automatic signing, choose your team, and enter exactly the identifier from your .nvgtrc file, here com.example.nightorchard.
4. Choose your iPhone as the destination and run the project. If the phone says that developer mode is needed, switch it on in its settings under Privacy and Security, restart it, and confirm. This switch only appears after the phone was connected to Xcode.
5. With a free account, the phone may also ask you to trust the developer. This is in its settings, under General, in the section about VPN and device management.
6. When the empty application appears on the phone, everything that you need exists. In Xcode, choose Show Build Folder in Finder from the Product menu. Look into Products, then Debug-iphoneos. In the context menu of the application there, choose Show Package Contents, and copy the file embedded.mobileprovision into a working directory of your own.

### For each version

Add this to the .nvgtrc file on your Mac. The path of the profile is relative to the script:

```
[build]
ios_signature_identity = Apple Development: Your Name (ABCDE12345)
ios_provisioning_profile = embedded.mobileprovision
```

The name is again in the list of `security find-identity -v -p codesigning`. For an iPhone of your own it begins with Apple Development.

Then compile on the Mac, find the phone and install the game:

```bash
nvgt -c -p ios -sbuild.ios_bundle=3 orchard.nvgt
xcrun devicectl list devices
xcrun devicectl device install app --device "Name of the iPhone" orchard.app
```

NVGT puts the profile into the application, takes the entitlements that the profile permits, and signs with them. It tells you if the profile has expired or belongs to another identifier. If you want to choose the entitlements yourself, set the path of a list with `ios_signature_entitlements`.

Then disconnect the cable and start the game from the home screen.

### What NVGT tells the system

The file Info.plist in the application describes the game to iOS. NVGT writes what is needed to install and start it. These options change it:

* `ios_minimum_version`: the oldest system on which the game runs. It can't be older than what NVGT itself needs, which is iOS 16.
* `ios_devices`: iphone, ipad or both.
* `ios_orientations`: in which directions the player can hold the device. The names are portrait, portrait_upside_down, landscape_left and landscape_right, and by default all are allowed. Gestures and motion sensors depend on it, so a game that is played in one position should name only this one. An iPhone without a home button never turns the screen upside down, even if you allow it.
* `product_icon`: the icon.
* `microphone_usage` and `ios_motion_usage`: see Texts about permissions, above.

The game also asks for the whole screen with the entry `UIRequiresFullScreen`. On an iPad, this keeps the system from showing it next to another application or in a small window, and makes it respect `ios_orientations`. Apple calls this entry deprecated, and says that a future system will ignore it. If the stub was made with the tools for iOS 27 or newer, the size can change in spite of it, also on an iPhone. NVGT then adds `UIRequiresFullScreenIgnoredStartingWithVersion`, so that this works as in other applications. So don't rely on the size of the screen: call `get_window_width()` and `get_window_height()` when you need it, not only once at the beginning.

For everything else, write a file with the additional entries, and set its path with `ios_info_plist`. Its entries replace those of NVGT with the same name. This one says that the game doesn't use encryption that must be reported, and explains why it looks for other players in the local network:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>ITSAppUsesNonExemptEncryption</key>
		<false/>
	<key>NSLocalNetworkUsageDescription</key>
		<string>Night Orchard looks for other players in your network.</string>
</dict>
</plist>
```

Whether the first statement is true for your game is something that only you can answer.

### First things to try on the phone

1. Start it with VoiceOver on, and once with VoiceOver off.
2. Do the gestures arrive? With VoiceOver on, they should go directly to the game.
3. Do you hear sounds and speech, also when the switch for silent mode is on?
4. Go to the home screen and come back. Then let somebody call you. Are the sounds there again each time?
5. Is the progress still there after you have removed the game from the application switcher and started it again?

The source code of NVGT contains the script test/interact/iphone.nvgt. It tries the dialogs, speech, gestures, motion sensors, recording and interruptions one after the other, and copies a summary at the end. If something in your game doesn't work, compile and install this script the same way. It shows whether the problem is in NVGT, and its summary helps us to correct it.

Don't end the game with `exit` from a menu item on iOS. Apple advises against it, and players may take it for a crash. Leave the item Quit out there with `#if_not ios`.

## Giving an iOS game to others

With the paid membership, there are two ways:

* **Registered devices:** You enter the identification numbers of up to 100 iPhones per year on Apple's website, create a profile for them, and give NVGT this profile and an Apple Distribution certificate. The rest is as above. This is good for a few testers.
* **TestFlight and the App Store:** Apple checks the application and distributes it. Sign with an Apple Distribution certificate and a profile for the App Store, and upload the .ipa file with Apple's program Transporter. This way wasn't tried with an NVGT game yet.

For the store, a game needs more than for your own phone:

* An icon, set with `product_icon`. The store only accepts it from an asset catalog, a kind of file that nothing but Xcode can make. NVGT therefore makes the catalog when you compile on a Mac with Xcode, and warns you if this fails. On other systems the application only gets the icons for the devices.
* Versions that consist of digits and periods, such as 1.2.1. `product_version_code` must be higher with each upload.
* A stub that was made with a recent version of Apple's tools. Since April 2026 this is Xcode 26. If you use an older release of NVGT, the store may refuse the game, and only a newer release helps.
* A privacy manifest, a file called PrivacyInfo.xcprivacy that says which data the game collects and why it uses certain functions of the system, such as those for the dates of files. Write it according to [Apple's description](https://developer.apple.com/documentation/bundleresources/privacy-manifest-files) and add it with `#pragma asset "PrivacyInfo.xcprivacy"`. NVGT can't write it, because it's a statement about your game.
* Texts about permissions that tell the truth about your game.

Plan for this early. If a store is essential for your project, try the way with a tiny game before you write the large one.

## When something fails

* **"resource fork, Finder information, or similar detritus not allowed"** while signing: remove additional information from the files with `xattr -cr` and the name of the application, then sign again. NVGT does this by itself when it signs.
* **The identity isn't found:** The name must be exactly the one from the list, including the code in parentheses. If the list is empty, the certificate was created on another Mac.
* **The iPhone refuses with a message about the profile or the signature:** The phone must be in the profile, and the certificate must be the one that the profile was made for. To see what a profile contains, use `security cms -D -i embedded.mobileprovision`.
* **The installation succeeds, but the game closes at once:** Try a script that contains nothing but an `alert`. If this works, the problem is in your game, otherwise in the package.
* **"The application is damaged"** on a Mac: The application was changed after it was signed, or it was extracted on Windows.
