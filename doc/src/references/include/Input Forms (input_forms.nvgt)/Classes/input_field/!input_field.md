# input_field
Base class for all input field types.

`input_field(input_form@ parent, string name, string label, bool required = false);`

## Remarks:
This is the base class that all field types inherit from. You typically don't create instances of this class directly; instead, use the specialized field classes or the `add_*` methods on input_form.

To create a custom field type, extend this class and override:
* `configure()`: Create the control in the audio_form
* `is_ok()`: Validate the field's input
* `set_value(dictionary@ d)`: Store the field's value in the result dictionary

## Properties:
* `control_id`: The audio_form control ID for this field
* `name`: Unique identifier used as the dictionary key
* `label`: Display label for the field
* `required`: Whether the field must be filled
* `input_form@ parent`: Reference to the parent form

## Example:

```NVGT
#include "input_forms.nvgt"

// Custom slider field
class slider_field : input_field {
	int min_val, max_val, default_val;
	
	slider_field(input_form@ parent, string name, string label, int min_val, int max_val, int default_val) {
		super(parent, name, label, false);
		this.min_val = min_val;
		this.max_val = max_val;
		this.default_val = default_val;
	}
	
	bool configure() {
		control_id = parent.main_form.create_slider(label, default_val, min_val, max_val);
		return control_id >= 0;
	}
	
	bool is_ok() { return true; }
	
	bool set_value(dictionary@ d) {
		d.set(name, parent.main_form.get_slider(control_id));
		return true;
	}
}
```
