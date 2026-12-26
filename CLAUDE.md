# Setsmith: working notes for Claude

Setsmith is its own card editor, built on Magic Set Editor 2 (credited in the About box and README). Its own version is `SETSMITH_VERSION` in `CMakeLists.txt` (root `claude/versioning.md` rules); never change the `project()` version, which is MSE's 2.5.6 and is written into set files. The exe is `build/setsmith.exe`, and settings live in `%APPDATA%\Setsmith`. It is based on haganbmj/MagicSetEditor2 2.5.6 (Unofficial) and lives on branch `main` of github.com/dontdoubtdusty/setsmith (remote `origin`); `upstream` is haganbmj/MagicSetEditor2, kept for pulling fixes.
- `ROADMAP.md` is the plan and the decisions record (with the why behind each decision). Read it first.
- `claude/` holds the working docs: the file map, session log, QA plan and the task board.

## Commands

Build and test. Run from the repo root in PowerShell.

| What | Command |
|---|---|
| Build + render test + GUI smoke test | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\check.ps1` |
| Rebuild the slim template data | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\make-slim-data.ps1` |
| Installed copy + Desktop and Start menu shortcuts | `Build Setsmith.bat` (data, build, copy to `..\Setsmith App`; `tools\build-app.ps1`). Run after meaningful changes |
| Test the `/card` tools (after changing `card*.ps1` or the export code) | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\card-test.ps1` |
| Speed bench (start-up and export times, avg/p90/worst, memory) | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\bench.ps1` (after `check.ps1`; results in `claude/checkup.md`) |
| Make cards on Linux (cloud sessions) | `tools/linux/setup.sh` once (about 2 minutes), then `tools/linux/card.sh` with the same options as `card.ps1` |
| Task board | `claude/board.md` (`Board.bat` opens it; format `../claude/kit/board/README.md`) |

- **Toolchain:** MSYS2 UCRT64 at `D:\msys64` (GCC, CMake, Ninja, wxWidgets 3.2, Boost.Regex, Hunspell). `check.ps1` drives it through `D:\msys64\usr\bin\bash.exe`, so you don't need to open an MSYS2 shell.
- **Reconfigure after adding or removing sources.** CMake finds sources with `file(GLOB)`, and `check.ps1` reconfigures every run.
- **Running the exe outside MSYS2:** it needs the 18 MSYS2 DLLs next to it in `build/`, plus `build/resource/` (the post-build step copies it) and `build/data/` (from `make-slim-data.ps1`).
- **Changing an icon:** Ninja doesn't see `.ico` changes, so touch `resource/win32_res.rc` to rebuild the exe icon. The post-build step then copies `resource/` again for the window icon. Regenerate the app icon with `tools/make-icon.ps1 -Out resource\icon\app.ico`.
- **Render test:** `tools/slim-test.mse-set` is compared against the hashes in `tools/slim-test.reference.txt`. If you change rendering on purpose, regenerate the reference and say so in the commit.

## Architecture

| Folder | Contents |
|---|---|
| `src/data/` | Sets, cards, games, styles, fields and actions (undoable edits) |
| `src/script/` | The template scripting language |
| `src/render/` | Drawing card values. `render/symbol/filter.*` holds the rarity coloring, including uploaded image symbols |
| `src/gfx/` | Image generation used by templates (`generated_image.cpp`, `SymbolToImage`) |
| `src/gui/` | wxWidgets UI: `set/` holds the tabs (Cards, Style, Set info) and `value/` the field editors |
| `src/cli/` | `setsmith.com` / `setsmith-cli`, used by the render test |

## Working rules

- No emojis in code, docs or UI text.
- Ask multiple-choice questions with at most 4 options, the recommended one first. Push back on ideas that hurt simplicity or speed.
- Build features fully, then verify them with `check.ps1`. For UI changes, also check the real GUI.
- Keep internal MSE identifiers (`.mse-*` extensions, `mse_version`, the `magicseteditor.exe` package ID). Templates depend on them.
- Write plain comments. Mark changes from upstream with `Setsmith:` so upstream merges stay readable.
- Reuse existing code (`filter_symbol`, `value_action`, `show_queued_messages`) before writing new code.
- **Commits:** Claude may commit and push new changes to `origin` (`main`) without asking (standing permission, 2026-11-12). Never push to `upstream`.
- **Decisions:** record each decision in the decisions table in `ROADMAP.md`, with the why.
- `README.md` follows `claude/readme-format.md` (user-facing only, Drowse format); convert an old README the next time you work here.
- **After changes:** give a short summary of what changed and what was verified.
- **Wrap-up at the end of a session:**
  - Add a dated entry to `claude/session-log.md`.
  - Update `claude/board.md` and `claude/file-map.md` if files moved.
  - Update `ROADMAP.md`.
- **"Instructions:" convention:** a user message starting with "Instructions:" is a standing rule. Add it to this file.

## Related

`custom-uvs` (separate repo) is the UniVersus web app that borrows ideas from this project. Never push its main without asking.

<!-- CORE RULES START -->
## Core rules
A short copy of the owner's shared rules, for a session that has only this repo. Where the full shared rules are loaded, they win over this block; this project's own rules win over both. Don't edit it here (master: `claude/core-rules.md` in the owner's root folder).
- **Start:** read the last rows of `claude/session-log.md`, plus `claude/decisions.md` and `claude/lessons.md` if they exist. Never re-propose something the decisions list as rejected.
- **Asking:** ask only what changes the result, as multiple choice with the recommended option first. If it is obvious or easy to change later, decide and say what you chose.
- **Scope:** change only what was asked. List other problems instead of fixing them; ideas go in `claude/ideas.md`. Never change a test just to make it pass.
- **Focus:** before starting something new while the current phase is unfinished, say so in one line and ask whether it waits. Push back on a bad or oversized plan before building, not after.
- **Proof:** find the cause before fixing. Look at screenshots of visual changes. Say which checks ran, what they gave, and what could not be checked.
- **Git:** commit and push only when asked, unless this project's rules say otherwise. Stage files by name; never `git add -A`, `git add .`, `git commit -a`, amend, `--no-verify` or `git stash`.
- **Style:** no emojis anywhere (icons are inline SVG). Plain language, and one plain comment per method or block. Don't sugarcoat problems.
- **Versions:** `claude/versioning.md`, `claude/changelog-format.md` and `claude/readme-format.md`.
- **Finish:** say in a few lines what changed, why, and which files. On "wrap up": add a row to `claude/session-log.md`, write down decisions and lessons, and list loose ends.
<!-- CORE RULES END -->
