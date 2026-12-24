# first_letter_navigation
Can the user move by typing the first letters of an item?

`bool menu::first_letter_navigation;`

## Remarks:
By default both letters and digits work. Setting this property, to true or false, turns digits off. If you set it to false, this is kept when `reset` is called, unless you reset the settings too.

The variable `first_letter_nav` holds the value of this property. Don't change it directly, as this has no effect on the menu.
