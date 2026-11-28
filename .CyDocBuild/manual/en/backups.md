---
id: backups
title: Backups, retention, and cold archive
description: Create deduplicated snapshots and copy older content to cheaper mounted storage.
section: Workflows / Backups
order: 29
revision: 3
previous:
next: troubleshooting
---

A snapshot is a recoverable point in time, independent of Git commits and file synchronization. **Goal:** create one and restore a sample file to a separate folder before relying on the backup. **Prerequisites:** a registered project, a writable backup location and space for the restore.

## Snapshots {#snapshots}

```steps
{"items":[{"title":"Choose the backup location","body":"Select the project and its backup location. Keep the backup store separate from the working tree and active .git directory; review exclusions.","result":"The selected store and project are identifiable. Files you need are not excluded.","troubleshooting":"Check write access and free space. Unreal caches and build outputs are excluded by default."},{"title":"Create a snapshot","body":"Run the snapshot operation and wait for completion before changing retention settings.","result":"A completed snapshot is available to select for restoration.","troubleshooting":"Read the operation error in [Console & Logs](doc:console-logs); an incomplete operation is not a verified recovery point."}]}
```

Objects are addressed by SHA-256, so identical content is stored once. Deduplication saves space but does not create another physical copy of the store.

## Retention {#retention}

Choose a timeline, maximum version count, maximum age or storage budget. Retention applies to the active store after a snapshot succeeds. Test restoration before allowing older recovery points to expire.

## Restore {#restore}

```steps
{"items":[{"title":"Restore to a separate empty folder","body":"Select the completed snapshot and an empty destination distinct from the project and backup store.","result":"The restored files are written to that destination; your working project remains available.","troubleshooting":"If the destination contains files, choose another empty folder. CyRevision refuses overwrites unless the operation explicitly permits them."},{"title":"Check the recovered content","body":"Open a representative file in its owning application and compare the required content with the snapshot you selected.","result":"You can read the expected version. Keep the original project until this check succeeds.","troubleshooting":"For missing content, check exclusions and the chosen snapshot. Do not delete the only working copy or backup store while investigating."}]}
```

## Cold archive {#cold-archive}

Select a secondary disk, NAS folder or mounted object storage and choose an archive age. Eligible manifests and missing objects are copied while recent snapshots stay active. Cold archiving does not automatically delete the active copy. Keep the archive mounted and accessible when checking recovery.

```image
{"id":"backups","src":"assets/backups.en.svg","alt":"Create a snapshot in the active store, verify a restore, then apply retention or copy eligible snapshots to a cold archive.","controls":"minimal"}
```

[Safe recovery](doc:troubleshooting#safe-recovery) · [How synchronization differs](doc:sync-and-peers)
