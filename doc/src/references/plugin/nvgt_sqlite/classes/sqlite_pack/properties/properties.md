# active, file_count, size
* `const bool sqlite_pack::active;` is true if a pack is open.
* `const int64 sqlite_pack::file_count;` is the number of files in the pack.
* `const uint sqlite_pack::size;` is the size of all files in the pack together, in bytes. The pack itself is a little larger.
