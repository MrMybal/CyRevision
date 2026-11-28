---
id: getting-started
title: Getting started
description: Choose a project mode, register a folder, and understand which tools are optional.
section: Get started
order: 0
revision: 3
previous:
next: navigation
---

CyRevision helps teams working on large projects review revisions, exchange files and recover earlier work. Git, synchronization, backups and VPN are independent: choose the services the project needs.

Start with a local project. Hosting accounts, peers and VPN are only needed for the corresponding collaboration tasks. For a first Git session, follow the tutorial below; for file-only work, choose Sync or Backup.

## Create a repository {#create-a-repository}

Use **Open repository** for an existing Git project, **Clone** for a remote copy, or **Create repository** for a new Git project. **Add folder** registers a folder for Sync or Backup without initializing Git. Check the selected folder before continuing.

## Project modes {#project-modes}

- **Git — keep local revisions:** commits, branches and Git LFS; a remote is optional.
- **Git + Sync — keep revisions and share with peers:** local Git plus signed Git/LFS exchange.
- **Sync — share current files without Git:** the selected folder's current files.
- **Sync + Versions — share files with file versioning:** current files and Syncthing versions, without Git branches.
- **Backup — keep recoverable snapshots:** deduplicated snapshots without continuous synchronization.

[Compare modes and change safely](doc:project-modes). Synchronization can propagate unwanted changes; keep an independent backup and test recovery.

```image
{"id":"modes","src":"assets/modes.en.svg","alt":"Git, Sync, Backup and VPN are independent services selected for the project.","controls":"minimal"}
```

## Requirements {#requirements}

Install Git and Git LFS for Git workflows. Syncthing is needed only for Sync; WireGuard only for VPN. Selecting a project does not itself authorize optional service startup: check the project's explicit automatic-start settings in [Project modes](doc:project-modes#change-safely).

## Native V2 and Classic {#native-v2-and-classic}

V2 is the native CyUI interface on Windows. Classic is available through **View > Classic interface** and is the cross-platform interface. Both use the same project services and local manual. English is the default; choose French in **Edit > Language** or independently in the reader's language selector.

## First session {#first-session}

**Goal:** register a project and inspect its state before changing files. **Prerequisites:** an existing project folder; Git and Git LFS for the Git route.

```steps
{"items":[{"title":"Open the right folder","body":"Open an existing repository, Clone, Create repository or Add folder as appropriate.","result":"The project appears in the sidebar and its name appears in the header.","troubleshooting":"If the folder is not a Git repository, choose Add folder for file-only work or deliberately create a repository. See [tool detection](doc:troubleshooting#tools-not-detected)."},{"title":"Choose its mode","body":"Open Overview > Project and choose the mode matching your goal. Check service and automatic-start settings.","result":"The available workspaces match the mode. Optional services run only according to the settings you selected.","troubleshooting":"If a view is missing, check [mode, plugins and visible tabs](doc:project-modes#change-safely)."},{"title":"Inspect before changing anything","body":"Check the project and branch in the header. For Git, open Changes and select a file to inspect its difference.","result":"You know which files have local edits and which project an action will affect.","troubleshooting":"An unchanged repository can have an empty Changes list. Refresh and check filters before assuming files are missing."},{"title":"Continue with one task","body":"Follow [your first local commit](doc:git-workflow#create-a-revision), [peer exchange](doc:sync-and-peers) or [snapshot and restore](doc:backups).","result":"You have a clear next task. A local commit does not publish, and a backup is separate from synchronization."}]}
```

## Interface tour {#interface-tour}

The screenshots use an English sample project and may show another theme or an earlier interface version. Select a thumbnail to compare the workspace, history and file-diff views; captions follow the manual language.

```image
{"id":"workspace-v2","src":"assets/workspace-v2.png","alt":"Sample workspace with projects at left, changes in the center and file preview at right.","controls":"minimal"}
```

```gallery
{"id":"interface-tour","title":"Find your way around","controls":"minimal","items":[{"type":"image","src":"assets/workspace-v2.png","alt":"Projects, changes and file preview","title":"Prepare changes","description":"Projects stay on the left; the active project's tools occupy the main workspace."},{"type":"image","src":"assets/history-v2.png","alt":"Revisions, commit files and comparison","title":"Explore history","description":"Choose a revision, then a file, to inspect its difference."},{"type":"image","src":"assets/split-diff-v2.png","alt":"Compare two versions side by side","title":"Compare versions","description":"The two panes show the same file in the selected revisions."}]}
```

## Choose your next task {#choose-your-next-task}

- [Find projects, tabs and contextual help](doc:navigation).
- [Review and commit local changes](doc:git-workflow).
- [Share with authorized peers](doc:sync-and-peers).
- [Create a snapshot and test a restore](doc:backups).
- [Diagnose a failed operation](doc:troubleshooting).
- [Develop an extension using the public API](doc:plugin-api).
