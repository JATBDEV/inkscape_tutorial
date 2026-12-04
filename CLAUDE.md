# CLAUDE.md: Inkscape Tutorial Mode (TMR fork)

Knowledge file for agents. Written 2026-12-01 against upstream **Inkscape 1.4.4**
(GitLab tag `INKSCAPE_1_4_4`, commit `dcaf3e7d9e6724cd18d6bd2b4f3d4f12ab691871`).
Paths are relative to the Inkscape source root. Line numbers drift; grep for the symbol.
Nothing here was compiled or run; it comes from reading source.

## 1. State of this repo (READ FIRST)

- `C:\dev\inkscape_tutorial` was forked from the **GitHub** `inkscape/inkscape` repo. That repo is a
  **README-only mirror** (last commit March 2022). It holds no source. `origin/master` and
  `upstream/master` each contain just `README.md` and a logo PNG.
- Real development is on GitLab: https://gitlab.com/inkscape/inkscape.
- Decision (James, 2026-12-01): rebase the fork on a GitLab release. 1.4.4 is the latest stable tag
  as of writing; `master` is the 1.5 dev line. The 1.4.x line is the safer base.
- Suggested setup: clone GitLab at `INKSCAPE_1_4_4`, set it as `upstream`, keep `origin` as
  `JATBDEV/inkscape_tutorial`, branch `tutorial-mode`.
- The `.git` is 99 MB because of old pre-2022 history. It is stale and not a usable base.
- Licence: GPL-2.0-or-later. The fork must stay GPL and public.
- Branch `claude/project-thread-peg1j0`: commit 1 imports pristine 1.4.4 (submodules vendored as plain files);
  later commits are the fork. `git diff <import-commit>` shows every change vs upstream.
- Build/run: `Build Tutorial Mode.bat` (tutorial/build.sh, MSYS2 UCRT64 at C:\msys64) and
  `Launch Tutorial Mode.bat` (own profile in %APPDATA%\TMR-Tutorial). PDF import (poppler) is OFF because
  MSYS2's poppler is newer than 1.4.4 supports. build.sh copies DLLs the 1.4.4 install list misses.
- Upstream files touched (all marked `TMR`): actions-tools.cpp (tool lock), dialog-container.cpp (dialog lock
  + factory), dialog-data.cpp, actions-dialogs.cpp, ui/CMakeLists.txt, src/CMakeLists.txt, share/CMakeLists.txt,
  menus.ui (Help item), default-dialog-state.ini (docks Tutorial), root CMakeLists.txt (version suffix).
- Lessons: tutorial/lessons (Markdown+YAML) -> tutorial/lessons2xml.py -> share/tutorial-mode/lessons.xml.
- Also in the fork: TMR start menu + TMR-Light/Dark GTK themes (tmr-start-menu, share/themes/TMR-*), Welcome /
  Learning Map / Laser Pre-flight dialogs (tutorial-welcome, tutorial-map, laser-preflight, src/tutorial/curriculum,
  preflight), toolbar lock badges, demo overlay, toast and title strip (src/tutorial/tool-decorator, canvas-layer,
  demo-runner, title-strip). Extra hooks: inkscape-application.cpp (start menu replaces stock StartScreen),
  tool-toolbar.cpp, canvas-grid.cpp, desktop-widget.cpp, file.cpp (note_saved for the "exported" check),
  inkscape-application.cpp on_activate (a second launch raises the lesson drawing window).

## 1a. Build and test on Linux (cloud containers)

No Windows PC needed: `tutorial/linux/README.md`. In short: `tutorial/linux/install-deps.sh`, then
`tutorial/linux/build.sh`, then `tutorial/linux/selftest.sh` (playthrough on a virtual screen with a
screenshot of every step in `build-linux/selftest/shots`). `tutorial/linux/session.sh` drives the app
by hand (start / shot / click / key / type). GitHub Actions runs the same on Intel and ARM for every PR.
Do this before handing James a build; then do the final check on Windows.

## 2. Build (Windows)

- Upstream's Windows build is MSYS2 **UCRT64** + CMake + Ninja. Wiki:
  https://wiki.inkscape.org/wiki/index.php?title=Compiling_Inkscape_on_Windows_with_MSYS2
