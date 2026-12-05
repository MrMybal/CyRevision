# Débogage et profilage avec CyInsightLib

Le SDK peut instrumenter ses modules et les trois exemples dans une session
[CyInsightLib](https://github.com/MrMybal/CyInsightLib/blob/main/docs/Integration.md)
commune au processus. L'application possède la session ; les bibliothèques
n'ouvrent aucun fichier et ne démarrent aucune session.

## Compiler

`CYMCP_ENABLE_INSIGHT` est désactivé par défaut. Ce mode compile toutes les macros
en opérations vides, sans évaluer leurs arguments, sans téléchargement et sans
dépendance aux en-têtes ou au runtime CyInsightLib.

Dans une invite développeur C++, avec libcurl disponible :

```powershell
cmake --preset insight
cmake --build --preset insight
ctest --preset insight
```

Le preset active les traces dans une compilation `RelWithDebInfo`. L'option est
indépendante de Debug/Release et s'applique à toutes les configurations. CMake
réutilise une cible `CyInsightLib::CyInsightLib` fournie par l'hôte ou un package
`find_package(CyInsightLib 0.1.1 CONFIG)`. Sinon, FetchContent récupère la révision
publiée `bc844721f2c1be0d037cc506be4f7d0d921329a4` de CyInsightLib 0.1.1.

Cette révision est toujours la dernière publiée vérifiée pour la version 0.8.0 du
SDK. Les portées du gateway couvrent aussi la recherche de catégories, l'index
documentaire et l'invocation ; Code Mode trace son exécution et son pont natif.
Les noms sont statiques : les scripts, liens, requêtes et contenus documentaires
ne sont pas ajoutés aux captures.
Le runtime partagé évite les sessions séparées dans les DLL/plugins.

Pour compiler hors ligne avec une copie locale, y compris ses changements non
publiés, utiliser la surcharge standard de FetchContent. Une copie explicitement
fournie est prioritaire sur les packages installés (la cible commune d'un projet
parent conserve sa priorité) et fonctionne même avec `CYMCP_INSIGHT_FETCH=OFF` :

```powershell
cmake --preset insight -DFETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB=D:/deps/CyInsightLib -DCYMCP_INSIGHT_FETCH=OFF
```

Ce chemin peut être enregistré dans un preset personnel de
`CMakeUserPresets.json`, ignoré par Git. Il n'est pas nécessaire de modifier la
révision GitHub figée pour essayer une mise à jour locale. Reconstruire tous les
composants et déployer ensemble les nouveaux exécutables et leur DLL commune.

Pour utiliser exclusivement un package installé, ajouter
`-DCYMCP_INSIGHT_FETCH=OFF -DCMAKE_PREFIX_PATH=D:/deps/cyinsightlib`.
Le package doit avoir été construit avec `BUILD_SHARED_LIBS=ON` et
`CYINSIGHTLIB_ENABLED=ON`, avec le même compilateur, ABI, architecture et runtime
C/C++ que l'application. Un SDK déjà instrumenté doit être recompilé avec
`CYMCP_ENABLE_INSIGHT=OFF` pour supprimer ses traces.

## Capturer les exemples

Les exemples `cymcp_example`, `cymcp_chat` et Chat Lab démarrent une session
uniquement si `CYMCP_TRACE_FILE` contient un chemin UTF-8 non vide. Le dossier
parent doit exister. Sans cette variable, aucune capture n'est ouverte.

```powershell
./tools/build-chat.ps1 -Insight -CyUISource ../CyUI
$env:CYMCP_TRACE_FILE = "$PWD/chat-lab.cytrace"
./out/ChatLab-windows-x64/cymcp_chat_app.exe --language fr
Remove-Item Env:CYMCP_TRACE_FILE
```

Fermer l'application normalement pour finaliser le fichier, puis ouvrir le
`.cytrace` dans CyInsights. La session s'arrête après la destruction des objets
métier et la jonction de leurs workers. Un échec de démarrage de capture est
signalé sur stderr et n'empêche pas l'application de travailler. Une capture
pleine ou interrompue peut perdre des événements ; consulter les statistiques
de perte dans le lecteur.

Le script Windows accepte `-CyInsightSource D:/deps/CyInsightLib` pour la copie
locale. Il déploie une seule `CyInsightLib.dll` et sa notice MIT dans le dossier
portable. Pour une compilation CMake manuelle, le runtime est copié à côté des
exécutables Windows. Sur Linux/macOS, le runtime commun doit rester accessible
au chargeur ; l'installation prévoit les chemins relatifs du dossier `lib`.

## Ce qui est mesuré

- Registre : enregistrement, catalogue, invocation, validation et exécution des workers.
- Ressources : lecture, stockage en flux et recherche de contenu.
- Transports : requêtes HTTP, serveur/client MCP et échanges avec les processus natifs.
- IA : connexion, génération, restauration, reconnexion, projection du contexte,
  stockage des conversations et appels des fournisseurs API, Codex, Claude, CLI et ACP.
- Moteur local et installation de ses dépendances.
- ChatUI : actions de connexion/envoi et rendu du panneau ; frames de Chat Lab.
- Compteurs d'invocations/erreurs et valeurs numériques du moniteur de performance
  lorsque celui-ci est utilisé par l'hôte.

Les portées portent des noms statiques et conservent leur fichier/ligne source.
Les traces SDK n'enregistrent ni paramètres, ni résultats, ni prompts, ni clés,
ni noms d'outils ou erreurs dynamiques. Les logs de trace signalent les échecs
d'invocation avec un message fixe. Les journaux applicatifs existants restent
disponibles pour les diagnostics détaillés.

## Instrumenter votre application et vos bibliothèques

Activer l'option avant `add_subdirectory(CyMCPSDK)` ou installer un SDK construit
avec cette option. Le package installé appelle `find_dependency(CyInsightLib)` ;
l'installation depuis les sources récupérées inclut également le package du
runtime. Pour un runtime fourni par l'hôte, conserver son installation commune.

```cmake
target_link_libraries(my_app PRIVATE CyMCP::SDK CyMCP::Insight)
target_link_libraries(my_library PRIVATE CyMCP::Insight)
```

Inclure `<cymcp/insight.hpp>` et utiliser `CYMCP_INSIGHT_SCOPE("Library/Work")`
ou `CYMCP_INSIGHT_FUNCTION()` dans les `.cpp`. La cible `CyMCP::Insight` transmet
le même mode et le même runtime à tous les composants. Les noms de portées et
de métriques doivent rester statiques ; les arguments des macros doivent être
sans effet de bord. Pour des templates/inline instrumentés, transmettre la cible
en `PUBLIC`/`INTERFACE` et garder un mode identique dans tous les consommateurs.

Dans l'application, une seule session suffit :

```cpp
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#endif

int main() {
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session; // déclarer avant les objets/threads producteurs
    cyi::Config config;
    config.file = "application.cytrace";
    std::string error;
    if (!session.Start(config, error)) {
        // Signaler l'erreur et poursuivre le travail de l'application.
    }
#endif
    CYMCP_INSIGHT_THREAD_NAME("Main");
    {
        CYMCP_INSIGHT_SCOPE("Application/Run");
        // Créer les modules, exécuter le travail, puis joindre les workers ici.
    }
#if CYMCP_INSIGHT_ENABLED
    session.Stop();
#endif
}
```

Pour le direct, appeler `session.Read()` depuis le code de contrôle, en dehors
des portées mesurées. Avec `background_thread=false`, appeler `session.Pump()`.
Sérialiser Start/Stop/destruction et fermer les portées avant Stop. Ne gérer
aucune session depuis `DllMain` ou un destructeur statique de DLL.

Le test `insight` lit une vraie capture et vérifie les portées de l'application,
du registre et d'un worker, les frames, compteurs, logs, métriques et l'absence
de contenu applicatif. Dans le mode désactivé, il vérifie que les arguments
des macros ne sont jamais évalués.
