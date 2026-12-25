# set_access_mask
Choose which of NVGT's functions and classes the module's code may use.

`uint script_module::set_access_mask(uint mask);`

## Arguments:
* uint mask: the subsystems to allow, as a combination of the NVGT_SUBSYSTEM flags from the nvgt_subsystems.nvgt include joined with |, or 0xffffffff for everything.

## Returns:
uint: the previous access mask.

## Remarks:
This must be called before build(). A new module only has access to the general subsystem, 1, so code using anything else, such as files, sound or the network, fails to compile until it is allowed. NVGT_SUBSYSTEM_SCRIPTING_SANDBOX is a reasonable choice for code from untrusted sources, as it allows no access to files, the network or the operating system.

What a plugin adds belongs to NVGT_SUBSYSTEM_UNCLASSIFIED unless the plugin chooses another subsystem, so a sandboxed module can't use it. Only a module for which you never call this method can use such plugins as well.

Once you have called this method, set_bytecode() also refuses bytecode that uses anything the mask doesn't allow. If you never call it, the module can load any bytecode, whatever that uses. Either way, only load bytecode from people you trust, as bytecode that was made by hand can crash the program or worse.

A mask only knows whole subsystems, and it doesn't apply to the shared code of other modules. Use set_permissions() for exact control over all of this.
