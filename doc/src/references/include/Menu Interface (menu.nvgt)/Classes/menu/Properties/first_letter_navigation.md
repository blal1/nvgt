# first_letter_navigation
Can the user move by typing the first letters of an item?

`bool menu::first_letter_navigation;`

## Remarks:
By default both letters and digits work. Setting this property, to true or false, turns digits off. The value false is kept when `reset` is called without resetting the settings. After any other reset, both letters and digits work again.

The variable `first_letter_nav` holds the value of this property. Don't change it directly, as this has no effect on the menu.
