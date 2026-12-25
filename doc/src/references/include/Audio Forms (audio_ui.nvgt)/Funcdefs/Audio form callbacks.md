# Audio form callbacks
The signatures of the functions that forms and their controls can call.

1. `funcdef void ui_callback(ui_control@ control);`
2. `funcdef bool ui_key_callback(ui_form@ form, ui_key@ key);`
3. `funcdef void ui_sound_callback(ui_form@ form, ui_sound_type type);`
4. `funcdef string ui_value_callback(double value);`

## Arguments (1):
* ui_control@ control: the control to which something has happened. Use `cast` to reach what is special to its type, as in `cast<ui_list>(control).index`. For `on_close`, this is the form.

## Arguments (2):
* ui_form@ form: the form.
* ui_key@ key: the key that was pressed or repeated.

## Arguments (3):
* ui_form@ form: the form.
* ui_sound_type type: the occasion for a sound.

## Arguments (4):
* double value: the value of a slider.

## Returns (2):
bool: true if the form should ignore the key.

## Returns (4):
string: how to speak the value.

## Remarks:
The first is for `on_focus`, `on_blur`, `on_change`, `on_activate` and `on_close`, the second for `on_key`, the third for `on_sound` and the last for the `formatter` of a slider.

A callback can do anything with the form: move the focus, add, remove or disable controls, open a dialog or close the form. To use a method of an object, write `ui_callback(object.method)`.