- CI reference (`.gitlab-ci.yml`, job `inkscape:windows`): prebuilt MSYS2 bundle `ink168` (`IDW_VERSION`),
  then `cmake -B build -G Ninja`, then `ninja -C build dist-win-7z` (also `dist-win-exe`, `dist-win-msi`).
  Read this file for the exact steps rather than guessing. CI allows about 80 min for a cold build, so use ccache.
- Options in the root `CMakeLists.txt`. Cheap ones to turn off for faster iteration: `WITH_LIBCDR`,
  `WITH_LIBVISIO`, `WITH_LIBWPG`, `WITH_GSPELL`, `ENABLE_POPPLER`. Check the dependency list first.
- `buildtools/msys2checkdeps.py` checks packaged DLLs. `packaging/win32/` holds launcher batch files,
  including a **GTK Inspector** launcher, which is handy for finding widget names.
- Version lives in `CMakeLists.txt` (`INKSCAPE_VERSION_MAJOR/MINOR/PATCH/SUFFIX`). Set a suffix such as
  `-tutorial` so builds are distinguishable from stock Inkscape.
- The fork's own name and branding are an open decision (see the project memory notes).
- Not verified: I could not build on James's machine. Check whether MSYS2 is installed there.

## 3. Repo layout (upstream)

| Path | What |
|---|---|
| `src/actions/` | Gio actions (`app.*`, `win.*`, `doc.*`). Primary hook point. |
| `src/ui/tools/` | One class per tool (`select-tool`, `node-tool`, `pen-tool`...). |
| `src/ui/tool-factory.cpp` | Maps pref path (`/tools/nodes`) to the tool class. |
| `src/ui/toolbar/` | Per-tool option bars, plus `tool-toolbar.cpp` (the left tool box). |
| `src/ui/dialog/` | Docked/floating dialogs. `README.md` there explains the system. |
| `src/ui/widget/desktop-widget.cpp` | Window layout, creates the `DialogContainer`. |
| `src/desktop.cpp` | `SPDesktop`: owns the active tool, selection, signals. |
| `src/inkscape-window.*` | `InkscapeWindow` (a `Gtk::ApplicationWindow`); `win.*` actions attach here. |
| `src/ui/shortcuts.cpp`, `share/keys/*.xml` | Keyboard shortcuts (default set `share/keys/inkscape.xml`). |
| `share/ui/` | Glade/`.ui` files and `menus.ui` (the menu bar). |
| `src/ui/CMakeLists.txt` | **All** UI sources are listed here by hand (no glob). |
| `src/preferences.*` | Prefs store, `preferences.xml` in the user profile dir. |
| `src/io/resource.h` | Resource lookup (`Resource::UIS`, `KEYS`, `TUTORIALS`...). Use for shipping lesson data. |
| `testfiles/` | Unit, CLI and rendering tests (ctest). |

## 4. Tools: registration and switching (the key chokepoint)

Everything funnels through **`src/actions/actions-tools.cpp`**:

- `get_tool_data()` maps friendly tool name to enum, prefs page and pref path.
  Names: `Select Node Booleans Marker Rect Arc Star 3DBox Spiral Pencil Pen Calligraphic Text Gradient Mesh
  Zoom Measure Dropper Tweak Spray Connector PaintBucket Eraser LPETool Pages Picker`.
- `add_actions_tools()` registers radio actions `win.tool-switch` (state = current tool) and `win.tool-toggle`.
- **`tool_switch(tool, win)`** does the real work. It validates the name, updates the action state, then calls
  `dt->setTool(pref_path)`. Every route to a tool lands here:
  toolbar buttons (`share/ui/toolbar-tool*.ui`, `win.tool-switch`), keyboard shortcuts, the command palette,
  CLI, and internal calls such as `set_active_tool(desktop, "Node")` (used from about 15 places, e.g.
  `ui/tools/tool-base.cpp`, fill-style, LPE code).
- `SPDesktop::setTool()` (`src/desktop.cpp`) deletes the old tool and creates the new one through
  `ToolFactory::createObject`. It emits `_event_context_changed_signal`, subscribe via
  `SPDesktop::connectEventContextChanged(slot)` to observe tool changes (for lesson checks like `tool_active`).
