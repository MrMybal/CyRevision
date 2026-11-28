---
id: git-workflow
title: Utilisation quotidienne de Git
description: Examiner les modifications, créer des commits, gérer les branches et consulter l'historique.
section: Parcours / Git
order: 7
sourceRevision: 3
previous: git-repository
next: branches
---

Ce tutoriel enregistre une petite modification vérifiée dans l'historique Git local. **Prérequis :** un projet Git, Git et Git LFS détectés, et un fichier modifiable sans risque. Aucun dépôt distant ni compte d'hébergement n'est nécessaire.

## Actualiser et examiner {#refresh-and-review}

Vérifiez projet et branche dans l'en-tête, puis actualisez. Sélectionnez un fichier modifié pour examiner sa différence. Les fichiers binaires et LFS sont identifiés ; un pointeur Git LFS décrit un contenu sans contenir l'asset lui-même.

## Créer une révision {#create-a-revision}

```steps
{"items":[{"title":"Faire une petite modification","body":"Modifiez et enregistrez un fichier d’essai du projet sélectionné, puis actualisez Changes.","result":"Le chemin enregistré apparaît dans la liste des changements.","troubleshooting":"Vérifiez dépôt choisi, règles d’exclusion et filtres si le chemin manque. Un tampon non enregistré dans l’éditeur ne modifie pas le disque."},{"title":"Examiner et préparer","body":"Sélectionnez le fichier et examinez sa différence. Préparez les fichiers voulus avec les commandes de sélection proposées ; contrôlez le contenu préparé.","result":"L’index contient le contenu prévu pour cette révision.","troubleshooting":"Après Stage all, vérifiez qu’aucun fichier sans rapport n’est inclus. Voir les [règles d’exclusion et LFS](doc:ignore-lfs-rules)."},{"title":"Créer le commit local","body":"Saisissez un message décrivant le changement, puis créez la révision.","result":"Le nouveau commit apparaît dans History. Si un fichier n’a pas été modifié à nouveau, son changement enregistré n’est plus en attente.","troubleshooting":"Lisez l’erreur exacte dans [Console & Logs](doc:console-logs). Corrigez identité, hook ou conflit non résolu avant de réessayer."},{"title":"Vérifier le résultat enregistré","body":"Ouvrez l’[historique](doc:git-history), sélectionnez la nouvelle révision et examinez fichiers et différences.","result":"Les fichiers voulus et le message sont enregistrés localement. Rien n’est publié avant un Push distinct ou un échange autorisé entre pairs."}]}
```

```diagram
{"type":"flow","title":"D’une modification locale à une révision publiée","description":"Suivez les flèches des fichiers enregistrés vers l’index puis le commit local. Le push final est facultatif et exige un dépôt distant configuré.","nodes":[{"id":"worktree","label":"Fichiers de travail enregistrés","x":20,"y":20},{"id":"index","label":"Index : contenu préparé","x":300,"y":20},{"id":"commit","label":"Commit local","x":580,"y":20},{"id":"remote","label":"Dépôt distant : publication facultative","x":860,"y":20}],"edges":[{"from":"worktree","to":"index","label":"Stage"},{"from":"index","to":"commit","label":"Commit"},{"from":"commit","to":"remote","label":"Push"}]}
```

L'index est la zone de préparation. Un commit en enregistre le contenu dans le dépôt local ; Push est une opération distincte. Agrandissez le schéma ou ouvrez son alternative textuelle pour lire chaque connexion.

## Branches et dépôts distants {#branches-and-remotes}

Créez ou changez de branche dans [Branches](doc:branches). Fetch télécharge les références distantes sans modifier les fichiers de travail. Pull intègre la branche suivie. Push publie les commits locaux ; [configurez un dépôt distant](doc:git-repository#add-a-remote) si nécessaire. Si Push est refusé, [examinez la cause](doc:troubleshooting#push-rejected) avant de réessayer.

## Explorer l’historique {#history-explorer}

Recherchez par message, auteur ou hash. Sélectionnez deux révisions pour une comparaison A ↔ B. Exporter un fichier historique crée une copie séparée ; Restore modifie le fichier de travail et demande une vérification distincte. Suivez le guide [historique des commits et fichiers](doc:git-history).

```image
{"id":"git","src":"assets/git.fr.svg","alt":"Les fichiers enregistrés sont préparés, enregistrés dans un commit local puis éventuellement publiés vers un dépôt distant.","controls":"minimal"}
```
