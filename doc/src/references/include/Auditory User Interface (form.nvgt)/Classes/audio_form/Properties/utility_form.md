# utility_form
The search or go to dialog that is currently open on top of this form, or null.

`utility_form@ audio_form::utility_form;`

## Remarks:
When the user presses control+f or control+g in a list or an input box, the form creates one of these dialogs and passes the calls to `monitor` on to it until it's closed. Your loop goes on as usual. If it reacts to keys of its own, such as escape or enter, check first that this property is null so that the keys pressed in the dialog aren't taken for something else.

You can provide a dialog of your own that works in the same way. Write a class that implements the `utility_form` interface, which only consists of `void monitor()`, and assign an object of this class to the property. Its `monitor` method is called instead of the logic of the form until the property is null again.

The two included dialogs are the classes `go_to_index` and `search_for`. Both have a constructor taking the form and the index of the control, so your program can also open them, for example from a button: `@f.utility_form = search_for(f, my_list);`.

The `dictionary utility_form_data` property is where these dialogs remember information between uses, like the last search. It can hold data for your own dialogs as well.
