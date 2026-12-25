# Releasing for macOS and iOS

NVGT creates applications for Macs, iPhones and iPads on any computer, but it doesn't sign them. A signature tells the system who made a program and that nobody has changed it. Without one, a Mac warns the player and an iPhone refuses completely.

This page leads from the script to a signed application. You can prepare everything on Windows or Linux. For the signature itself, you need a Mac.

**How far this has been tested:** Compiling and the content of the packages were checked. The commands for signing are Apple's own, and for macOS they are the same ones with which NVGT itself is released. The way to an iPhone was put together from Apple's documentation and wasn't tried with an NVGT game yet. If a step doesn't work as described, please report it.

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

Embed your sounds with `#pragma embed`. Leave out all plugins for iOS, because the application can't load them there. One Game for Every Platform explains both.

Then compile:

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

Signed programs run with additional protection, called the hardened runtime. What a program may do in spite of it is written in a list of entitlements. Save this as entitlements.plist:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>com.apple.security.cs.allow-jit</key>
		<true/>
	<key>com.apple.security.cs.disable-executable-page-protection</key>
		<true/>
	<key>com.apple.security.device.audio-input</key>
		<true/>
</dict>
</plist>
```

These are the entitlements that NVGT uses for itself. If your game doesn't record, you can leave out the one about audio input.

### For each release

Copy the application from the disk image to an empty directory and open a terminal there. The disk image itself can't be changed.

```bash
# 1. Sign the application and the libraries in it.
codesign --deep --force --options runtime --timestamp --entitlements entitlements.plist -s "Developer ID Application: Your Name (ABCDE12345)" orchard.app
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

Finally, download the file from the place where your players will get it, best on another Mac, and open it. Only a downloaded file is examined like that of a player.

### A game that uses the microphone

macOS and iOS only let an application record if it says why. The application made by NVGT doesn't contain such a sentence. Add it before you sign:

```bash
/usr/libexec/PlistBuddy -c 'Add :NSMicrophoneUsageDescription string "Night Orchard records your voice for the high score list."' orchard.app/Contents/Info.plist
```

Every change to the application makes its signature invalid. Change first, then sign.

## Getting a game onto an iPhone

An iPhone runs an application only if it contains a provisioning profile. This is a file from Apple which says: this developer may run this identifier on these devices until this day. The easiest way to get one is to let Xcode make it for an empty application with the same identifier.

### Once: the profile

1. Connect the iPhone to the Mac with a cable, unlock it, and trust the computer.
2. In Xcode, create a new project from the template for an iOS app. The name doesn't matter.
3. In the section Signing and Capabilities of the target, switch on automatic signing, choose your team, and enter exactly the identifier from your .nvgtrc file, here com.example.nightorchard.
4. Choose your iPhone as the destination and run the project. If the phone says that developer mode is needed, switch it on in its settings under Privacy and Security, restart it, and confirm. This switch only appears after the phone was connected to Xcode.
5. With a free account, the phone may also ask you to trust the developer. This is in its settings, under General, in the section about VPN and device management.
6. When the empty application appears on the phone, everything that you need exists. In Xcode, choose Show Build Folder in Finder from the Product menu. Look into Products, then Debug-iphoneos. In the context menu of the application there, choose Show Package Contents, and copy the file embedded.mobileprovision into a working directory of your own.

### Once: the entitlements

The signature must contain what the profile permits. Extract it in the working directory:

```bash
security cms -D -i embedded.mobileprovision -o profile.plist
/usr/libexec/PlistBuddy -x -c 'Print :Entitlements' profile.plist > ios-entitlements.plist
```

Open ios-entitlements.plist and look at `application-identifier`. It must end with your complete identifier. If it ends with an asterisk, replace the asterisk with the identifier.

### For each version

Copy orchard.ipa to the working directory. An .ipa file is a .zip file with a directory called Payload:

```bash
# 1. Unpack it.
unzip -q orchard.ipa
APP=Payload/orchard.app
# 2. Add what NVGT leaves out.
PB=/usr/libexec/PlistBuddy
$PB -c 'Add :MinimumOSVersion string 16.0' $APP/Info.plist
$PB -c 'Add :UILaunchScreen dict' $APP/Info.plist
$PB -c 'Add :UIDeviceFamily array' -c 'Add :UIDeviceFamily:0 integer 1' -c 'Add :UIDeviceFamily:1 integer 2' $APP/Info.plist
# 3. Add the profile and sign.
cp embedded.mobileprovision $APP/embedded.mobileprovision
codesign --force --entitlements ios-entitlements.plist -s "Apple Development: Your Name (ABCDE12345)" $APP
# 4. Find the phone and install.
xcrun devicectl list devices
xcrun devicectl device install app --device "Name of the iPhone" $APP
```

The entries in step 2 mean:

* `MinimumOSVersion` is the oldest system on which NVGT's stub runs.
* `UILaunchScreen` tells iOS that the application can use the whole screen. Without it, iOS may show the game in a smaller area, and the positions of touches then refer to that area.
* `UIDeviceFamily` names the devices: 1 is the iPhone and 2 the iPad.

If the game records, also add `NSMicrophoneUsageDescription`, as for macOS but in $APP/Info.plist. On iOS this isn't optional: the system ends an application that opens the microphone without it.

The name for `codesign` is again in the list of `security find-identity -v -p codesigning`. For an iPhone of your own it begins with Apple Development.

Then disconnect the cable and start the game from the home screen.

### First things to try on the phone

1. Start it with VoiceOver on, and once with VoiceOver off.
2. Do the gestures arrive? With VoiceOver on, they should go directly to the game.
3. Do you hear sounds and speech, also when the switch for silent mode is on?
4. Go to the home screen and come back. Then let somebody call you.
5. Is the progress still there after you have removed the game from the application switcher and started it again?

Don't end the game with `exit` from a menu item on iOS. Apple advises against it, and players may take it for a crash. Leave the item Quit out there with `#if_not ios`.

## Giving an iOS game to others

With the paid membership, there are two ways:

* **Registered devices:** You enter the identification numbers of up to 100 iPhones per year on Apple's website, create a profile for them, and sign with an Apple Distribution certificate. The rest is as above. This is good for a few testers.
* **TestFlight and the App Store:** Apple checks the application and distributes it. The package made by NVGT isn't ready for this, because it contains no icon and lacks further entries that the store demands. They would have to be added with Xcode's tools first. NVGT can't do this for you yet.

Plan for this early. If a store is essential for your project, try the way with a tiny game before you write the large one.

## When something fails

* **"resource fork, Finder information, or similar detritus not allowed"** while signing: remove additional information from the files with `xattr -cr` and the name of the application, then sign again.
* **The identity isn't found:** The name must be exactly the one from the list, including the code in parentheses. If the list is empty, the certificate was created on another Mac.
* **The iPhone refuses with a message about the profile or the signature:** The identifier in Info.plist, the profile and the entitlements must be the same, the phone must be in the profile, and the profile mustn't have expired. You see all of these in profile.plist.
* **The installation succeeds, but the game closes at once:** Check whether the script uses a plugin. Then try a script that contains nothing but an `alert`. If this works, the problem is in your game, otherwise in the package.
* **"The application is damaged"** on a Mac: The application was changed after it was signed, or it was extracted on Windows.
