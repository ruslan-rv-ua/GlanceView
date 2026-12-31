---
id: TASK-28
title: Release v0.1.0 and install it with Scoop
status: In Progress
assignee:
  - '@claude'
created_date: '2026-12-31T01:42:36Z'
updated_date: '2026-12-31T05:13:31Z'
field_updated_at:
  status: '2026-12-31T05:09:06.728Z'
  assignee: '2026-12-31T05:09:06.728Z'
  content: '2026-12-31T05:13:31.636Z'
labels:
  - scoop
  - release
milestone: m-0
dependencies:
  - TASK-4
  - TASK-5
  - TASK-6
  - TASK-23
  - TASK-19
  - TASK-29
documentation:
  - doc-1
  - doc-3
decisions:
  - decision-2
modified_files:
  - README.md
  - CHANGELOG.md
priority: high
type: chore
ordinal: 7800
workflow_history:
  - at: '2026-12-31T01:42:38Z'
    status: To Do
  - at: '2026-12-31T05:09:06Z'
    from: To Do
    status: In Progress
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The user wants to install and update v0.1 with one Scoop command instead of copying a file by hand. This also tries out the whole release process on a small version. The user's public bucket is https://github.com/ruslan-rv-ua/scoop-bucket (manifests in bucket/). TASK-23 produces the zip and its SHA-256 from a v* tag; the final check needs the published release, so this task closes last in v0.1. Submitting to the official Scoop buckets is not part of it. Split from TASK-11. Publishing the release and pushing to the bucket need the user's consent.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 v0.1.0 is released with git flow and tag v0.1.0; the GitHub release contains the portable zip and its SHA-256
- [ ] #2 The manifest glanceview.json in the user's scoop-bucket names version, MIT license, homepage, URL and hash, and has checkver and autoupdate for later releases
- [ ] #3 scoop install from the bucket gives a working glanceview command and a Start menu shortcut
- [ ] #4 The folder config is persisted: glanceview.ini in it survives an update and a reinstall, also after an editor that replaces the file; without the file the defaults or the file in %APPDATA% apply
- [ ] #5 scoop uninstall removes the program and keeps the persisted settings unless --purge is used
- [ ] #6 README.md describes installation with Scoop and as a portable zip, no longer says that there is nothing to download, and matches the behaviour of v0.1.0
- [ ] #7 CHANGELOG.md has a dated section for 0.1.0
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Install, update, uninstall and persist were tried on a real Scoop installation
- [ ] #2 The existing glanceview.ini files and other apps of the user were not touched by the tests
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Check that develop is clean, in sync and green in CI. Start release/0.1.0.
2. On the release branch: README (installation with Scoop and as a zip, warning about the unsigned program, no more goals), CHANGELOG section 0.1.0 with the date. Release and debug builds, all tests, check-executable.
3. git flow release finish with tag v0.1.0. Push main, develop and the tag after the user agrees.
4. Check the draft release of CI (files, SHA-256, start of the program), add the text, publish after the user agrees.
5. Write glanceview.json in a separate clone of the bucket, test it as a local manifest (install, command, shortcut, settings, update, reinstall, uninstall), push after the user agrees, then test from the bucket.
6. Record the results, set the task to Done and archive it with a last commit on develop.

Order: README and CHANGELOG must be final before the tag, because the tag and the zip contain them. The Scoop checks need the published release, so this task cannot be Done on the release branch as AGENTS.md asks for features. A last commit on develop that changes only backlog/ closes it.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
How to use CI for the release (from TASK-23, details in doc-3 §6):
1. `project(GlanceView VERSION ...)` in CMakeLists.txt must match the tag (it is 0.1.0 now), otherwise the run fails.
2. After `git flow release finish 0.1.0 --tagname v0.1.0`, push main, develop and the tag with the user's consent. The tag starts CI, which needs 2-3 minutes.
3. CI creates a DRAFT release "GlanceView 0.1.0" with GlanceView-0.1.0-x64.zip and GlanceView-0.1.0-x64.zip.sha256. A draft is visible only to people with write access; its files have no public address, so Scoop cannot install them yet.
4. Check the draft, put the section of CHANGELOG.md into its text, then publish it with the user's consent: `gh release edit v0.1.0 --draft=false`.
5. Scoop: the address is https://github.com/ruslan-rv-ua/GlanceView/releases/download/v0.1.0/GlanceView-0.1.0-x64.zip. The files lie at the root of the zip, so no extract_dir is needed. Take the hash from the .sha256 file of the release, not from a zip made locally: that one has another hash. For autoupdate: "url": ".../v$version/GlanceView-$version-x64.zip", "hash": {"url": "$url.sha256"}.
6. If the run has to be repeated after the draft exists, delete the draft first; CI does not replace an existing release.

Changed on 2026-12-31 by the user's decision: Scoop persists the folder config instead of the single file glanceview.ini (reason in TASK-29).

Preparation on 2026-12-31, before the release:
- Release and debug builds without warnings, 210 tests pass in both, check-executable passes: 424448 bytes, only allowed DLLs.
- Warning of Windows for the unsigned program, tried with the exe marked as downloaded from the internet: SmartScreen shows "Windows protected your PC", unknown publisher, with "More info" > "Run anyway". README explains it. On this PC the marks of downloaded files are not kept (policy SaveZoneInformation=1), so the user does not see it here; normally Windows shows it. A file downloaded by Scoop has no mark and starts without the warning.
- Scoop was tried before the tag, because README is part of the tag and of the zip: a local manifest with packages served on localhost, 0.1.0 and a simulated 0.1.1 with its own version number.
<!-- SECTION:NOTES:END -->
