# User Interface and Accessibility Tutorial

## Introduction

NVGT is designed from the ground up to create accessible games, particularly audio games for blind and visually impaired players. This tutorial covers the user interface and accessibility features that make NVGT games playable by everyone.

The key accessibility features include:

* **Screen reader integration**: Automatic output to running screen readers (NVDA, JAWS, VoiceOver, etc.)
* **Text-to-speech**: Built-in speech synthesis when no screen reader is available
* **Accessible menus**: The `menu.nvgt` include provides keyboard-navigable menus with audio feedback
* **Accessible forms**: The `form.nvgt` include provides full dialog systems with various control types
* **Keyboard-first design**: All interactions can be accomplished with keyboard alone

## Screen Reader Output

NVGT can communicate directly with screen readers for speech and braille output.

### Basic Screen Reader Functions

```nvgt
void main() {
	show_window("Screen Reader Demo");
	
	// Speak text through the screen reader
	screen_reader_speak("Hello, welcome to the game!");
	
	// Speak text, interrupting any current speech
	screen_reader_speak("This interrupts previous speech", true);
	
	// Output to braille display
	screen_reader_braille("Braille output text");
	
	// Combined speech and braille
	screen_reader_output("This goes to both speech and braille");
	
	// Stop all current speech
	screen_reader_silence();
	
	// Check if a screen reader is available for speech
	if (screen_reader_has_speech()) {
		screen_reader_speak("Screen reader detected!");
	}
	
	wait(5000);
}
```

### The speak() Function

The `speech.nvgt` include provides a higher-level `speak()` function that automatically uses the screen reader if available, falling back to the built-in TTS:

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Speech Demo");
	
	// speak() automatically routes to screen reader or TTS
	speak("Hello, world!");
	
	// Interrupt previous speech
	speak("This interrupts", true);
	
	// Don't interrupt
	speak("This queues after", false);
	
	// Stop all speech
	stop_speech();
	
	wait(3000);
}
```

## Text-to-Speech (TTS)

When no screen reader is running, NVGT provides built-in text-to-speech through the `tts_voice` class.

### Basic TTS Usage

```nvgt
void main() {
	show_window("TTS Demo");
	
	tts_voice voice;
	
	// Get available voices
	string[]@ voices = voice.list_voices();
	for (uint i = 0; i < voices.length(); i++) {
		println(i + ": " + voices[i]);
	}
	
	// Set the voice
	if (voices.length() > 0) {
		voice.set_voice(0);
	}
	
	// Adjust voice properties (-10 to 10 for rate and pitch)
	voice.set_rate(0);     // Normal speed
	voice.set_pitch(0);    // Normal pitch
	voice.set_volume(-10); // Slightly quieter
	
	// Speak text
	voice.speak("Hello, this is the text to speech system.");
	
	// Speak and wait for completion
	voice.speak_wait("This line waits until finished speaking.");
	
	// Check if still speaking
	while (voice.speaking) {
		wait(10);
	}
	
	// Stop speech
	voice.stop();
}
```

### TTS Configuration

The `speech.nvgt` include provides a configuration dialog for TTS settings:

```nvgt
#include "speech.nvgt"

void main() {
	show_window("TTS Configuration");
	
	// Open the TTS configuration dialog
	// Users can select voice, adjust rate, pitch, and volume
	tts_config(tts);
	
	speak("Configuration complete!");
	wait(2000);
}
```

### Saving TTS Settings

```nvgt
#include "speech.nvgt"

