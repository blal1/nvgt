# Subsystem Constants
This include provides constants for NVGT's subsystem access masks. These are used with the `script_module::set_access_mask` function to control which parts of NVGT's API are available to dynamically executed scripts.

This is primarily useful for sandboxing user scripts or creating restricted execution environments.

`#include "nvgt_subsystems.nvgt"`

## Example

```NVGT
#include "nvgt_subsystems.nvgt"

void main() {
	// Create a sandboxed script environment
	script_module@ sandbox = script_module();
	
	// Only allow general, data, and datetime functions
	sandbox.set_access_mask(NVGT_SUBSYSTEM_SCRIPTING_SANDBOX);
	
	// Or allow everything except filesystem and network
	uint mask = NVGT_SUBSYSTEM_EVERYTHING & ~NVGT_SUBSYSTEM_FS & ~NVGT_SUBSYSTEM_NET;
	sandbox.set_access_mask(mask);
}
```

## Remarks
Access masks are bitmasks that can be combined using bitwise OR (`|`) or restricted using bitwise AND with NOT (`& ~`).

The `NVGT_SUBSYSTEM_SCRIPTING_SANDBOX` constant provides a minimal safe set of subsystems for running untrusted code.
