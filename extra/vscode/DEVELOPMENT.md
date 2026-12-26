# Working on the extension
It has no dependencies and no build step. The files in lib don't depend on the editor; extension.js connects them to it.

## Tests
* `node --test` in this folder runs the tests that need neither Visual Studio Code nor NVGT.
* `node editor-test/run.js <Code executable> <nvgt executable> [folder of the extension]` runs the extension in a real Visual Studio Code: in a folder, in one that isn't trusted, and with a single file. It uses its own settings and opens windows that close by themselves. On Linux, put `xvfb-run` in front to keep them invisible.
* ACCESSIBILITY.md is what a person has to try with a screen reader.

## Data
* The names that completion offers come from the installed NVGT, which writes them with `--generate-predefined`. This is repeated when the program's path or date changes, or with the command "Update the List of Functions and Classes". Nothing needs to be updated here when functions are added.
* lib/descriptions.json contains the first sentences of the pages in doc/src/references. `node tools/describe.js` writes it again, which also happens each time a package is made in the repository. `node tools/describe.js --check` only tells whether it is out of date.

## Package
`npx @vscode/vsce package` creates the .vsix file, and `code --install-extension <file>` installs it, or "Extensions: Install from VSIX" in the command palette. `npx @vscode/vsce ls` lists what is in it.

## Publishing in the Marketplace
1. Go through ACCESSIBILITY.md with at least one screen reader.
2. Create a publisher at https://marketplace.visualstudio.com/manage and replace `publisher-placeholder` in package.json by its identifier. The identifier can't be changed later without losing the users.
3. The links in package.json and those of the README lead to samtupy/nvgt. Change them if the extension is published from another repository.
4. Optionally add an icon, a PNG file of at least 128x128 pixels, as `icon` in package.json. NVGT's repository contains no suitable one.
5. Set the version, describe it in CHANGELOG.md, and remove `preview` when it is no longer one.
6. Create the package, try it, and upload the file on the page from step 2. `vsce publish` needs credentials; personal access tokens for all organizations end on January 27, 2027, after which a GitHub workflow with trusted publishing (`vsce publish --oidc`) is the way to automate this.
