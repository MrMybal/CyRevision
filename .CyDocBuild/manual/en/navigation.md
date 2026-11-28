---
id: navigation
title: Navigation and multiple windows
description: Projects, tabs, tables and detached views.
section: Get started
parent: getting-started
order: 1
revision: 3
previous: getting-started
next: project-modes
---

## Projects and workspaces {#projects-and-workspaces}

The left sidebar contains projects only. Select a project to make it active; its name, branch, mode and counters appear in the header. Groups organize the catalogue without moving files. A scan can continue in the background while another project is selected.

## Open a view {#open-a-view}

1. Select a category such as Git or Code & Assets.
2. Select its second-level tab, for example History or Solution Explorer.
3. Use View > Detach current tab, the Detach action or a tab's context menu to open an auxiliary window.
4. Use View > Open windows to focus an existing window or close auxiliary views.

Detached views share the active project's services; they are not independent copies of a repository. Check the project header before an action. Closing a view does not delete project data.

## Tables and loading {#tables-and-loading}

Drag a column separator to resize, drag a header to reorder and use the header context menu to hide columns where offered. Horizontal scrolling exposes long paths. Orange identifies the selected tab; action buttons belong to the toolbar. A spinner or loading label indicates an outstanding request. Cancel affects the current cancellable operation, not completed work.

## Help {#help}

F1 opens the chapter for the active application view. Help > User guide opens the starting page, even without a project. Follow the breadcrumb to a parent topic; Previous/Next follows the learning path chosen for the page.

Use the top search field or Ctrl+K to find a task, setting or API symbol. Results show the topic and matching section with an excerpt; select one to jump there. Clear the content/language filters when a query is too narrow. Illustrated guides remain in the Guides filter.

Expand topics in the sidebar; hover or focus shortened titles to read their complete names and descriptions. The language selector keeps the current page and shared section; choose a theme for comfortable reading. Reading and sidebar positions persist when browser storage permits it.

Use **My space** for local bookmarks and personal notes. These belong to this browser's storage; keep any export offered by the reader if you need to move them. They are separate from the project's files and the shipped manual.

Illustrations enlarge inside the reader; Escape reduces them and restores focus. Diagrams also offer a text alternative. The [graph example](doc:git-graphs#merge-example) includes a searchable text view and an explicit exploration mode, so ordinary scrolling keeps moving the page.

```image
{"id":"workspace-v2","src":"assets/workspace-v2.png","alt":"Navigation and multiple windows","controls":"minimal"}
```

[Getting started](doc:getting-started)
