---
id: DRAFT-7
title: Settings in the right-click menu
status: Draft
assignee: []
created_date: '2026-12-31T05:57:41Z'
updated_date: '2026-12-31T05:58:42Z'
labels:
  - draft
  - config
  - ui
dependencies: []
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Idea: Change the settings of glanceview.ini from the right-click menu. Today they can only be changed by editing the file, which a user has to know about; the menu makes a separate settings dialog unnecessary.

BEFORE PLANNING: ask the user which values to offer in the three submenus (initial zoom, background color, cursor hiding). The sets of values are not agreed yet; do not choose them yourself.

Agreed with the user on 2026-12-31:
- The items are in the main menu, in a group of their own, without a common "Settings" submenu.
- Items with a check mark: details in the corner (ShowHud, key I), fullscreen (Fullscreen, key F11), loop through the folder (LoopFolder), enlarge small images (UpscaleSmallImages).
- Items with a submenu of values: initial zoom (ZoomFactor), background color (BackgroundColor), hide the cursor after (CursorHideSec).
- An item that opens the settings file, for exact values.
- A menu item with a key does exactly the same as the key, including saving the choice.

Proposed, to be confirmed at planning:
- A value from the file that is not in the submenu is shown there as an extra, selected line.
- A change applies at once; today the settings are read only at the start.

Related: TASK-14 brings the menu itself with the first two check marks. Remembering I and F11 in glanceview.ini comes before it (TASK-30); decision-2 and doc-1 §3.6 currently say that GlanceView never writes the file.
<!-- SECTION:DESCRIPTION:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
