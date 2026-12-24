# sqlite_pack_find_mode
The kinds of patterns that `sqlite_pack::find()` accepts.

* SQLITE_PACK_FIND_MODE_LIKE: % stands for any number of characters and _ for exactly one. English letters match in upper and lower case.
* SQLITE_PACK_FIND_MODE_GLOB: * stands for any number of characters, ? for exactly one, and characters in brackets for one of them. Upper and lower case are different.
* SQLITE_PACK_FIND_MODE_REGEXP: a regular expression.