- **Where to add the lock check:** at the top of `tool_switch()`, right after the validity check. If the tool
  is locked, show a message and `return` (do not change state). Good UI feedback is
  `dt->messageStack()->flash(...)` or `dt->tipsMessageContext()`.
  Caveat: `SPDesktop::setTool` falls back to `set_active_tool(this, "Select")`, so never lock Select.
- To grey out/hide locked tool buttons, look in `src/ui/toolbar/tool-toolbar.cpp` (builds from
  `share/ui/toolbar-tool.ui`; buttons are bound to `win.tool-switch` with a target string). Set widget
  sensitivity/visibility there. Do the logic in one place (an `UnlockState` singleton) and have both the
  toolbar and `tool_switch` read it.

## 5. Dialogs and docked panels

- Names and metadata: `src/ui/dialog/dialog-data.cpp` (`get_dialog_data()`: title, icon, category).
- Creation: `DialogContainer::dialog_factory()` in `src/ui/dialog/dialog-container.cpp` is a long if/else on the
  name string returning `std::make_unique<XxxDialog>()`.
- Opening: action `win.dialog-open('Name')` in `src/actions/actions-dialogs.cpp`, which calls
  `DialogContainer::new_dialog(name)`. Reach the container with `desktop->getContainer()`.
  Dialog actions are also listed in `raw_data_dialogs` (this feeds the command palette).
- Base class: `DialogBase` (`dialog-base.h`) derives from `Gtk::Box`. Override `selectionChanged`,
  `documentReplaced`, etc. `src/ui/dialog/prototype.cpp` is the minimal example. It is the best template
  for the tutorial panel.
- **Adding the Tutorial panel** needs four edits: a new `tutorial-panel.{h,cpp}`, listing it in
  `src/ui/CMakeLists.txt` (both the .cpp and .h blocks), a row in `get_dialog_data()`, and a branch in
  `dialog_factory()`. Add a `win.dialog-open('Tutorial')` row to `raw_data_dialogs`.
- Default docked dialogs on first run: `share/ui/default-dialog-state.ini` (`Notebook0Dialogs=Objects;FillStroke;`).
  Add the tutorial panel there to dock it on first launch.
- Dialog lock: gate in `dialog_open()` in `actions-dialogs.cpp`. Dialogs can also open from menus, since
  menus use the same `win.dialog-open` action, and from some code paths calling `new_dialog` directly
  (`tool_preferences`, etc.). For a hard lock, also gate inside `DialogContainer::new_dialog(name)`.

## 6. Actions and naming (how to map `registry/tools.yaml`)

Actions are Gio actions. Prefix = scope: `app.` (application), `win.` (window), `doc.` (document).
Parameters in the string form: `win.tool-switch('Rect')`. All are registered in `src/actions/actions-*.cpp`
in `add_actions_*()` functions and described in `raw_data_*` tables (label, section, tooltip) used by the
command palette. Menus (`share/ui/menus.ui`) reference actions by the same names. The old "verbs" are gone.
List all actions with `inkscape --action-list`.

Proposed mapping for `registry/tools.yaml` (verified by reading source, not by running):

| friendly name | Inkscape action |
|---|---|
| select | `win.tool-switch('Select')` |
| rect | `win.tool-switch('Rect')` |
| ellipse | `win.tool-switch('Arc')` |
| star | `win.tool-switch('Star')` |
| node | `win.tool-switch('Node')` |
| text | `win.tool-switch('Text')` |
| zoom | `win.tool-switch('Zoom')` |
| fill-and-stroke | `win.dialog-open('FillStroke')` |
| document-properties | `win.dialog-open('DocumentProperties')` |
| transform-dialog | `win.dialog-open('Transform')` |
| layers | `win.dialog-open('Objects')` (titled "Layers and Objects") |
| export | `win.dialog-open('Export')` |
| object-to-path | `app.object-to-path` |
| union | `app.path-union` |
| difference | `app.path-difference` |
| combine | `app.path-combine` |
| inset | `win.path-inset` |
| outset | `win.path-offset` |
| dynamic-offset | `win.path-offset-dynamic` |
| select-all-in-all-layers | `win.select-all-layers` (menu item "Select All in All Layers") |
| join-nodes | **no Gio action.** A button in the node toolbar (`share/ui/toolbar-node.ui` `join_btn`) calls `NodeToolbar` -> `NodeTool::_multipath` (`MultiPathManipulator`, `src/ui/tool/multi-path-manipulator.h`). Needs a new action or a direct hook. |

