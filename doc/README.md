# NVGT Documentation

This folder contains all editable documentation sources and the generator for the **NonVisual Gaming Toolkit (NVGT)**.

## Directory Layout

### Tracked Source Files
- **`src/`** — Canonical documentation source tree consumed by `docgen.py`:
  - `Introduction.md` — Landing page overview.
  - `manual/` — User Manual & Tutorials, organized into 4 logical sections:
    - `getting_started/` — Getting Started, Fresh Start, BGT Upgrading, Toolkit Configuration.
    - `language_and_core/` — Game Development Tutorial, AngelScript Language Reference, Memory Management, Concurrency, Subscripting, Performance Optimization.
    - `engine_tutorials/` — Audio & 3D Spatialization, UI & Accessibility, Physics (Jolt), Pathfinder, Networking & Multiplayer, Serialization, Pack Files & Security.
    - `projects_and_distribution/` — Game Programming in Practice Parts I–III (Memory Train, Windows Attack, The Amulet of Quang), 3D Audio Game Project (Sound Survivor), Side Scroller (Rooftop Run), First Person Map (The Flooded Mine), Turn Based Game (Lantern Road), Official Samples Walkthrough, Compiling for Distribution.
  - `references/` — Complete API Reference:
    - `builtin/` — All built-in C++ engine classes, methods, properties, operators, enums, functions, and constants.
    - `include/` — All bundled AngelScript includes (`release/include/*.nvgt` and `extra/includes/*.nvgt`).
    - `plugin/` — Official plugins (`nvgt_phonon`, `nvgt_sqlite`, `git2nvgt`, `nvgt_curl`, `redis`, `unicode`, `legacy_sound`, `notifications`, `systemd_notify`).
  - `advanced/` — C++ developer guides (building NVGT on Windows/Linux/macOS/Android, plugin creation, debugging, `docgen.py` rules).
  - `appendix/` — Key codes & constants, operator precedence & CLI reference, changelog, contributors, license, to-do list.
- **`OSL/`** — Third-party Open Source License files and attribution generator (`make_osl_document.py`).
- **`check/`** — Scripts that find broken links, examples that don't compile and undocumented symbols, see its [readme](check/readme.md).
- **`docgen.py`**, **`pyproject.toml`**, **`requirements.txt`**, **`uv.lock`** — Documentation build script and Python dependencies (`mistune`).

### Generated Output (gitignored)
Running `docgen.py` cleanly regenerates these local outputs inside `doc/` (all ignored by `doc/.gitignore`), each mirroring `src/`'s folder hierarchy (`manual/`, `references/builtin/`, `references/include/`, `references/plugin/`, `advanced`, `appendix`):
- `html/` — Multi-page HTML documentation structured like `src/` (open `html/index.html`).
- `md/` — Compiled multi-page Markdown documentation structured like `src/` (open `md/index.md`).
- `chm/` (and `nvgt.chm` when Microsoft HTML Help Workshop `hhc.exe` is installed) — Compiled HTML Help sources organized in nested subfolders mirroring `src/`.
- `nvgt.txt` — Single-file plain-text documentation.

## Writing Documentation
The rules for file names, `.index.json` files and the markdown embedded in `.nvgt` topics are explained in [docgen+.md](src/advanced/docgen+.md). When you add or rename a page in a folder that has a `.index.json`, update that file too.

Compare what you write with the engine's source, and check that each example compiles with [check/check.sh](check/readme.md). Most readers use a screen reader, so avoid wide tables, pictures made of characters and anything whose meaning depends on its position on the screen.

## Building the Documentation

From the `doc/` directory:

```bash
uv run docgen.py
```

Or with Python directly (requires `mistune`):

```bash
python docgen.py
```

The website offers the documentation of the last public version as well as that of the development version. It's built by another script, which uses docgen.py and is explained in [web/README.md](../web/README.md) together with the steps for making a release.
