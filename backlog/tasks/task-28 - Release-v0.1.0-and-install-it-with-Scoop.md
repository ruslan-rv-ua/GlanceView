---
id: TASK-28
title: Release v0.1.0 and install it with Scoop
status: To Do
assignee: []
created_date: '2026-12-31T01:42:36Z'
updated_date: '2026-12-31T04:34:16Z'
field_updated_at:
  content: '2026-12-31T04:34:16.357Z'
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
documentation:
  - doc-1
  - doc-3
decisions:
  - decision-2
priority: high
type: chore
ordinal: 7800
workflow_history:
  - at: '2026-12-31T01:42:38Z'
    status: To Do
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
- [ ] #4 glanceview.ini is persisted: the empty file created by Scoop means defaults, and an edited file survives an update and a reinstall
- [ ] #5 scoop uninstall removes the program and keeps the persisted settings unless --purge is used
- [ ] #6 README.md describes installation with Scoop and as a portable zip, no longer says that there is nothing to download, and matches the behaviour of v0.1.0
- [ ] #7 CHANGELOG.md has a dated section for 0.1.0
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Install, update, uninstall and persist were tried on a real Scoop installation
- [ ] #2 The existing glanceview.ini files and other apps of the user were not touched by the tests
<!-- DOD:END -->
