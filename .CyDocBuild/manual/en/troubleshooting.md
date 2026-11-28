---
id: troubleshooting
title: Troubleshooting and safety
description: Diagnose missing tools, failed exchanges, partial transfers, and common repository problems.
section: Help and recovery
order: 47
revision: 3
previous: backups
next: diagnostics
---

Start with the exact symptom and the selected project. Read the operation's error before retrying. Keep your working copy and recovery data while investigating; use [Diagnostics](doc:diagnostics) when the checks below do not explain the failure.

## Tools not detected {#tools-not-detected}

**Symptom:** Git actions are unavailable or a tool cannot be found.

- **Check:** run **git --version** and **git lfs version** in a terminal; check the project's mode and configured executable paths.
- **Action:** install/configure the missing tool and restart CyRevision after changing PATH. Enable Syncthing or WireGuard only if the selected workflow needs it.
- **Success:** the tool is detected and the mode's expected workspace is available. For a missing tab, also check [plugins and visible tabs](doc:project-modes#change-safely).

## Push rejected {#push-rejected}

**Symptom:** local commits exist but Push fails.

- **Check:** read whether the error concerns authentication, branch protection, the upstream or diverging history. Verify the [remote URL](doc:git-repository#add-a-remote).
- **Action:** correct access/configuration for an authentication error. For divergence, Fetch and inspect the incoming branch; integrate deliberately and [resolve conflicts](doc:merge-conflicts) before retrying.
- **Success:** the intended branch publishes successfully and its remote reference matches your intended result. A successful Fetch alone does not publish local commits.

```callout
{"type":"warning","title":"Preserve shared history","body":"Do not use force push as a generic repair. Replacing remote history must be deliberate and coordinated with the people using that branch."}
```

## Pair exchange not moving {#pair-exchange-not-moving}

**Symptom:** a Git/LFS peer exchange stops progressing.

- **Check:** the dedicated Sync instance is running, the peer is connected and its membership certificate has the role needed for the exchange. See [peer admission](doc:sync-and-peers#peer-admission).
- **Action:** restore the project instance's connectivity and authorized membership. For an import requiring Git write access, confirm that role. A file in the exchange folder needs an authorized signed inventory before import.
- **Success:** the authorized inventory is accepted and the expected revision/object becomes available. File-only Sync conflicts follow a [separate procedure](doc:sync-conflicts).

## Partial lfs files {#partial-lfs-files}

**Symptom:** a transfer leaves files ending in **.cyrevision-partial**.

- **Check:** these are local resumable staging files; check connection and free space, then the exchange log.
- **Action:** resume the supported exchange. It verifies the existing prefix and completes or safely restarts the copy. Do not rename partial files into the LFS object store.
- **Success:** the verified complete object becomes available to the operation needing it. See [LFS history and payload availability](doc:lfs-time-machine).

## Safe recovery {#safe-recovery}

Keep the working tree, active .git directory, backup store and cold archive separate. Before replacing or deleting data, create a snapshot and [test a restore into another empty folder](doc:backups#restore). Success means opening the expected recovered files, not merely seeing a snapshot in a list.

## Graph is empty or incomplete {#graph-empty}

Check that the repository contains commits, then inspect branch scope, limits and filters. Use Fit and reanalyze with modest limits. A bounded sample can omit relationships; it does not establish that a dependency does not exist. See [how to interpret graphs](doc:git-graphs#interpret-the-views).

## Help does not load or search finds nothing {#help-unavailable}

Restore the entire installed **Documentation** folder, including **DocData**, then open **Documentation.html** again. The reader needs no server or Internet connection. If it opens but search is empty, clear the content/language filters and try a task name. See [reader controls](doc:navigation#help). Browser storage policy can prevent reading positions, bookmarks or notes from persisting.

```image
{"id":"settings","src":"assets/settings.en.svg","alt":"Check the project, tools and settings before repeating a failed operation.","controls":"minimal"}
```

[Gather useful diagnostics](doc:diagnostics#report-a-problem)
