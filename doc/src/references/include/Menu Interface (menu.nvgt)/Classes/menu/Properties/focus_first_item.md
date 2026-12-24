# focus_first_item
Should the user start on the first item?

`bool menu::focus_first_item;`

## Remarks:
This is false by default, which means that no item is focused at first and the user must press down arrow, home, end or a letter. Set it to true before adding items to have the first one spoken directly after the intro.

If you set this to true, `intro` always goes to the first item. To start on another one, see `set_focused_item`.
