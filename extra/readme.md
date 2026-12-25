# Extra resources for NVGT
This directory contains plugins, scripts and samples for [NVGT](https://nvgt.dev) that are not part of the core of the engine.

It used to be a separate repository, nvgt_extra, which NVGT's repository included as a submodule. It is now a normal directory of the main repository and has kept its history, so nothing needs to be downloaded separately. If your copy of NVGT is from the time of the submodule and git refuses to update, see the troubleshooting section of [Building NVGT for Windows](../doc/src/advanced/Building%20NVGT%20for%20Windows.md).

## Contents
* includes: scripts for your own projects, such as spoken dialogs, a logger, maps and a telnet client. They can be used with the #include directive.
* samples: small scripts that show how to use parts of NVGT, and some complete games.
* vscode: an extension for Visual Studio Code that runs and debugs scripts and completes names.
* plugin/integrated: plugins that are built together with NVGT and are included in its releases: curl, git, sqlite and unicode.
* plugin/external: plugins that don't work with NVGT's build system and are therefore not part of its releases.
* plugin/dep: dependencies that the plugins use.

## Adding something
The license of what you add must be permissive, including that of the sound files of a sample. A plugin here may need further libraries to build, and a sample may contain sound files.

A plugin in plugin/integrated needs a CMakeLists.txt file, by which NVGT's build finds it. The page [Plugin Creation](../doc/src/advanced/Plugin%20Creation.md) describes how to write one.

The [contribution guidelines](../.github/CONTRIBUTING.md) of NVGT apply here as well.
