# settings_helper
The base class of the file formats that a `settings` object can use. Extend it to add a format of your own.

`settings_helper(settings@ parent);`

## Arguments:
* settings@ parent: the settings object that uses this helper.

## Remarks:
You only need this class to store settings in a way that isn't built in. The steps are:
1. Extend the class and override the methods listed below.
2. Write a function that creates an object of your class. Its signature is `funcdef settings_helper@ settings_helper_factory(settings@ parent);`.
3. Add this function to the global `dictionary available_settings_formats` with the name of the format as the key.
4. Pass this name as the last argument of `settings::setup()`.

The three built in formats are registered in the same way under the names ini, json and nvgt.

After a successful `setup()`, the property `settings_helper@ settings::data_helper` holds the helper that is in use.

## Methods to override:
The versions in the base class do nothing and return false, or something empty.
* `bool is_active()`: true if data is loaded. The `active` property calls this.
* `bool open()`: loads the file. Call `load_data` for this. Return false, and don't become active, if the data is damaged.
* `bool close(bool save = true)`: writes the data if the argument is true, and becomes inactive.
* `string raw_dump()`: the text to write to the file.
* `string get_file_extension()`: the extension including the dot.
* `string[]@ list_keys()`: the names of all values.
* `bool exists(const string&in key)`: is there a value with this name?
* `bool remove_value(const string&in key)`: removes a value.
* `bool clear()`: removes all values.
* `bool write_string(const string&in key, const string&in value)`, `bool write_number(const string&in key, double number)` and `bool write_bool(const string&in key, bool value)`: store a value. They should call `dump()` if `instant_save` is true.
* `string read_string(const string&in key)` and `bool read_bool(const string&in key)`: return a value.
* `double read_number(const string&in key)`: the base version converts the result of `read_string`, so overriding it is optional.
* `var@ get_value(string&in key)`: returns a value for the index operator of `settings`, or an empty var if it doesn't exist.

## Methods and properties to use:
* `bool load_data(string&out data)`: reads the file and decrypts it if necessary. The text is empty if there is no file yet. Returns false if the file can't be read or the key is wrong.
* `bool dump()`: writes the result of `raw_dump()` to the file, encrypted if necessary. Returns false if the helper isn't active or the file can't be written.
* `string get_data_path()`: the path of the file, made of the names, the `filename` of the settings and the extension.
* `bool setup(string company, string product, bool local_path)`: stores the arguments, creates the directory and calls `open()`. `settings::setup()` calls this.
* `string company_name`, `string product` and `bool local_path`: the arguments of `setup()`.
* `settings@ parent`: the settings object.
* `bool active`: the same as `is_active()`. Read only.
* `bool instant_save` and `string encryption_key`: the properties of the parent. Read only.
* `bool encrypt_data`: true if the file is encrypted. Read only. The setting that allows encryption is private, so the file of a format of your own is never encrypted by this class. Encrypt the text in `raw_dump()` and `open()` yourself if you need this.
* `string[] is_bool_list`: the words that the built in formats treat as booleans in `get_value`.

## Example:
This format stores one value per line. It can't hold values that contain line breaks.
```NVGT
#pragma console
#include "settings.nvgt"

class line_format : settings_helper {
	dictionary@ values;
	line_format(settings@ parent) { super(parent); }
	bool is_active() { return @values != null; }
	string get_file_extension() { return ".txt"; }
	bool open() {
		string data;
		if (!load_data(data)) return false;
		dictionary loaded;
		string[]@ lines = data.split("\n", false);
		for (uint i = 0; i < lines.length(); i++) {
			int equals = lines[i].find("=");
			if (equals > 0) loaded.set(lines[i].substr(0, equals), lines[i].substr(equals + 1));
		}
		@values = loaded;
		return true;
	}
	string raw_dump() {
		string result;
		string[]@ keys = values.get_keys();
		for (uint i = 0; i < keys.length(); i++) result += keys[i] + "=" + string(values[keys[i]]) + "\n";
		return result;
	}
	bool close(bool save = true) {
		if (save and !dump()) return false;
		@values = null;
		return true;
	}
	string[]@ list_keys() { return values.get_keys(); }
	bool exists(const string&in key) { return active and values.exists(key); }
	bool remove_value(const string&in key) { return values.delete(key); }
	bool clear() { values.delete_all(); return true; }
	bool write_string(const string&in key, const string&in value) {
		values.set(key, value);
		return instant_save ? dump() : true;
	}
	bool write_number(const string&in key, double number) { return write_string(key, number); }
	bool write_bool(const string&in key, bool value) { return write_string(key, value ? "true" : "false"); }
	string read_string(const string&in key) { return string(values[key]); }
	bool read_bool(const string&in key) { return read_string(key) == "true"; }
	var@ get_value(string&in key) { return exists(key) ? var(read_string(key)) : var(); }
}
settings_helper@ create_line_format(settings@ parent) { return line_format(parent); }

void main() {
	available_settings_formats.set("lines", @create_line_format);
	settings cfg;
	if (!cfg.setup("Example company", "Example game", true, "lines")) {
		println("The settings could not be loaded.");
		return;
	}
	cfg.write_number("runs", cfg.read_number("runs") + 1);
	cfg.write_bool("music", true);
	println(cfg.get_raw_dump());
	cfg.close();
}
```
