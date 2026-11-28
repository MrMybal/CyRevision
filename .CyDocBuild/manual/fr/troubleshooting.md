---
id: troubleshooting
title: Dépannage et sécurité
description: Diagnostiquer les outils absents, échanges bloqués, transferts partiels et problèmes Git courants.
section: Aide et récupération
order: 47
sourceRevision: 3
previous: backups
next: diagnostics
---

Partez du symptôme exact et du projet sélectionné. Lisez l'erreur de l'opération avant de réessayer. Gardez copie de travail et données de récupération pendant l'enquête ; utilisez les [diagnostics](doc:diagnostics) si les contrôles ci-dessous n'expliquent pas l'échec.

## Outils non détectés {#tools-not-detected}

**Symptôme :** les actions Git sont indisponibles ou un outil est introuvable.

- **Vérifier :** exécutez **git --version** et **git lfs version** dans un terminal ; contrôlez mode du projet et chemins des exécutables configurés.
- **Agir :** installez/configurez l'outil manquant et redémarrez CyRevision après un changement de PATH. Activez Syncthing ou WireGuard seulement pour un parcours qui en a besoin.
- **Réussite :** l'outil est détecté et l'espace attendu pour le mode est disponible. Pour un onglet absent, vérifiez aussi [plugins et onglets visibles](doc:project-modes#change-safely).

## Push refusé {#push-rejected}

**Symptôme :** les commits locaux existent mais Push échoue.

- **Vérifier :** l'erreur concerne-t-elle l'authentification, la protection de branche, le suivi distant ou une divergence ? Contrôlez l'[URL du dépôt distant](doc:git-repository#add-a-remote).
- **Agir :** corrigez accès/configuration pour une erreur d'authentification. En cas de divergence, faites Fetch et examinez la branche entrante ; intégrez volontairement et [résolvez les conflits](doc:merge-conflicts) avant de réessayer.
- **Réussite :** la branche voulue est publiée et sa référence distante correspond au résultat attendu. Un Fetch réussi ne publie pas les commits locaux.

```callout
{"type":"warning","title":"Préserver l’historique partagé","body":"N’utilisez pas le push forcé comme réparation générale. Remplacer l’historique distant doit être une décision explicite, coordonnée avec les personnes qui utilisent la branche."}
```

## Échange entre pairs bloqué {#pair-exchange-not-moving}

**Symptôme :** un échange Git/LFS entre pairs ne progresse plus.

- **Vérifier :** l'instance Sync dédiée fonctionne, le pair est connecté et son certificat a le rôle requis pour l'échange. Voir l'[admission des pairs](doc:sync-and-peers#peer-admission).
- **Agir :** rétablissez connectivité de l'instance projet et appartenance autorisée. Pour un import nécessitant l'écriture Git, confirmez ce rôle. Un fichier dans le dossier d'échange exige un inventaire signé autorisé avant import.
- **Réussite :** l'inventaire autorisé est accepté et la révision ou l'objet attendu devient disponible. Les conflits de synchronisation de fichiers suivent une [procédure distincte](doc:sync-conflicts).

## Fichiers LFS partiels {#partial-lfs-files}

**Symptôme :** un transfert laisse des fichiers terminés par **.cyrevision-partial**.

- **Vérifier :** ce sont des fichiers locaux de préparation reprenables ; contrôlez connexion, espace libre puis journal d'échange.
- **Agir :** reprenez l'échange prévu. Il vérifie le préfixe existant puis termine ou recommence la copie sans risque. Ne renommez pas les fichiers partiels dans le stockage des objets LFS.
- **Réussite :** l'objet complet vérifié devient disponible pour l'opération qui en a besoin. Voir l'[historique LFS et la disponibilité du contenu](doc:lfs-time-machine).

## Récupération sûre {#safe-recovery}

Séparez dossier de travail, .git actif, stockage de sauvegarde et archive froide. Avant de remplacer ou supprimer des données, créez un instantané et [testez sa restauration dans un autre dossier vide](doc:backups#restore). La réussite consiste à ouvrir les fichiers récupérés attendus, pas simplement à voir un instantané dans une liste.

## Graphe vide ou incomplet {#graph-empty}

Vérifiez que le dépôt contient des commits, puis examinez périmètre de branches, limites et filtres. Utilisez Fit et relancez une analyse modeste. Un échantillon borné peut omettre des relations ; il ne prouve pas qu'une dépendance n'existe pas. Voir l'[interprétation des graphes](doc:git-graphs#interpret-the-views).

## Aide inaccessible ou recherche sans résultat {#help-unavailable}

Restaurez tout le dossier **Documentation** installé, y compris **DocData**, puis rouvrez **Documentation.html**. Le lecteur ne demande ni serveur ni connexion Internet. S'il s'ouvre mais que la recherche reste vide, effacez les filtres de contenu/langage et essayez le nom d'une tâche. Voir les [commandes du lecteur](doc:navigation#help). La politique de stockage du navigateur peut empêcher la conservation des positions, favoris ou notes.

```image
{"id":"settings","src":"assets/settings.fr.svg","alt":"Vérifier le projet, les outils et les réglages avant de répéter une opération en échec.","controls":"minimal"}
```

[Recueillir des diagnostics utiles](doc:diagnostics#report-a-problem)
