---
id: git-graphs
title: Commit network and repository graphs
description: Explore history topology and sampled file relationships.
section: Workflows / Git
parent: git-history
order: 15
revision: 3
previous: git-history
next:
---

Use Git graphs to answer a specific question: which commits share an ancestor, or which files changed together? The repository analysis is read-only: it does not fetch, modify the index or rewrite history.

## Analyze {#analyze}

1. Select a Git repository with commits and open **Git > Git graphs**.
2. Choose commit/file limits and whether to include all branches. Start with modest limits on a large repository.
3. Run **Analyze repository**, wait for completion and check the sample size before drawing conclusions.

**Expected result:** the selected view displays the analyzed sample. A repository without commits has no commit topology. If it looks empty, check scope and filters, then Fit or reanalyze; see [graph troubleshooting](doc:troubleshooting#graph-empty).

## Interpret the views {#interpret-the-views}

- **Commit network:** parent/child ancestry and merge lanes. Geometry is not elapsed time or a measure of work.
- **File relations:** files changed together in the analyzed sample. Co-change is not proof of a runtime dependency.
- **Git activity:** counts within the chosen sample and scope. It does not measure individual productivity.
- **Unreal dependencies:** relationships available from metadata/parser support. This is not a complete Unreal Engine load.

### Read a merge example {#merge-example}

This small illustration is explanatory data, independent of your repository. Follow connections from parent to child: A → B, A → C, then B → M and C → M. M is a merge because it has two parents. Select a node to read its role; its position does not represent a timestamp.

```graph
{"id":"commit-topology","title":"Example: two branches and a merge","controls":"minimal","nodes":[{"id":"A","title":"A · common base","description":"A precedes B and C. The two branches share this ancestor.","x":0,"y":110,"outputs":[{"id":"children","label":"Children","type":"data"}]},{"id":"B","title":"B · feature work","description":"B descends from A on the feature branch. It is one parent of M.","x":320,"y":0,"inputs":[{"id":"parents","label":"Parents","type":"data"}],"outputs":[{"id":"children","label":"Children","type":"data"}]},{"id":"C","title":"C · work on main","description":"C descends from A on main. It is the other parent of M.","x":320,"y":230,"inputs":[{"id":"parents","label":"Parents","type":"data"}],"outputs":[{"id":"children","label":"Children","type":"data"}]},{"id":"M","title":"M · merge commit","description":"M has two parents: B and C. This describes ancestry, not file transfer order.","x":640,"y":110,"inputs":[{"id":"parents","label":"Parents","type":"data"}]}],"links":[{"from":["A","children"],"to":["B","parents"]},{"from":["A","children"],"to":["C","parents"]},{"from":["B","children"],"to":["M","parents"]},{"from":["C","children"],"to":["M","parents"]}]}
```

The graph initially lets the page scroll normally. Choose **Explore graph** to drag, wheel-zoom or pan with arrow keys; +/− zoom and Home fits the view. Escape leaves exploration. **Text view: nodes and connections** lists the same relationships and offers search and Show controls. Enlargement stays inside this window.

## Navigate {#navigate}

In the **application's Git graphs view**, drag to pan; wheel scrolls vertically, Shift+wheel horizontally and Ctrl+wheel zooms where indicated. Fit or double-click returns the graph to view. Select a node or row to inspect commit metadata. Resize a cramped window. These application controls differ from the reader example above.

The diagram below explains a different question: how saved work becomes a commit and is optionally published. Stage/Commit/Push are workflow actions, rather than commit ancestry edges.

```image
{"id":"git","src":"assets/git.en.svg","alt":"Working files, index, local commit and remote describe the publication workflow, distinct from the ancestry example above.","controls":"minimal"}
```

[Inspect actual commits and files](doc:git-history) · [Practice a local commit](doc:git-workflow#create-a-revision)
