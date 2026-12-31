# GlanceView — Agent & Project Guidelines

## Project Overview
**GlanceView** is an ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView** (taking only the most valuable features).

Core goals:
- **Instant startup** (zero splash screen, no heavy runtime overhead; metrics in doc-1 §2).
- **Click-and-hold zoom/loupe**: press and hold mouse button to immediately zoom and pan around the cursor; release to snap back to fit-to-screen.
- **Minimal, distraction-free UI**: fullscreen-first viewing, `Esc` to close, fast keyboard/wheel navigation.
- **Windows-native ergonomics**: smooth integration with Total Commander and Scoop distribution.

Development approach:
1. Gather and refine the **PRD** and architectural decisions first.
2. Build a lean, fast **MVP** focused on core viewing & hold-to-zoom feel.
3. Add post-MVP features incrementally in small, testable milestones.

## Documentation Structure
- **Project & engineering docs** → inside `backlog/`:
  - `backlog/docs/` — PRD, feature specifications, hotkey/UX specs, build guides.
  - `backlog/decisions/` — Architectural Decision Records (ADRs: language/stack, rendering, image codecs, config format).
  - `backlog/milestones/` — release stages (`v0.1 MVP`, `v0.2`, etc.).
  - `backlog/tasks/` — actionable implementation tasks with Acceptance Criteria.
- **Public / user-facing docs** → repository root (`README.md`, `LICENSE`, `CHANGELOG.md`).

<!-- BACKLOG.MD GUIDELINES START -->
<!-- backlog.md-instructions-version: 2.0.0 -->
## Backlog.md

This project uses Backlog.md for tasks (plans, acceptance criteria, Q&A), drafts, milestones, docs and project decisions.

- `backlog agent-instructions` — Start here for Backlog work.
- `backlog <command> --help` — Commands and options (record changes via CLI only).
<!-- BACKLOG.MD GUIDELINES END -->

## Git Workflow (`git-flow-next` on Windows)
This repository is initialized with **`git-flow-next`** (`classic` preset):

- **`main`** — stable release history only. Do not commit feature work directly to `main`.
- **`develop`** — active development / integration branch.
- **`feature/<name>`** — new features (from `develop`):
  - `git flow feature start <name>`
  - `git flow feature finish <name>`
- **`bugfix/<name>`** — bug fixes for `develop`:
  - `git flow bugfix start <name>` / `git flow bugfix finish <name>`
- **`release/<version>`** — release prep & tagging (from `develop` → merged into `main` & `develop`):
  - `git flow release start <version>` / `git flow release finish <version>`
- **`hotfix/<version>`** — urgent fixes on `main`:
  - `git flow hotfix start <version>` / `git flow hotfix finish <version>`

Order of work for a Backlog task:
1. `git flow feature start <name>`, set the task to In Progress.
2. Implement; update README/CHANGELOG if users are affected.
3. Rebase on `develop`, run the full build and tests, check acceptance criteria and Definition of Done.
4. Write the final summary, set the task to Done and commit it **on the feature branch**, together with the code.
5. `git flow feature finish <name>`, then push `develop` when the user agrees.

The task therefore reaches `develop` already Done; no separate commit on `develop` is needed.

Versions and tags:
- Versions follow SemVer. Tags have the prefix `v` (`v0.1.0`); CI builds releases from `v*` tags.
- `git flow` uses the bare version as tag name, so pass the tag explicitly:
  `git flow release start 0.1.0`, `git flow release finish 0.1.0 --tagname v0.1.0` (the same for `hotfix`).

Rules:
- Always verify the current branch (`git branch --show-current`) before committing.
- Prefer `git flow` commands for branch lifecycle management.
- Line endings are set by `.gitattributes` (LF; CRLF for `.bat`, `.cmd`, `.ps1`) and override a global `core.autocrlf`. Do not commit changes that only alter line endings.
- Keep commits small, focused, and clearly described (e.g., `docs:`, `feat:`, `fix:`, `chore:`).

## Testing & TDD Policy
- Separate pure logic into a `glanceview_core` static library (config parsing, folder scanning/sorting, navigation state, zoom/pan math, loupe state machine, wheel and key mapping, WIC decoding) and keep the Win32/Direct2D/DirectWrite GUI layer thin.
- Use **pragmatic TDD** (`red → green → refactor`) for `glanceview_core` logic via **CTest** (`ctest --output-on-failure --no-tests=error`; without the second flag an empty test suite counts as success).
- Do not mock Win32/Direct2D COM interfaces for the thin UI shell; verify rendering, HiDPI, and tactile hold-to-zoom feel manually plus automated binary/dependency smoke checks.
- Register every test case separately; keep WIC fixtures in `tests/data/`.
- Test binaries must never be bundled into `GlanceView.exe`.

## Build & Toolchain
- Compiler: **GCC from MSYS2 UCRT64** (GCC 16.2+, CMake 4.5+, Ninja 1.13+), locally and in CI (decision-1). Do not build with the Scoop `gcc` package.
- Setup, flags, allowed DLLs and size limit: `backlog/docs/GlanceView-Build-Guide.md` (doc-3).
- Commands:
  - `cmake --preset release`
  - `cmake --build --preset release`
  - `ctest --preset release --output-on-failure --no-tests=error`

## Coding Conventions
- C++20, wide-character Win32 API only (`...W`), `std::wstring` for paths, UTF-8 source files.
- Types `PascalCase`, functions and variables `camelCase`, members with a trailing underscore, files `snake_case`.
- COM through `Microsoft::WRL::ComPtr`; other handles in small RAII types.
- Errors: check every `HRESULT`, typed results from core, no exception leaves `WndProc` or a thread function (decision-7).
- Geometry in physical pixels (decision-4). Apart from reading the settings at the start, no decoding or file access on the UI thread: images and folders belong to the decode worker, saving settings to `ConfigSaver` (decision-5).
- Parse and format numbers with `std::from_chars` / `std::to_chars`; do not use `<iostream>`, `<format>`, `<regex>` or `<locale>` in `src/`.

## Environment
- Target OS: Windows 10/11 (x64)
- Shell: PowerShell (`pwsh`)
- Keep all project changes scoped to `C:\dev\GlanceView` unless explicitly requested otherwise.