void main() {
	show_window("TTS Settings");
	
	// Save current TTS configuration to a string
	string config = tts_dump_config(tts, true); // true = include screen reader preference
	
	// Save to file
	file_put_contents("tts_settings.txt", config);
	
	// Later, load settings
	string saved = file_get_contents("tts_settings.txt");
	if (!saved.empty()) {
		tts_load_config(saved, tts);
	}
	
	speak("Settings loaded!");
	wait(2000);
}
```

## Game Windows

Before handling input or displaying UI, you typically create a game window.

### Creating a Window

```nvgt
void main() {
	// Create a window with the given title
	show_window("My Game");
	
	// The window is now active and can receive input
	
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Window Properties

```nvgt
void main() {
	// Create window with specific flags (WINDOW_FLAG_RESIZABLE, WINDOW_FLAG_FULLSCREEN, etc.)
	game_window@ win = show_window("My Game", WINDOW_FLAG_RESIZABLE);
	
	// Get window properties
	string title = win.title;
	int width = 0, height = 0;
	win.get_size(width, height);
	
	// Modify window
	win.set_title("New Title");
	win.set_size(800, 600);
	
	// Bring window to front
	win.raise();
	
	// Hide/show
	win.hide();
	win.show();
	
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## Input Handling

NVGT provides comprehensive input handling for keyboard, mouse, touch, and gamepads.

### Keyboard Input

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Keyboard Demo");
	
	while (true) {
		wait(5);
		
		// key_pressed: True only on the frame the key is first pressed
		if (key_pressed(KEY_SPACE)) {
			speak("Space pressed!");
		}
		
		// key_down: True while the key is held
		if (key_down(KEY_UP)) {
			speak("Moving forward...", true);
		}
		
		// key_released: True only on the frame the key is released
		if (key_released(KEY_A)) {
			speak("A released");
		}
		
		// Check for modifier keys
		if (key_down(KEY_LCTRL) and key_pressed(KEY_S)) {
			speak("Control+S: Save");
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Key Repeating

For menu navigation, you often want keys to repeat when held:

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Key Repeat Demo");
	
	int value = 0;
	
	// Set key repeat delay (ms) and interval (ms)
	// First repeat after 500ms, then every 50ms
	set_key_repeat(500, 50);
	
	while (true) {
		wait(5);
		
		// key_repeating: True when key repeats (not on first press)
		if (key_pressed(KEY_UP) or key_repeating(KEY_UP)) {
			value++;
			speak("" + value, true);
		}
		if (key_pressed(KEY_DOWN) or key_repeating(KEY_DOWN)) {
			value--;
			speak("" + value, true);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Mouse Input

```nvgt
void main() {
	show_window("Mouse Demo");
	
	while (true) {
		wait(5);
		
		// Mouse position
		float x = MOUSE_X;
		float y = MOUSE_Y;
		
		// Mouse buttons (1 = left, 2 = middle, 3 = right)
		if (mouse_pressed(1)) {
			println("Left click at " + x + ", " + y);
		}
		if (mouse_down(3)) {
			println("Right button held");
		}
		
		// Mouse wheel (cumulative scroll position)
		if (MOUSE_Z != 0) {
			println("Wheel: " + MOUSE_Z);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Gamepad/Joystick Input

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Gamepad Demo");
	
	// Get number of connected joysticks
	int count = joystick_count();
	speak(count + " joystick(s) connected");
	
	if (count == 0) return;
	
	joystick@ pad = joystick(0); // First joystick
	
	while (true) {
		wait(5);
		
		// Buttons
		if (pad.button_pressed(0)) speak("Button A");
		if (pad.button_pressed(1)) speak("Button B");
		
		// Analog sticks (typically -32768 to 32767)
		int left_x = pad.axis(0);
		int left_y = pad.axis(1);
		
		// D-pad (often reported as a hat)
		if (pad.pov() == 0) speak("D-pad Up");
		if (pad.pov() == 90) speak("D-pad Right");
		if (pad.pov() == 180) speak("D-pad Down");
		if (pad.pov() == 270) speak("D-pad Left");
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## The menu Class

The `menu.nvgt` include provides accessible menus with keyboard navigation and audio feedback.

### Basic Menu Usage

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Menu Demo");
	
	menu m;
	
	// Set the intro text spoken when the menu opens
	m.intro_text = "Welcome! Select an option.";
	
	// Add items to the menu
	m.add_item("Start Game");
	m.add_item("Options");
	m.add_item("Exit");
	
	// Optional: Set sounds
	m.sounds_prefix = "sounds/";
	m.sounds_suffix = ".ogg";
	m.click_sound = "menu_click";
	m.select_sound = "menu_select";
	m.edge_sound = "menu_edge";
	
	// Optional: Enable wrapping (jump from last to first item)
	m.wrap = true;
	m.wrap_sound = "menu_wrap";
	
	// Run the menu (blocks until selection or escape)
	int result = m.run();
	
	if (result == 0) {
		speak("Starting game!");
	} else if (result == 1) {
		speak("Opening options!");
	} else if (result == 2 or result < 0) {
		speak("Goodbye!");
	}
	
	wait(2000);
}
```

### Menu with Item IDs

You can assign string IDs to menu items for more robust handling:

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Menu with IDs");
	
	menu m;
	m.intro_text = "Main Menu";
	
	// Add items with IDs (second parameter)
	m.add_item("New Game", "new");
	m.add_item("Continue", "continue");
	m.add_item("Settings", "settings");
	m.add_item("Quit", "quit");
	
	int result = m.run();
	
	// Use the ID instead of the index
	string selected_id = m.selected_item_id;
	
	if (selected_id == "new") {
		speak("Starting new game!");
	} else if (selected_id == "continue") {
		speak("Loading saved game!");
	} else if (selected_id == "settings") {
		speak("Opening settings!");
	} else if (selected_id == "quit") {
		speak("Exiting!");
	}
	
	wait(2000);
}
```

### Non-Blocking Menu

For menus that need to coexist with game logic:

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Non-Blocking Menu");
	
	menu m;
	m.intro_text = "Press arrows to navigate, enter to select";
	m.add_item("Option 1");
	m.add_item("Option 2");
	m.add_item("Option 3");
	
	// Don't auto-speak the intro immediately
	m.automatic_intro = false;
	m.intro();  // Manually trigger intro
	
	while (true) {
		wait(5);
		
		// monitor() returns true if the menu is still active
		bool active = m.monitor();
		
		if (!active) {
			// Menu was exited or an item was selected
			if (m.selected_item >= 0) {
				speak("You selected: " + m.get_item_text(m.selected_item));
			}
			break;
		}
		
		// You can do other processing here
	}
}
```

### Dynamic Menu Updates

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Dynamic Menu");
	
	menu m;
	m.intro_text = "Inventory";
	
	// Initial items
	m.add_item("Sword");
	m.add_item("Shield");
	m.add_item("Potion");
	
	m.automatic_intro = false;
	m.intro();
	
	while (true) {
		wait(5);
		
		if (!m.monitor()) {
			if (m.selected_item >= 0) {
				string item = m.get_item_text(m.selected_item);
				m.delete_item(m.selected_item);
				speak("Used " + item);
				
				if (m.item_count == 0) {
					speak("Inventory empty!");
					break;
				}
			} else {
				break;
			}
		}
		
		// Add item with 'A' key
		if (key_pressed(KEY_A)) {
			m.add_item("New Item " + random(1, 100));
			speak("Item added");
		}
	}
}
```

## The audio_form Class

For more complex dialogs with multiple control types, use `audio_form` from `form.nvgt`.

### Basic Form with Controls

```nvgt
#include "form.nvgt"

void main() {
	show_window("Form Demo");
	
	audio_form f;
	f.create_window("Character Creation", true, true);
	
	// Create controls (returns control index)
	int name_input = f.create_input_box("Character &Name:", "Hero");
	int class_list = f.create_list("Select &Class:");
	int strength_slider = f.create_slider("&Strength:", 10, 1, 20);
	int hardcore_check = f.create_checkbox("&Hardcore mode", false);
	int create_btn = f.create_button("&Create", true);  // primary button
	int cancel_btn = f.create_button("Cancel", false, true);  // cancel button
	
	// Add items to the list
	f.add_list_item(class_list, "Warrior");
	f.add_list_item(class_list, "Mage");
	f.add_list_item(class_list, "Rogue");
	f.set_list_position(class_list, 0);
	
	// Focus the first control
	f.focus(name_input);
	
	while (true) {
		wait(5);
		f.monitor();
		
		// Check for button presses
		if (f.is_pressed(create_btn)) {
			string name = f.get_text(name_input);
			string char_class = f.get_list_item(class_list, f.get_list_position(class_list));
			int str = f.get_slider(strength_slider);
			bool hardcore = f.is_checked(hardcore_check);
			
			speak("Creating " + name + " the " + char_class + " with " + str + " strength!");
			if (hardcore) speak("Hardcore mode enabled!");
			break;
		}
		
		if (f.is_pressed(cancel_btn)) {
			speak("Cancelled");
			break;
		}
	}
}
```

### Form Control Types

The `audio_form` supports these control types:

| Control | Creation Method | Description |
|---------|-----------------|-------------|
| Button | `create_button()` | Clickable button |
| Input Box | `create_input_box()` | Text entry field |
| Checkbox | `create_checkbox()` | On/off toggle |
| List | `create_list()` | Selectable list of items |
| Slider | `create_slider()` | Numeric value slider |
| Progress Bar | `create_progress_bar()` | Shows completion progress |
| Status Bar | `create_status_bar()` | Displays status text |
| Link | `create_link()` | Clickable hyperlink |

### Input Box Options

```nvgt
#include "form.nvgt"

void main() {
	show_window("Input Options");
	
	audio_form f;
	f.create_window("Input Demo");
	
	// Basic text input
	int name = f.create_input_box("Name:");
	
	// Password field (characters masked)
	int password = f.create_input_box("Password:", "", "*");
	
	// Limited length
	int code = f.create_input_box("Code (4 digits):", "", "", 4);
	
	// Read-only field
	int info = f.create_input_box("Info:", "This cannot be edited", "", 0, true);
	
	// Multiline text area
	int notes = f.create_input_box("Notes:", "", "", 0, false, true);
	
	int ok = f.create_button("OK", true, true);
	
	f.focus(name);
	
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(ok)) break;
	}
}
```

### Lists and Tab Panels

```nvgt
#include "form.nvgt"

void main() {
	show_window("List Demo");
	
	audio_form f;
	f.create_window("Lists");
	
	// Standard list
	int items = f.create_list("Items:");
	f.add_list_item(items, "Sword");
	f.add_list_item(items, "Shield", "shield_id");  // With ID
	f.add_list_item(items, "Potion");
	
	// Tab panel (like a list but announced as "tab")
	int tabs = f.create_tab_panel("Sections:");
	f.add_list_item(tabs, "General");
	f.add_list_item(tabs, "Audio");
	f.add_list_item(tabs, "Controls");
	
	// Enable first-letter navigation in lists
	f.set_list_multinavigation(items, true, true);  // letters, numbers
	
	// Allow search with Ctrl+F
	f.set_enable_search(items, true);
	
	int ok = f.create_button("OK", true, true);
	
	while (true) {
		wait(5);
		f.monitor();
		
		if (f.is_pressed(ok)) {
			int pos = f.get_list_position(items);
			if (pos >= 0) {
				speak("Selected: " + f.get_list_item(items, pos));
			}
			break;
		}
	}
}
```

### Sliders

```nvgt
#include "form.nvgt"

void main() {
	show_window("Slider Demo");
	
	audio_form f;
	f.create_window("Settings");
	
	// Basic slider (label, default, min, max)
	int volume = f.create_slider("Volume:", 80, 0, 100);
	
	// Slider with text values
	int quality = f.create_slider("Quality:", 1, 0, 2);
	f.set_slider_text_value(quality, 0, "Low");
	f.set_slider_text_value(quality, 1, "Medium");
	f.set_slider_text_value(quality, 2, "High");
	
	int ok = f.create_button("OK", true, true);
	
	while (true) {
		wait(5);
		f.monitor();
		
		if (f.is_pressed(ok)) {
			speak("Volume: " + f.get_slider(volume) + "%, Quality: " + f.get_slider_text_value(quality));
			break;
		}
	}
}
```

### Form Navigation

The form automatically handles keyboard navigation:

* **Tab / Shift+Tab**: Move between controls
* **Arrow keys**: Navigate within lists/sliders
* **Enter**: Activate buttons, select items
* **Escape**: Press the cancel button (if one exists)
* **Alt+Letter**: Jump to control with that hotkey (e.g., Alt+N for "&Name")

### Keyboard Shortcuts (Hotkeys)

Add hotkeys to control labels with the `&` character:

```nvgt
#include "form.nvgt"

void main() {
	show_window("Hotkeys");
	
	audio_form f;
	f.create_window("Form with Hotkeys");
	
	// Alt+N focuses the name field
	int name = f.create_input_box("&Name:");
	
	// Alt+C toggles the checkbox
	int check = f.create_checkbox("&Confirm", false);
	
	// Alt+S activates the save button
	int save = f.create_button("&Save", true);
	
	// Alt+X activates the cancel button
	int cancel = f.create_button("E&xit", false, true);
	
	f.focus(name);
	
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(save) or f.is_pressed(cancel)) break;
	}
}
```

## Helper Menus

The `menu.nvgt` include provides useful helper menus:

### Yes/No Prompt

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Yes/No Demo");
	
	bool result = yes_no("Are you sure you want to continue?");
	
	if (result) {
		speak("You chose yes!");
	} else {
		speak("You chose no or cancelled!");
	}
	
	wait(2000);
}
```

### Learn Game Sounds Menu

Help players learn your game's sounds:

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Learn Sounds");
	
	// Define sounds with descriptions
	name_value_collection sounds;
	sounds["Footstep"] = "footstep.ogg";
	sounds["Door opening"] = "door_open.ogg";
	sounds["Enemy attack"] = "enemy_attack.ogg";
	sounds["Health pickup"] = "health_pickup.ogg";
	
	// Show the learn sounds menu
	learn_game_sounds_menu(sounds, "sounds/");
}
```

## Dialog Functions

NVGT provides simple dialog functions for quick user interaction:

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Dialogs");
	
	// Simple alert box
	int result = alert("Information", "This is a message!");
	// Returns 1 for OK, 2 for Cancel, -1 for error
	
	// Yes/No/Cancel question
	result = question("Save changes?", "Do you want to save before exiting?", true);
	// Returns 1 for Yes, 2 for No, 3 for Cancel
	
	// Text input
	string name = input_box("Enter Name", "What is your character's name?", "Hero");
	
	// Info box (read-only text display)
	info_box("License", "Terms and conditions...", "Long text here...");
	
	// File dialogs
	string file = simple_file_open_dialog("Audio files:*.ogg;*.wav|All files:*.*", "");
	string save_path = simple_file_save_dialog("Save file:*.sav", "");
	string folder = simple_folder_select_dialog("");
	
	// Message box with custom buttons
	string[] buttons = {"`OK", "~Cancel", "Help"};  // ` = default, ~ = escape
	result = message_box("Title", "Message text", buttons);
}
```

## Accessibility Best Practices

### Speech Output Guidelines

1. **Be concise**: Don't overwhelm players with excessive speech.
2. **Prioritize important information**: Interrupt for critical events.
3. **Provide context**: New players should understand what's happening.
4. **Allow skipping**: Let players interrupt and skip speech.

### Menu Design

1. **Consistent navigation**: Use the same keys throughout your game.
2. **Audio feedback**: Provide sounds for navigation, selection, and edges.
3. **Announce position**: Include position info (e.g., "1 of 10").
4. **Keyboard shortcuts**: Provide hotkeys for common actions.

### Game Design

1. **Audio cues**: Use distinct sounds for different events and objects.
2. **Stereo positioning**: Place sounds in 3D space for navigation.
3. **Repeatable information**: Let players check status at any time.
4. **Configurable speech**: Let players adjust TTS rate and volume.

## Complete Example: Options Menu

```nvgt
#include "form.nvgt"
#include "speech.nvgt"

void main() {
	show_window("Options Menu");
	run_options_menu();
}

void run_options_menu() {
	audio_form f;
	f.create_window("Game Options", true, true);
	
	// Audio settings
	int master_vol = f.create_slider("&Master Volume:", 100, 0, 100);
	int music_vol = f.create_slider("M&usic Volume:", 80, 0, 100);
	int sfx_vol = f.create_slider("&Sound Effects:", 100, 0, 100);
	
	// Speech settings
	int use_sr = f.create_checkbox("Use &screen reader when available", true);
	int speech_rate = f.create_slider("Speech &Rate:", 0, -10, 10);
	
	// Gameplay settings
	int difficulty = f.create_list("&Difficulty:");
	f.add_list_item(difficulty, "Easy");
	f.add_list_item(difficulty, "Normal");
	f.add_list_item(difficulty, "Hard");
	f.set_list_position(difficulty, 1);
	
	int auto_save = f.create_checkbox("&Auto-save", true);
	
	// Navigation
	int key_repeat = f.create_slider("&Key Repeat Speed:", 50, 20, 200);
	
	// Buttons
	int save_btn = f.create_button("Sa&ve", true);
	int cancel_btn = f.create_button("&Cancel", false, true);
	int defaults_btn = f.create_button("&Defaults");
	
	f.focus(master_vol);
	
	while (true) {
		wait(5);
		f.monitor();
		
		if (f.is_pressed(save_btn)) {
			// Save settings
			speak("Settings saved!");
			// Here you would actually save to a file
			break;
		}
		
		if (f.is_pressed(cancel_btn)) {
			speak("Changes discarded");
			break;
		}
		
		if (f.is_pressed(defaults_btn)) {
			// Reset to defaults
			f.set_slider(master_vol, 100);
			f.set_slider(music_vol, 80);
			f.set_slider(sfx_vol, 100);
			f.set_checkbox_mark(use_sr, true);
			f.set_slider(speech_rate, 0);
			f.set_list_position(difficulty, 1);
			f.set_checkbox_mark(auto_save, true);
			f.set_slider(key_repeat, 50);
			speak("Settings reset to defaults");
		}
	}
}
```

## Conclusion

NVGT's accessibility features make it straightforward to create games that are playable by everyone. The screen reader integration, TTS system, and accessible UI components provide the foundation for inclusive game design.

Start with simple menus and dialogs, then expand to more complex forms as your game requires. Always test with actual screen readers to ensure your game works well for all players.

For more details on specific classes and methods, consult the reference documentation for `tts_voice`, `audio_form`, `menu`, and the screen reader functions.
