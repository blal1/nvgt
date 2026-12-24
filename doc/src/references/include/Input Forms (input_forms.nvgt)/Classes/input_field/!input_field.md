# input_field
The base class of all the types of fields.

`input_field(input_form@ parent, string name, string label, bool required = false);`

## Arguments:
* input_form@ parent: the form to which the field will be added.
* string name: the key of the field in the dictionary of results.
* string label: the caption of the control. An ampersand (`&`) before a letter makes a shortcut.
* bool required = false: must the field be filled in correctly before the form can be submitted?

## Remarks:
You only need this class to create a type of field that isn't included. Extend it and override these methods:
* `bool configure()`: create the control on `parent.main_form`, store its index in `control_id`, and return true on success.
* `bool is_ok()`: return true if the content is acceptable. This is only called if the field is required.
* `bool set_value(dictionary@ d)`: store the value in the dictionary under `name` and return true. If this returns false, the form isn't submitted.

Then create an object of your class and append it to the `fields` array of the form.

The other members are called by the form: `bool fill(dictionary@ d)` checks the field and calls `set_value`, and the property `valid_input` is true if the field isn't required or if `is_ok` returns true.

## Properties:
* int control_id: the index of the control on the audio form.
* string name: the key of the field in the dictionary of results.
* string label: the caption of the control.
* bool required: must the field be filled in?
* input_form@ parent: the form that contains the field.

## Example
```NVGT
#include "input_forms.nvgt"

// A field that asks for a number with a slider.
class slider_field : input_field {
	int minimum, maximum, default_value;
	slider_field(input_form@ parent, string name, string label, int minimum, int maximum, int default_value) {
		super(parent, name, label);
		this.minimum = minimum;
		this.maximum = maximum;
		this.default_value = default_value;
	}
	bool configure() {
		control_id = parent.main_form.create_slider(label, default_value, minimum, maximum);
		return control_id > -1;
	}
	bool is_ok() { return true; }
	bool set_value(dictionary@ d) {
		d.set(name, parent.main_form.get_slider(control_id));
		return true;
	}
}

void main() {
	show_window("Custom field");
	input_form form("Settings");
	form.fields.insert_last(slider_field(form, "volume", "&Volume", 0, 100, 80));
	dictionary@ result = form.run();
	if (!form.user_canceled) alert("Volume", "" + int(result["volume"]));
}
```
