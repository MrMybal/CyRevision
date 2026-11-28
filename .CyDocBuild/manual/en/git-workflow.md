---
id: git-workflow
title: Everyday Git workflow
description: Review changes, create commits, work with branches, and inspect history without leaving CyRevision.
section: Workflows / Git
order: 7
revision: 3
previous: git-repository
next: branches
---

Use this tutorial to record a small, reviewed change in local Git history. **Prerequisites:** a Git project, Git and Git LFS detected, and a file you can safely edit. No remote or hosting account is needed.

## Refresh and review {#refresh-and-review}

Check the project and branch in the header, then Refresh. Select a changed file to inspect its difference. Binary and LFS files are identified explicitly; a Git LFS pointer describes a payload rather than containing the asset itself.

## Create a revision {#create-a-revision}

```steps
{"items":[{"title":"Make one small change","body":"Edit and save a sample file in the selected project, then refresh Changes.","result":"The saved path appears in the changes list.","troubleshooting":"Check the selected repository, ignore rules and file filters if the path is absent. An unsaved editor buffer is not a disk change."},{"title":"Review and stage","body":"Select the file and inspect the difference. Stage the intended files using the offered selection controls; review the staged content.","result":"The index contains the content intended for this revision.","troubleshooting":"If you used Stage all, check for unrelated files before committing. See [ignore and LFS rules](doc:ignore-lfs-rules)."},{"title":"Commit locally","body":"Enter a message describing the change, then create the revision.","result":"The new commit appears in History. A file without further edits no longer has that committed change pending.","troubleshooting":"Read the exact error in [Console & Logs](doc:console-logs). Resolve any identity, hook or unresolved-conflict error before retrying."},{"title":"Verify the recorded result","body":"Open [History](doc:git-history), select the new revision and inspect its file list and difference.","result":"The intended files and message are recorded locally. Nothing is published until a separate Push or authorized peer exchange."}]}
```

```diagram
{"type":"flow","title":"A local change becomes a published revision","description":"Follow the arrows from saved files to the index and local commit. The final push is optional and requires a configured remote.","nodes":[{"id":"worktree","label":"Saved working files","x":20,"y":20},{"id":"index","label":"Index: staged content","x":300,"y":20},{"id":"commit","label":"Local commit","x":580,"y":20},{"id":"remote","label":"Remote: optional publication","x":860,"y":20}],"edges":[{"from":"worktree","to":"index","label":"Stage"},{"from":"index","to":"commit","label":"Commit"},{"from":"commit","to":"remote","label":"Push"}]}
```

The index is the staging area. A commit records its content in the local repository; Push is a separate operation. Enlarge the diagram or open its text alternative to read each connection.

## Branches and remotes {#branches-and-remotes}

Create or switch local branches from [Branches](doc:branches). Fetch downloads remote references without changing working files. Pull integrates the configured upstream. Push publishes local commits; [configure a remote](doc:git-repository#add-a-remote) only when needed. If Push is rejected, [inspect the cause](doc:troubleshooting#push-rejected) before retrying.

## History explorer {#history-explorer}

Search commits by message, author or hash. Select two revisions for an A ↔ B comparison. Exporting a historical file writes a separate copy; Restore changes the working file and deserves a separate review. Follow [commit and file history](doc:git-history).

```image
{"id":"git","src":"assets/git.en.svg","alt":"Saved working files are staged, committed locally and optionally pushed to a remote.","controls":"minimal"}
```
