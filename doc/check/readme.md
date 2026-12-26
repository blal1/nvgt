# Documentation checks
These AI-generated scripts compare the documentation with the source and a finished build of NVGT. They need Python and Bash, which is Git Bash on Windows. Run them from anywhere:

`doc/check/check.sh <check> [part of a path ...]`

The checks are:
* links: broken links and anchors, mistakes in .index.json files, pages that docgen can't see and unclosed code blocks. It should find 0 problems.
* examples: compiles the examples without running them, which takes a few minutes for all of them. Give a part of a path to check only the pages whose path contains it, such as `check.sh examples Concurrency`.
* signatures: compares the reference of the built-in functions and classes with what the engine registers.
* includes: looks for symbols of the includes and plugins that aren't documented, or are documented with another signature. includes_internal.txt lists those that are left out on purpose.
* mentions: names in the text that nothing defines.

Not everything that they report is a mistake:
* The projects in the manual show parts of a program, and the reference shows signatures, neither of which compile alone.
* Examples of the unicode, legacy_sound and notifications plugins fail when all pages are checked at once, because these plugins aren't loaded then. Check them with `plugin/unicode`, `plugin/legacy_sound` or `plugin/notifications` instead.
* The signature check doesn't know methods that are documented with a parent class.

Compare the results before and after your change if you aren't sure. The environment variable NVGT can name another program than release/nvgt, and PYTHON another interpreter.
