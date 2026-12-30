# GlanceView — Agent & Project Guidelines

## Project Overview
**GlanceView** is an ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView** (taking only the most valuable features).

Core goals:
- **Instant cold startup** (zero splash screen, no heavy runtime overhead).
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

Rules:
- Always verify the current branch (`git branch --show-current`) before committing.
- Prefer `git flow` commands for branch lifecycle management.
- Keep commits small, focused, and clearly described (e.g., `docs:`, `feat:`, `fix:`, `chore:`).

## Testing & TDD Policy
- Separate pure logic into a `glanceview_core` static library (config parsing, folder scanning/sorting, navigation state, zoom/pan math, WIC decoding) and keep the Win32/Direct2D/DirectWrite GUI layer thin.
- Use **pragmatic TDD** (`red → green → refactor`) for `glanceview_core` logic via **CTest** (`ctest --output-on-failure`).
- Do not mock Win32/Direct2D COM interfaces for the thin UI shell; verify rendering, HiDPI, and tactile hold-to-zoom feel manually plus automated binary/dependency smoke checks.
- Test binaries must never be bundled into `GlanceView.exe`.

## Environment
- Target OS: Windows 10/11 (x64)
- Shell: PowerShell (`pwsh`)
- Keep all project changes scoped to `C:\dev\GlanceView` unless explicitly requested otherwise.
