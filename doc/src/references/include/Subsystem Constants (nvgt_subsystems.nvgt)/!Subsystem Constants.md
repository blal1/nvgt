# Subsystem Constants
This include provides the `NVGT_SUBSYSTEM` enum. Its constants stand for the parts of NVGT, and are used with the `script_module::set_access_mask` method to choose what a script that your game loads while it runs may use. See the Subscripting Tutorial for an introduction.

`#include "nvgt_subsystems.nvgt"`

## Example

```NVGT
#include "nvgt_subsystems.nvgt"

void main() {
	script_module@ sandbox = script_get_module("sandbox", 2);
	sandbox.add_section("code", "void test() { file_delete(\"important.txt\"); }");
	sandbox.set_access_mask(NVGT_SUBSYSTEM_SCRIPTING_SANDBOX);
	string[] errors;
	if (sandbox.build(errors) < 0) alert("As expected, this script is refused", join(errors, "\n"));
}
```

## Remarks
Set the mask before you build the module. A function that the mask doesn't allow doesn't exist as far as the script is concerned, so a script that uses it fails to build.

Combine constants with the `|` operator to allow several parts. To allow everything except some parts, use `&` and `~`, as in `NVGT_SUBSYSTEM_EVERYTHING & ~NVGT_SUBSYSTEM_FS`. For code that you don't trust, list what is allowed instead of what is forbidden, so that nothing is forgotten.

A mask doesn't limit how long a script runs. Use `script_module::max_statement_count` for that.
