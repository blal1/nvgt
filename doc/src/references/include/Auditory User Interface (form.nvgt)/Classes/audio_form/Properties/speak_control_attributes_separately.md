# speak_control_attributes_separately
Should the caption, type and shortcut of a control be spoken as several messages rather than one?

`bool audio_form::speak_control_attributes_separately;`

## Remarks:
This is false by default, which gives the smoothest result. Set it to true if you process or translate each part of the speech separately, since every caption, type name and shortcut is then passed to `speak` on its own.

Set it before calling `create_window` if it should also apply to the title.