Related actions you will likely need: `app.object-stroke-to-path`, `app.path-break-apart`,
`app.path-simplify`, `app.select-all`, `app.object-set-attribute`, `win.document-save-as`, the
`app.export-*` family (CLI export options), `win.layer-new`. `app.select-all('all')` is different from
`win.select-all-layers`, so do not conflate them.
`win.select-all-layers` is registered in `src/actions/actions-selection-window.cpp`.

## 7. Extension points for tutorial features

- **Detect what the user did (lesson checks):**
  - Selection: `desktop->getSelection()->connectChanged(slot)`, `connectModified` (`src/selection.h`).
  - Tool changes: `desktop->connectEventContextChanged(slot)`.
  - Document edits: `SPDocument` signals, `DocumentUndo` (`src/document-undo.cpp`), undo history events.
    Each completed user action ends with `DocumentUndo::done(...)`, which is a clean "command used" hook.
  - Object state: read the SVG tree via `SPDocument` / `SPObject` (`src/object/`), e.g. `SPItem` stroke/fill via style.
- **Drive Inkscape (demo runs):** activate actions by name through
  `win->activate_action("path-union")` or `app->activate_action(...)`. Some actions need a selection first, so a demo
  run is "select objects, then activate". `app.select-by-id('rect1')` exists. The CLI `--actions=` string
  uses the same names, which is handy for tests.
- **Highlight UI elements:** use the GTK Inspector (`GTK_DEBUG=interactive`) to find widget names. Menus are
  built from `share/ui/menus.ui`. Toolbars come from `share/ui/toolbar-*.ui`.
- **Persist progress:** `Inkscape::Preferences::get()` (key paths like `/tutorial/progress/L1-01`) stores
  into `preferences.xml` in the profile dir. For lesson files shipped with the app, add a resource type or
  install into `share/` and look it up via `Inkscape::IO::Resource`.
- YAML: Inkscape has no YAML parser. Options are to bundle a small one (e.g. yaml-cpp, which must also exist
  in the MSYS2 environment) or convert YAML to JSON at build time with `lessonlint.py`. Decide before
  writing the loader.

## 8. Design guardrails (from the agreed plan)

- Thin fork: touch upstream files minimally, put new code in new files (`src/tutorial/*`, a panel, an
  unlock manager) so merges from upstream stay cheap.
- Lessons are data (Markdown + YAML) in the lesson folders, validated by `lessonlint.py`. First laser is the xTool P2.
- Progress is local first, then optional TMR sync.

## 9. Gotchas

- GTK3 + gtkmm 3 (not GTK4). Many helper APIs have 1.4-specific forms (`ui/pack.h`, `ui/controller.h`);
  copy surrounding code style.
- Source lists in CMake are explicit; a new file that is not listed will not compile and gives no warning.
- Tool names are case-sensitive strings (`"3DBox"`, `"PaintBucket"`, `"Arc"` for ellipse).
- Pref-path strings (`/tools/nodes`) differ from tool names. The mapping is in `get_tool_data()`.
- `tool_switch` ignores a request for the current tool. "Switched" signals only fire on real changes.
- `LPETool` is only built with `WITH_LPETOOL` (default OFF) but is listed in tool data.
- Dialogs: only one instance per type per container. A second `new_dialog` blinks the existing one.
- Keyboard shortcuts bypass the toolbar but not `tool_switch`; menu items bypass neither. That is why the gate belongs in the action handlers.
- Do not trust the GitHub mirror, `upstream` remote, or the pre-2022 `.git` history for code.
- Windows file dialogs are native Win32 (`filedialogimpl-win32.cpp`), so they behave differently from GTK ones.
