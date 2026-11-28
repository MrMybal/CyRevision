---
id: getting-started
title: Bien démarrer
description: Choisir un mode de projet, enregistrer un dossier et comprendre les outils facultatifs.
section: Bien démarrer
order: 0
sourceRevision: 3
previous:
next: navigation
---

CyRevision aide les équipes travaillant sur de grands projets à examiner les révisions, échanger des fichiers et récupérer un état antérieur. Git, synchronisation, sauvegardes et VPN sont indépendants : choisissez les services utiles au projet.

Commencez avec un projet local. Les comptes d'hébergement, les pairs et le VPN ne servent qu'aux tâches de collaboration correspondantes. Pour une première session Git, suivez le tutoriel ci-dessous ; pour travailler sans Git, choisissez Sync ou Backup.

## Créer un dépôt {#create-a-repository}

Utilisez **Ouvrir un dépôt** pour un projet Git existant, **Cloner** pour copier un dépôt distant ou **Créer un dépôt** pour un nouveau projet Git. **Ajouter un dossier** enregistre un dossier pour Sync ou Backup sans initialiser Git. Vérifiez le dossier choisi avant de continuer.

## Modes de projet {#project-modes}

- **Git — garder des révisions locales :** commits, branches et Git LFS ; le dépôt distant est facultatif.
- **Git + Sync — garder des révisions et les partager :** Git local et échange signé Git/LFS entre pairs.
- **Sync — partager les fichiers courants sans Git :** les fichiers courants du dossier choisi.
- **Sync + Versions — partager avec un historique de fichiers :** fichiers courants et versions Syncthing, sans branches Git.
- **Backup — garder des instantanés restaurables :** instantanés dédupliqués sans synchronisation continue.

[Comparer les modes et changer sans risque](doc:project-modes). La synchronisation peut propager des changements indésirables ; gardez une sauvegarde indépendante et testez la restauration.

```image
{"id":"modes","src":"assets/modes.fr.svg","alt":"Git, Sync, Backup et VPN sont des services indépendants choisis pour le projet.","controls":"minimal"}
```

## Prérequis {#requirements}

Installez Git et Git LFS pour les parcours Git. Syncthing sert uniquement à Sync ; WireGuard uniquement au VPN. Sélectionner un projet n'autorise pas à lui seul le démarrage des services facultatifs : vérifiez ses réglages explicites de démarrage automatique dans [Modes de projet](doc:project-modes#change-safely).

## V2 native et Classic {#native-v2-and-classic}

V2 est l'interface CyUI native sous Windows. Classic reste accessible dans **View > Classic interface** et constitue l'interface multiplateforme. Les deux utilisent les mêmes services projet et le même manuel local. L'anglais est la langue par défaut ; choisissez le français dans **Edit > Language** ou, indépendamment, dans le sélecteur du lecteur.

## Première session {#first-session}

**Objectif :** enregistrer un projet et examiner son état avant de modifier des fichiers. **Prérequis :** un dossier de projet existant ; Git et Git LFS pour le parcours Git.

```steps
{"items":[{"title":"Ouvrir le bon dossier","body":"Ouvrez un dépôt existant, clonez-en un, créez-en un ou ajoutez un dossier selon votre besoin.","result":"Le projet apparaît dans la barre latérale et son nom figure dans l’en-tête.","troubleshooting":"Si le dossier n’est pas un dépôt Git, ajoutez-le pour travailler sur les fichiers seuls ou créez volontairement un dépôt. Voir la [détection des outils](doc:troubleshooting#tools-not-detected)."},{"title":"Choisir son mode","body":"Dans Overview > Project, choisissez le mode adapté à votre objectif. Vérifiez les services et leur démarrage automatique.","result":"Les espaces disponibles correspondent au mode. Les services facultatifs suivent uniquement les réglages choisis.","troubleshooting":"Si une vue manque, vérifiez [mode, plugins et onglets visibles](doc:project-modes#change-safely)."},{"title":"Examiner avant de modifier","body":"Vérifiez projet et branche dans l’en-tête. Pour Git, ouvrez Changes et sélectionnez un fichier pour examiner sa différence.","result":"Vous savez quels fichiers ont des modifications locales et quel projet sera concerné par une action.","troubleshooting":"La liste Changes peut être vide dans un dépôt inchangé. Actualisez et vérifiez les filtres avant de conclure à des fichiers manquants."},{"title":"Poursuivre avec une tâche","body":"Suivez le [premier commit local](doc:git-workflow#create-a-revision), l’[échange entre pairs](doc:sync-and-peers) ou la [sauvegarde et restauration](doc:backups).","result":"La prochaine tâche est claire. Un commit local ne publie rien ; la sauvegarde reste distincte de la synchronisation."}]}
```

## Visite de l’interface {#interface-tour}

Les captures utilisent un projet de démonstration en anglais et peuvent montrer un autre thème ou une version antérieure de l'interface. Choisissez une vignette pour comparer espace de travail, historique et différences de fichiers ; les légendes suivent la langue du manuel.

```image
{"id":"workspace-v2","src":"assets/workspace-v2.png","alt":"Espace de démonstration avec projets à gauche, changements au centre et aperçu du fichier à droite.","controls":"minimal"}
```

```gallery
{"id":"interface-tour","title":"Repères dans l’interface","controls":"minimal","items":[{"type":"image","src":"assets/workspace-v2.png","alt":"Projets, changements et aperçu de fichier","title":"Préparer les changements","description":"La liste des projets reste à gauche ; les outils du projet actif sont au centre."},{"type":"image","src":"assets/history-v2.png","alt":"Révisions, fichiers du commit et comparaison","title":"Explorer l’historique","description":"Choisissez une révision, puis un fichier, pour examiner sa différence."},{"type":"image","src":"assets/split-diff-v2.png","alt":"Comparaison de deux versions côte à côte","title":"Comparer deux versions","description":"Les deux panneaux suivent le même fichier dans les révisions choisies."}]}
```

## Choisir la prochaine tâche {#choose-your-next-task}

- [Repérer projets, onglets et aide contextuelle](doc:navigation).
- [Examiner et enregistrer des modifications locales](doc:git-workflow).
- [Partager avec des pairs autorisés](doc:sync-and-peers).
- [Créer un instantané et tester sa restauration](doc:backups).
- [Diagnostiquer une opération en échec](doc:troubleshooting).
- [Développer une extension avec l’API publique](doc:plugin-api).
