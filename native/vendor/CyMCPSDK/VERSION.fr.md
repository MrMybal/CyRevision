# Notes de version de CyMCPSDK

[English](VERSION.md) · [Manuel](Documentation/Documentation.html#/fr/overview)

## 0.8.0 — Code Mode embarqué et découverte ciblée

- Ajouter `CyMCP::CodeMode` en option : QuickJS-NG est lié dans l'application ;
  composer les appels dans une VM neuve sur Windows, Linux et Android sans processus auxiliaire.
- Découvrir les catégories de l'API avec leurs nombres exacts de fonctions et
  parcourir uniquement la catégorie choisie.
- Filtrer les résultats avec le grep littéral natif, son contexte et sa pagination
  sur le résultat conservé, sans réexécuter la commande.
- Publier en option les liens du guide IA et du manuel complet, dont CyDoc et
  d'autres formats, à la demande et sans documentation dans les outils initiaux.
- Utiliser Code Mode via les outils dynamiques Codex ou le MCP natif d'un CLI.
  Conserver les politiques, schémas, annulations et contrôles de propriété d'origine.
- Étendre les traces partagées CyInsightLib 0.1.1 à la découverte, la documentation,
  l'invocation et au pont embarqué, avec des noms statiques sans contenu applicatif.
- Actualiser le manuel hors ligne anglais/français et les exemples d'intégration.
  La release Windows contient uniquement Chat Lab, son manuel, ses configurations
  et les licences. Compiler le SDK depuis les sources ; fournir les agents et modèles séparément.

## 0.7.6 — Traces CyInsightLib partagées

- Instrumenter les modules du SDK et les trois exemples avec un runtime partagé
  CyInsightLib 0.1.1 optionnel, figé sur sa révision publiée sur GitHub.
- Confier la session de capture à l'application. Définir `CYMCP_TRACE_FILE` pour
  enregistrer les portées, workers, compteurs, diagnostics et frames de Chat Lab en `.cytrace`.
- Garder les traces désactivées par défaut, sans runtime de profilage ni dépendance réseau.
  Accepter les sources locales explicites et les paquets partagés installés.
- Exporter la politique commune `CyMCP::Insight` et distribuer le runtime et sa notice MIT
  avec les exemples Windows instrumentés. Actualiser le manuel hors ligne bilingue.

## 0.7.5 — Chat Lab en fenêtre sous Linux

- Ajouter des annonces d’identité MCP locales optionnelles et des sondes bornées modernes/historiques,
  avec profils protégés, réponses JSON/SSE et inventaire des écouteurs Windows.
- Chat Lab et l’exemple HTTP sans interface publient leur nom et leur version pour les hubs locaux.

- Compiler Chat Lab en fenêtre sous Linux avec SDL3 3.4+, en partageant la logique de
  l’exemple Windows, les réglages fournisseurs, les commandes MCP local et le journal.
- Ajouter un script Linux de compilation, tests et paquetage. SDL3 reste indépendant
  du SDK et du module ChatUI réutilisable.

## 0.7.4 — Transport HTTP commun avec libcurl

- Utiliser libcurl pour les clients HTTP(S) Windows, Linux et macOS.
- Exporter la dépendance libcurl pour les consommateurs du SDK installé. L’hôte fournit ses
  fichiers de développement et son backend TLS via `CURL::libcurl`.
- Accepter `CURL_ROOT` ou `CMAKE_PREFIX_PATH` pour les installations personnalisées et
  `-CurlRoot` dans le script de compilation de l’exemple Windows.
- Préserver l’identification du client, les corps de requête binaires et les délais longs
  avec le transport commun. Inclure la licence curl dans les installations du SDK.

## 0.7.3 — ChatUI

- Compiler le module optionnel `CyMCP::ChatUI` avec CyUI `14e1c6f` ou une révision ultérieure pour
  corriger la sélection du texte et le retour à la ligne près de la barre de défilement.
  Recompiler le SDK et l’application hôte avec la même révision de CyUI.
- Chat Lab regroupe ses réglages du serveur dans l’onglet **MCP local**.

## 0.7.2 — Profils d’accès MCP local

- Choisir entre Free, Local contrôlé, Jeton seul et Protégé indépendamment des droits du fournisseur IA.
- Chat Lab sélectionne Free en l’absence de configuration `app_commands`. Les sections existantes
  gardent leurs réglages. Pour passer en Free dans une configuration existante, définir `access_profile` à `free`.
- L’hôte peut exposer MCP et les commandes SDK sur `127.0.0.1` sans jeton. Dans Chat Lab, un `mcp_port`
  fixe permet de réutiliser la même adresse. Voir la [configuration de Chat Lab](Documentation/Documentation.html#/fr/chat-lab).

## 0.7.1 — Intégration hôte

Validation de schémas déléguée explicitement au validateur hôte ; authentification HTTP par callback avec principal opaque et limite de requête explicite ; présentation du texte MCP adaptable sans changer structuredContent. Les politiques et schémas par défaut restent stricts.

## 0.7.0 — En développement

- Ajouter le stockage temporaire privé sur disque, les producteurs progressifs, les quotas
  tenant compte des écritures simultanées, le texte/binaire et le nettoyage automatique.
- Ajouter un moniteur de performance optionnel : opérations SDK, MCP et conversations.
  Les journaux JSONL privés et asynchrones contiennent uniquement des métadonnées.
- Ajouter les abonnements MCP 2026 en HTTP SSE et stdio : les changements et suppressions
  invalident le cache client. Les anciens pairs conservent le fonctionnement par TTL.
- Ajouter les fenêtres de contexte API optionnelles, les échanges d'outils indivisibles et
  le résumé incrémental fourni par l'hôte. Historique complet et sauvegardes sont conservés.
  Les agents CLI gardent leur gestion native du contexte.
- Chat Lab accepte des réglages indépendants de stockage, performance, notifications et contexte.
  Voir le [guide des options d'exécution](Documentation/Documentation.html#/fr/runtime-options).

## 0.6.0

- Ajouter la découverte d'outils à la demande sans retirer aucune commande de l'application.
  Les registres API/Codex de plus de 32 outils l'utilisent par défaut ; le mode complet reste disponible.
- Mettre en cache les descriptions immuables et les lectures MCP avec une durée de validité positive.
  Ajouter les catalogues paginés, le schéma individuel et l'invalidation explicite.
- Ajouter les ressources MCP, les morceaux UTF-8/binaires et les références privées temporaires
  des gros résultats. Les outils d'origine conservent leurs schémas et leur comportement.
- Ajouter le grep natif des ressources et un adaptateur ripgrep optionnel : regex, filtres,
  inclusion explicite des fichiers ignorés, résultats paginés et lecture bornée des fichiers.
- Chat Lab peut activer les outils compacts et un dossier en lecture seule par configuration.
  Voir le [guide d'optimisation et recherche](Documentation/Documentation.html#/fr/optimization).
- La validation reste locale. Le dernier ZIP Chat Lab téléchargeable reste la version 0.5.6.

## 0.5.6

- Corriger les quinze écarts de l’audit de conformité et ajouter leurs tests de régression.
  Les douze suites Windows et les huit suites Linux passent. [Corrections et validations](Docs/Audit-0.5.6.md)
- Ajouter le profil `codex-exec` avec reprise et l’installation privée de NVIDIA CUDART 12.8.90 sur Windows et Linux x64.
- Utiliser la nouvelle saisie native CyUI : hauteur adaptative, formatage, Entrée/Maj+Entrée et brouillons conservés pendant la génération.
- Afficher les conversations via TranscriptSource et ses caches bornés, sans recopier tout le transcript à chaque delta.
- Afficher les cartes de pièces jointes, les aperçus d’images asynchrones et les fichiers texte ; enregistrer leur contenu embarqué vers une destination choisie.
- Relier copie/réponse. L’hôte peut activer modification et suppression avec des callbacks compatibles avec son fournisseur.

## 0.5.5

- Onglets Tchat, Fournisseurs et Journal. Le catalogue se recherche et présente des états explicites ;
  les paramètres ont leur éditeur et restent en mémoire lors d'un changement de fournisseur.
- Correction du démarrage automatique : la démo initiale ne bloque plus la sélection d'une IA
  installée. Une préférence explicite ne provoque pas de repli sur un autre fournisseur.
- Diagnostics horodatés pour la détection, le protocole natif, le compte, les sessions,
  les catalogues, le début de réponse, la fin, les erreurs et l'annulation.
- Le journal se filtre et se copie ; un fichier privé par session est écrit en arrière-plan.
  Les événements excluent le contenu des messages, les clés API et les identifiants natifs de session.
- Le choix du modèle API distant est présenté comme une étape de configuration avec son catalogue.

## 0.5.4

- Défauts pensés pour les agents, sans limites arbitraires : sortie au maximum du modèle,
  tours d'outils illimités, aucun délai de tour (CLI et API) ; `timeout_ms` détecte seulement
  une connexion silencieuse. Les tailles restantes sont des gardes mémoire de 256 Mio.
- Chaque profil publie ses paramètres conventionnels dans `describe()` (`defaults`) ;
  Chat Lab les préremplit en mode manuel avec l'installation détectée.
- Détection : Codex npm lancé par son binaire natif, sondages en parallèle, service local
  installé mais arrêté signalé, `OLLAMA_HOST` et `ANTHROPIC_BASE_URL` normalisés,
  llama.cpp sur le port 8080. Le modèle automatique est réservé aux services locaux.
- Corrections : appel d'outil interrompu complété dans l'historique ; une interface réduite ne
  fait plus échouer un tour ; ACP réinitialisé après toute erreur en cours de tour ; état
  « connecté » exact après un échec de restauration ; repli MCP HTTP vers le protocole legacy ;
  réponse tronquée OpenAI conservée ; secrets MCP/réglages hors de la ligne de commande ;
  message trop long pour la ligne de commande Windows signalé explicitement.
- Chat Lab propose **Se connecter** pour ouvrir le parcours de connexion natif du fournisseur dans une console.

## 0.5.3

- Chat Lab démarre en mode automatique : détection en arrière-plan des CLI natifs,
  installations npm prises en charge, clés API d'environnement et services de modèles locaux démarrés.
- Les connexions disponibles s'ouvrent sans saisir de chemin, d'arguments ni d'identifiant de modèle.
  Les fournisseurs natifs gardent leurs réglages ; les modèles texte API viennent du catalogue réel.
- Les installations, clés, adresses et modèles manquants ont des états de configuration distincts.
  La détection n'envoie aucun message, n'installe rien et ne lit pas les fichiers privés d'identifiants.
- La détection fait partie du SDK IA ; l'hôte peut ajouter ses recettes et emplacements.
  Les paramètres manuels restent disponibles.

## 0.5.2

- L'anglais reste la langue par défaut de l'application. La démonstration Markdown locale
  suit maintenant elle aussi la langue sélectionnée, anglais ou français.
- Chat Lab propose une action **Aide (F1)** qui ouvre le manuel local dans la langue sélectionnée.
- Un manuel CyDoc bilingue accompagne l'application et s'ouvre directement depuis le disque.
- Le README suit la même structure en anglais et en français, avec les modules, la compilation et les licences.

### Problèmes connus

- Le test du cœur compile avec GCC 15.2. Le stockage de conversation reconnaît les alias système
  des dossiers temporaires de macOS. La validation sur une machine macOS reste à effectuer.
  L’exemple graphique utilise Win32/DX11 sous Windows et SDL3 sous Linux.
- La disponibilité d'un fournisseur dépend de la version du CLI/API, du compte et du modèle choisi.
  La présence d'un profil ne garantit pas l'authentification auprès de chaque service.

### Limites actuelles

- Le SDK n'inclut ni modèles, CLI fournisseurs, moteurs d'inférence, runtimes GPU ou pilotes.
- Les dépendances locales gèrent les membres vérifiés d’une archive et le paquet NVIDIA CUDART
  12.8.90 sous Windows/Linux x64. Les autres paquets GPU et la reprise HTTP Range restent à réaliser.
- L'attachement direct des opérations dans Chat Lab est disponible pour Codex et les transports API
  compatibles ; les autres CLI utilisent leurs réglages MCP natifs. Les services ACP fichiers/terminal
  nécessitent des callbacks de l'hôte.
- Les outils et ressources MCP passent par stdio ou HTTP JSON loopback authentifié. Les
  abonnements modernes sont optionnels ; prompts et notifications de progression ne sont pas annoncés.
- Android est validé pour Core et Code Mode embarqué. Les autres modules applicatifs restent
  propres à l'hôte. La compatibilité source C++ évolue ; aucun ABI entre compilateurs n'est garanti.

Signaler les problèmes reproductibles dans le [suivi des problèmes](https://github.com/MrMybal/CyMCPSDK/issues).
Les préversions Windows distribuent uniquement l'exemple Chat Lab. Compiler le SDK depuis les sources.

## Versions précédentes

- **0.5.1 :** commandes bidirectionnelles de Chat Lab par MCP/SDK, correction du streaming HTTP Windows,
  du budget d'affichage de la réflexion et conservation des durées des tours échoués.
- **0.5.0 :** module de tchat CyUI optionnel et exemple Windows Chat Lab.
- **0.4.1 :** réglages natifs de Claude conservés et suppression du contrôle de login bloquant.
- **0.4.0 :** profils fournisseurs extensibles, conversations, pièces jointes, historique privé et reprise exacte.
- **0.3.0 :** socle natif modulaire du SDK.
