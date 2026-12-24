# pack_open_modes
The modes that can be passed to the `pack::open()` method.

* PACK_OPEN_MODE_NONE: the mode of a pack that is not open. It cannot be passed to `open()`.
* PACK_OPEN_MODE_APPEND: add files to an existing pack, or delete files from it. If the file does not exist, it is created. Files cannot be read in this mode.
* PACK_OPEN_MODE_CREATE: create a new pack. If the file exists, it is replaced. Files cannot be read in this mode.
* PACK_OPEN_MODE_READ: read files from an existing pack.

These are constants of type int rather than a real enumeration.
