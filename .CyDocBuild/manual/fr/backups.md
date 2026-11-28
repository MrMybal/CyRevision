---
id: backups
title: Backups, rétention et archive froide
description: Créer des snapshots dédupliqués et copier les anciens contenus vers un stockage moins cher.
section: Parcours / Sauvegardes
order: 29
sourceRevision: 3
previous:
next: troubleshooting
---

Un instantané est un état restaurable à un moment donné, indépendant des commits Git et de la synchronisation. **Objectif :** en créer un et restaurer un fichier d'essai ailleurs avant de compter sur la sauvegarde. **Prérequis :** un projet enregistré, un emplacement de sauvegarde accessible en écriture et de l'espace pour restaurer.

## Snapshots {#snapshots}

```steps
{"items":[{"title":"Choisir l’emplacement de sauvegarde","body":"Sélectionnez le projet et son emplacement de sauvegarde. Séparez ce stockage du dossier de travail et du .git actif ; examinez les exclusions.","result":"Le stockage et le projet sont identifiables. Les fichiers nécessaires ne sont pas exclus.","troubleshooting":"Vérifiez les droits d’écriture et l’espace libre. Caches Unreal et sorties de compilation sont exclus par défaut."},{"title":"Créer un instantané","body":"Lancez la sauvegarde et attendez sa fin avant de modifier la rétention.","result":"Un instantané terminé est disponible pour une restauration.","troubleshooting":"Lisez l’erreur dans [Console & Logs](doc:console-logs) ; une opération incomplète n’est pas un point de récupération vérifié."}]}
```

Les objets sont adressés par SHA-256 : un contenu identique est stocké une seule fois. La déduplication économise de l'espace sans créer une autre copie physique du stockage.

## Rétention {#retention}

Choisissez une chronologie, un nombre maximal de versions, un âge maximal ou un budget de stockage. La rétention s'applique au stockage actif après la réussite d'un instantané. Testez la restauration avant de laisser expirer les anciens points de récupération.

## Restauration {#restore}

```steps
{"items":[{"title":"Restaurer dans un autre dossier vide","body":"Choisissez l’instantané terminé et un dossier vide distinct du projet et du stockage de sauvegarde.","result":"Les fichiers restaurés sont écrits à cet endroit ; le projet de travail reste disponible.","troubleshooting":"Si la destination contient des fichiers, choisissez un autre dossier vide. CyRevision refuse l’écrasement sauf si l’opération l’autorise explicitement."},{"title":"Contrôler le contenu récupéré","body":"Ouvrez un fichier représentatif dans son application et comparez le contenu nécessaire à l’instantané choisi.","result":"La version attendue est lisible. Gardez le projet d’origine jusqu’à la réussite de ce contrôle.","troubleshooting":"Si du contenu manque, vérifiez exclusions et instantané choisi. Ne supprimez ni l’unique copie de travail ni le stockage de sauvegarde pendant l’enquête."}]}
```

## Archive froide {#cold-archive}

Choisissez un disque secondaire, un dossier NAS ou un stockage objet monté, puis un âge d'archivage. Les manifestes admissibles et objets manquants sont copiés ; les instantanés récents restent actifs. L'archivage ne supprime pas automatiquement la copie active. Gardez l'archive montée et accessible lors du contrôle de récupération.

```image
{"id":"backups","src":"assets/backups.fr.svg","alt":"Créer un instantané dans le stockage actif, vérifier une restauration puis appliquer la rétention ou copier les instantanés admissibles vers une archive froide.","controls":"minimal"}
```

[Récupération sûre](doc:troubleshooting#safe-recovery) · [Différences avec la synchronisation](doc:sync-and-peers)
