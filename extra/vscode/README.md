# NVGT for Visual Studio Code
This extension adds support for scripts of the [NonVisual Gaming Toolkit](https://nvgt.dev) to Visual Studio Code. It needs an installed copy of NVGT with the option `--dap`.

* Scripts can be run and debugged from the editor, with breakpoints, the call stack and the values of variables. The debugger itself is a part of NVGT.
* Names are completed, the parameters of functions are shown, and a hover describes the word under the cursor. This covers what NVGT contains, your script and the files it includes.
* You can go to a definition, and list the symbols of a file.
* Syntax highlighting, comments, brackets and a few snippets.

It has no dependencies and no build step.

## Installation
The extension is not in the Marketplace. Create a package from this folder with Node.js, then install it:

```
npx @vscode/vsce package
code --install-extension nvgt-0.1.0.vsix
```

You can also choose "Extensions: Install from VSIX" in the command palette for the second step.

If the folder of NVGT is not in the PATH, set `nvgt.path` to the full path of nvgt.exe, or of nvgt on other systems. On Windows, nvgtw.exe can't be used.

## Use
Open a file ending in .nvgt. These commands are in the command palette:
* NVGT: Run script. The output and the errors are shown in the terminal, and the errors are also in the Problems view.
* NVGT: Debug script. F5 does the same if there is no launch.json.
* NVGT: Update the list of NVGT's functions and classes. This normally happens by itself when NVGT has changed.

The extension lets NVGT write that list into the storage folder of the extension. If the folder of the script or the workspace contains a file called as.predefined, that one is used instead. Create it with `nvgt -Pas.predefined mygame.nvgt` if your script uses plugins, because the list then includes them.

## Settings
* `nvgt.path`: the command line version of NVGT.
* `nvgt.arguments`: options for NVGT itself, such as `--warnings=1`.
* `nvgt.completion`: turn this off if you don't want completion, parameters, hovers and definitions from this extension.

## Configurations in launch.json
A configuration with the request `launch` starts a script. It can contain:
* `program`: the path of the script.
* `args`: a list of arguments for the script, which it finds in ARGS from index 1 on.
* `stopOnEntry`: true to pause at the first statement.
* `nvgtArguments`: options for NVGT that replace those of `nvgt.arguments`.

A configuration with the request `attach` connects to a script that was started with a port, for example `nvgt --dap=4711 mygame.nvgt`. It needs `port`.

```json
{
	"version": "0.2.0",
	"configurations": [
		{"type": "nvgt", "request": "launch", "name": "Debug my game", "program": "${workspaceFolder}/mygame.nvgt"},
		{"type": "nvgt", "request": "attach", "name": "Connect to my game", "port": 4711}
	]
}
```

## Together with a language server
This extension doesn't check scripts while you type, rename symbols or find references. AngelScript Language Server (`sashi0034.angel-lsp`) does more and also reads as.predefined. If you associate *.nvgt with the language `angelscript`, as NVGT's manual describes, that extension provides completion, and this one is silent except for running and debugging. Nothing is then announced twice.

## Development
`node --test` in this folder runs the tests, which need neither Visual Studio Code nor NVGT. The files in lib don't depend on the editor; extension.js connects them to it.
