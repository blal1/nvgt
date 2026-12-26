# Trying the extension with a screen reader
None of these tests has been done with a screen reader yet. The commands, errors and debugging were only tested automatically in Visual Studio Code on Windows.

Copy the table at the end for each screen reader. Write pass, fail or skipped, and for a failure what you heard instead. Speech viewers help to copy it: NVDA has one in its menu under Tools, JAWS shows its speech history with insert+space and then H.

## Preparation
1. Start the screen reader, then Visual Studio Code. If it isn't detected, run the command "Toggle Screen Reader Accessibility Mode". The command palette opens with F1, on a Mac possibly with fn+F1 or shift+command+P.
2. Install the extension and NVGT, and set `nvgt.path` if necessary.
3. Create a new folder and open it in Visual Studio Code. Choose to trust it.
4. Create these three files in it:

good.nvgt:
```
#pragma console
// Says hello to somebody.
void greet(string name) { println("Hello " + name); }
void main() {
	int lives = 3;
	greet("Sam");
	println(lives);
}
```

bad.nvgt:
```
#pragma console
void main() {
	int lives = 3
	println(missing);
}
void other() { nothing(); }
```

exception.nvgt:
```
#pragma console
void main() {
	int[] numbers;
	numbers[5] = 1;
}
```

Keys: with NVDA and JAWS on Windows and Orca on Linux use the keys as written. With VoiceOver use command instead of control unless noted, and option instead of alt. The accessible view is alt+F2, on Linux shift+alt+F2, on a Mac option+F2. With Orca, its own keys are pressed with insert or caps lock.

## Steps

### 1. Commands
Open good.nvgt, press F1 and type `nvgt`. Go through the list with the arrows. You should hear these names, each once: "NVGT: Run Script", "NVGT: Debug Script", "NVGT: Check Script for Errors", "NVGT: Compile Script to a Program", "NVGT: Show Output of NVGT" and "NVGT: Update the List of Functions and Classes".

### 2. Check without errors
In good.nvgt run "NVGT: Check Script for Errors". You should hear once, without pressing anything: "No errors in good.nvgt." The cursor must still be in the editor.

### 3. Check with errors
Do the same in bad.nvgt. You should hear one notification with the number of errors, the name of the file, the line and the first message. Not each error on its own, and not twice.

### 4. Go to the error
Run "Notifications: Show Notifications". Tab or the arrows reach the notification and its buttons, "Go to error" and "Show problems". Press enter on "Go to error". You should hear the line with the error, and the cursor must be in it.

### 5. All errors
Press F8 several times. You should hear each error with its message. Press escape, then control+shift+M. The Problems view lists the same errors with their lines, and enter goes to one.

### 6. Run
Run "NVGT: Run Script" in good.nvgt. You should hear "Hello Sam" and 3 from the terminal, or find them there with control+backtick and the accessible view. The cursor stays in the editor. No notification appears, as nothing went wrong. A sound of Visual Studio Code for the end of a task is normal.

### 7. Run with errors
Run bad.nvgt. You should hear the same notification as in step 3, once. Text in the terminal may also be read.

### 8. Exception
Run exception.nvgt. You should hear "exception.nvgt was stopped by an exception. exception.nvgt, line 4: Index out of bounds". "Go to line" goes to that line.

### 9. Completion
In good.nvgt, write `key_pre` on a new line in main. You should hear the suggestion key_pressed and its kind or parameters. If the details are not read, control+space reads or shows them. They should be a sentence such as "Determine if a particular key was just pressed." Escape closes the list.

### 10. Parameters
Write `greet(`. You should hear the parameter "string name", and the description "Says hello to somebody." in the accessible view. The closing bracket is written automatically.

### 11. Hover
Undo your changes. Put the cursor on greet in main and press control+K, then control+I. You should hear `void greet(string name)` and "Function. Says hello to somebody." Open the accessible view and read it line by line. Escape returns to the editor.

### 12. Definition and symbols
With the cursor on greet press F12. You should hear line 3. Press control+shift+O. You should hear greet and main with the word function, and enter goes to one.

### 13. Debug
Put the cursor on the line `greet("Sam");` and press F9. Press F5. You should hear that the debugger paused, with the file or the line. Press F10. You should hear the next line. Open the Run and Debug view with control+shift+D, find the variable lives with the value 3, and the call stack with main. Press F5. The end of debugging should be recognizable.

### 14. Debug with errors
Press F5 in bad.nvgt. You should hear one dialog with the errors, whose buttons can be reached. After it is closed, the Problems view contains the errors.

### 15. Compile
Run "NVGT: Compile Script to a Program" in good.nvgt. You should hear a list that begins with "This computer". Press enter. You should hear that compiling has started, and later "good.nvgt was compiled to" and the name of the file. The progress must not remain in the notifications.

### 16. NVGT is missing
Set `nvgt.path` to a wrong path and run a script. You should hear that NVGT was not found, and "Open settings" goes to the setting. Put the setting back.

### 17. Folder without trust
Run "Workspaces: Manage Workspace Trust" and choose not to trust the folder. Run a script. The commands must not start anything, and you should hear why, with the button "Manage trust".

### 18. Keys
Use the keys of your screen reader for reading the line, the title and the status bar in the editor, in the terminal and while debugging. None of them should do something in the extension.

## Results
Screen reader and version:
Visual Studio Code version:
NVGT version:
System:
Date and tester:

| Step | NVDA | JAWS | VoiceOver | Orca | Notes |
|---|---|---|---|---|---|
| 1 Commands | | | | | |
| 2 Check without errors | | | | | |
| 3 Check with errors | | | | | |
| 4 Go to the error | | | | | |
| 5 All errors | | | | | |
| 6 Run | | | | | |
| 7 Run with errors | | | | | |
| 8 Exception | | | | | |
| 9 Completion | | | | | |
| 10 Parameters | | | | | |
| 11 Hover | | | | | |
| 12 Definition and symbols | | | | | |
| 13 Debug | | | | | |
| 14 Debug with errors | | | | | |
| 15 Compile | | | | | |
| 16 NVGT is missing | | | | | |
| 17 Folder without trust | | | | | |
| 18 Keys | | | | | |
