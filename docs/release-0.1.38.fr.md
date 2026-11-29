# CyRevision 0.1.38 Alpha

Les paquets corrigés conservent les binaires applicatifs 0.1.38 validés. Les nouvelles destinations se terminent par **CyRevision**, le choix d’un dossier personnalisé reste disponible, et raccourcis/désinstallation portent le nom du produit. Les installations existantes gardent leur emplacement enregistré ; un changement nécessite sauvegarde et désinstallation/réinstallation contrôlée avec configuration/données conservées. Ce nouveau paquetage de même version ne déplace pas automatiquement l’application et n’est pas une nouvelle mise à jour applicative.

Cette release fournit Windows x64 et Ubuntu 24.04 Linux x64, compilés depuis les sources courantes.

- Remplacer l’ancien parcours de mise à jour par le moteur officiel CyInstaller 0.1.0, épinglé par SHA-256.
- Déclarer la vérification GitHub : dépôt configuré, HTTPS et empreintes des fichiers, sans signature indépendante de l’éditeur.
- Fournir setups hors ligne et web, archives portables autonomes complètes et payloads de mise à jour portables sous Windows et Linux, ainsi qu’un paquet Debian géré. Aucun dépôt APT éditeur n’est configuré.
- Garder les emplacements installés des données/réglages et l’identité `mrmybal.cyrevision`. Les portables utilisent `UserData`, leur propre updater et des reçus relatifs après déplacement.
- Déléguer recherche, téléchargement, remplacement, relance, confirmation du démarrage et retour arrière au moteur local. La fermeture normale conserve le parcours de confirmation/enregistrement de l’application.
- Inclure CyUI 1.3.0, CyMCPSDK 0.7.5, l’ordre de sauvegarde corrigé et le manuel bilingue CyDoc 0.2.0 avec parcours et dépannage clarifié.

## Migration et limites

Utilisez le setup hors ligne de confiance pour le premier passage depuis Inno/l’ancien updater, ou extrayez le portable complet séparément et copiez explicitement les données nécessaires. Une ancienne installation CyInstaller signée refuse le passage GitHub par mise à jour ordinaire. Sauvegardez ses données, retirez seulement ce programme en conservant les données puis installez à neuf ; ne modifiez pas son reçu de confiance.

V2 native exige Windows et Direct3D 11. Linux cible Ubuntu 24.04 x64 avec Classic ; cette release ne fournit pas d’autres distributions, ARM64 ou paquets macOS. Les parcours Git restent Bêta ; V2, Sync, Backup et plugins restent Alpha. Les paquets Windows n’ont pas de signature Authenticode. Gardez des sauvegardes indépendantes et testez la récupération.

Les anciens documents SHA-256 sont conservés dans l’[archive des documents de confiance](https://github.com/MrMybal/CyRevision/releases/download/v0.1.38/CyRevision-0.1.38-legacy-trust-documents.zip). Les tags et l’historique des sources restent disponibles.

[Téléchargements](https://github.com/MrMybal/CyRevision/releases/tag/v0.1.38) · [English](https://github.com/MrMybal/CyRevision/blob/main/docs/release-0.1.38.md) · [Guide de mise à jour et migration](https://github.com/MrMybal/CyRevision/blob/main/docs/cyinstaller-integration.md)
