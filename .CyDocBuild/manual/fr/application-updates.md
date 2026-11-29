---
id: application-updates
title: Mises à jour avec CyInstaller
description: Mettre à jour installations et portables par GitHub en préservant données et récupération.
section: Bien démarrer
parent: getting-started
order: 45
sourceRevision: 5
---

## Releases uniquement {#releases-only}
CyRevision délègue ses mises à jour au moteur CyInstaller de cette installation ou copie portable. La version 0.1.38 déclare le mode GitHub : **MrMybal/CyRevision**, HTTPS et empreintes SHA-256. Il n’y a pas de signature indépendante de l’éditeur. Les signatures d’échange des projets Git sont une autre fonction et n’authentifient pas les releases de l’application.

## Proposition de mise à jour {#update-prompt}
Aide > Rechercher des mises à jour interroge immédiatement CyInstaller. Les recherches automatiques respectent son intervalle. Choisissez **Ouvrir CyInstaller** pour lire les notes puis télécharger/appliquer dans sa fenêtre. L’ouverture laisse CyRevision actif ; **Plus tard** conserve la version utilisable. Une erreur ne signifie pas « à jour ».

## Paquet par plateforme {#platform-package}
Windows x64 contient V2 native, Classic, CLI, agents et manuel hors ligne. Ubuntu 24.04 Linux x64 utilise Classic et propose `.run`, `.deb` et ZIP portable. Le paquet Debian télécharge son remplacement vérifié depuis GitHub puis demande à APT d’installer le fichier local ; aucun dépôt APT éditeur n’est ajouté. Cette release ne fournit pas de paquets macOS/ARM64.

Utilisez `*-portable.zip` complet pour l’application portable. `*-portable-payload.zip` sert à l’updater et n’est pas une distribution autonome pour l’utilisateur. Conservez `_cyinstall/`, `CyInstallerUpdate` et les runtimes à côté du programme. Une compilation de développement sans métadonnées demande setup/réparation, sans autre updater ; `--disable-update-check` désactive les recherches automatiques en développement.

## Installation sûre {#safe-installation}
Enregistrez le travail avant d’accepter une mise à jour. CyInstaller demande la fermeture normale ; CyRevision suit son parcours de confirmation/enregistrement même avec maintien dans la zone de notification. Les demandes de terminaison Linux passent aussi par ce parcours. Si vous annulez ou qu’une opération empêche la fermeture, gardez l’application ouverte puis réessayez après enregistrement et arrêt du travail actif.

Le moteur attend l’application et son backend avant de remplacer les fichiers. CyRevision enregistre son démarrage et le confirme après initialisation des services et du catalogue. Après plusieurs démarrages non confirmés, CyInstaller peut proposer le retour arrière. Les relances portent `--cy-updated-from` et sont journalisées. Un moteur/reçu absent demande réparation ou restauration d’une archive portable complète.

## Première installation ou migration {#first-installation}
Quittez l’ancien programme et ses services. Sauvegardez données/réglages hors des deux dossiers du programme : `%APPDATA%/CyRevision` et `%LOCALAPPDATA%/CyRevision` sous Windows ; emplacements XDG existants de l’application sous Linux. Gardez vos dépôts personnels à leur place et testez la restauration avant toute suppression.

Une nouvelle installation propose un dossier nommé **CyRevision** sous son parent habituel. Vous pouvez choisir une autre destination avec les permissions nécessaires ; Program Files n’est que le parent par défaut des installations Windows pour toute la machine. Les raccourcis et l’entrée de désinstallation portent le nom du produit. Le paquet Debian garde son emplacement géré par le système de paquets ; utilisez le setup Linux `.run` pour choisir un dossier personnalisé.

Pour le premier passage depuis Inno ou l’ancien updater, utilisez le setup hors ligne de confiance dans le dossier normal du programme lorsqu’il est vide. Si cette destination est occupée, sauvegardez les données et utilisez le désinstalleur vérifié de l’ancien programme en conservant configuration/données avant de lancer le nouveau setup. Une première installation refuse une destination non vide ; n’ajoutez pas de suffixe d’installeur pour contourner ce contrôle. Données/réglages installés gardent leurs emplacements. Après installation, vérifiez projets et préférences avant de supprimer la sauvegarde.

Une installation déjà gérée garde son emplacement enregistré, y compris un ancien dossier `CyRevision-CyInstaller`. Les paquets 0.1.38 corrigés réutilisent les mêmes binaires et la même version applicative : l’updater peut donc annoncer correctement « à jour ». Corriger les valeurs par défaut ne déplace aucun dossier. Pour reprendre le nom normal, sauvegardez configuration/données hors du programme, fermez application et updater, désinstallez avec **conservation de la configuration et des données**, puis installez le setup corrigé dans le dossier vide souhaité en gardant le même périmètre personnel/machine. Vérifiez projets, réglages et mises à jour avant de supprimer la sauvegarde. Ne renommez pas le dossier installé et ne modifiez ni reçu ni registre. Le déplacement des portables reste une opération distincte prise en charge.

Les anciennes copies privées CyInstaller sous Ed25519/racine ne peuvent passer au mode GitHub par mise à jour ordinaire, réparation ou modification du reçu. Sauvegardez les données, désinstallez seulement ce programme en conservant les données, puis installez explicitement à neuf la version GitHub. Les releases publiques jusqu’à 0.1.36 utilisaient l’ancien installeur. Ne contournez pas un refus de confiance en modifiant l’état `_cyinstall`.

## Copies portables et déplacement {#portable-copies}
Extrayez le ZIP portable complet dans un dossier distinct. Configuration, données, cache et journaux utilisent `UserData/config`, `UserData/data`, `UserData/cache` et `UserData/logs` dans cette copie. `profiles` et `.cyrevision` sont également conservés. Native et Classic partagent cette configuration locale. Le cache portable suit la copie déplacée plutôt qu’une ancienne préférence absolue.

Fermez application et updater avant de déplacer **tout** le dossier, dont `UserData` et `_cyinstall`. Ouvrez l’exécutable déplacé ou son `CyInstallerUpdate` local : le reçu relatif garde mises à jour, retour arrière et données dans cette copie. Une autre copie ou installation reste indépendante. Les projets hors du dossier portable conservent leurs chemins externes et doivent rester accessibles.

Un ancien portable non géré utilisait les emplacements normaux par utilisateur. Extrayez le nouveau format séparément puis copiez explicitement les données/réglages nécessaires après sauvegarde ; aucun profil installé partagé n’est déplacé silencieusement dans une copie portable.

[Voir aussi](doc:tray-and-startup)
