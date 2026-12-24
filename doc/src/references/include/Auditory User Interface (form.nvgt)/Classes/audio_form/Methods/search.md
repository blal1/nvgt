# search
Searches for a text in an input box or list and moves the cursor to it.

`bool audio_form::search(int control_index, const string&in text, int dir = 1, bool speak_result = false);`

## Arguments:
* int control_index: the index of the input box or list.
* const string&in text: the text to look for. Upper and lower case letters are different.
* int dir = 1: the direction, 1 to search forwards from the cursor or -1 to search backwards.
* bool speak_result = false: should the new line or item, or a message if nothing is found, be spoken?

## Returns:
bool: true if the cursor was moved to a match, false otherwise.

## Remarks:
The search continues from the other end when it reaches the beginning or end of the text or list. The current position isn't considered a match, so false is also returned if the only match is where the cursor already is.

In a list, any item containing the text matches, wherever it is in the item. The cursor must be on an item when this is called. If `get_list_position` returns -1, set a position first, otherwise your program hangs if nothing is found.

This is also what the search dialog, opened by the user with control+f, does.
