# Code Mode embarqué

Le module optionnel `CyMCP::CodeMode` exécute du JavaScript dans le processus de
l'application. QuickJS-NG 0.18.0 est compilé statiquement dans la bibliothèque :
aucun exécutable auxiliaire, service, Node.js ou DLL JavaScript à installer.
Le module dépend seulement de `CyMCP::Core` et utilise le même code sur Windows,
Linux et Android. Les transports et l'interface Chat Lab ont leurs propres
dépendances ; activer Code Mode ne porte pas ces autres modules sur Android.

## Compilation

Ajouter `-DCYMCP_BUILD_CODE_MODE=ON` à la configuration CMake puis lier
`CyMCP::CodeMode` (ou `CyMCP::SDK`). Le moteur est téléchargé depuis son commit
figé `d7215b0ad3fc2c562e8317fd9bca058fd4863804`. Pour compiler sans réseau,
fournir son dossier source via `-DCYMCP_QUICKJS_SOURCE_DIR=/chemin/quickjs`.
Le compilateur C11 est nécessaire en plus de C++20. Sur Windows, utiliser
Visual Studio 2022 récent ; sur Android, utiliser le NDK 26 ou supérieur.

Pour un hôte Android minimal :

```sh
cmake -S . -B out/android \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
  -DCYMCP_BUILD_CODE_MODE=ON \
  -DCYMCP_BUILD_HTTP=OFF -DCYMCP_BUILD_PLATFORM=OFF -DCYMCP_BUILD_MCP=OFF \
  -DCYMCP_BUILD_AI=OFF -DCYMCP_BUILD_LOCAL=OFF -DCYMCP_BUILD_EXAMPLES=OFF
cmake --build out/android
```

Les exécutables de test servent à la validation ; aucun n'est nécessaire dans
l'application qui intègre la bibliothèque. Distribuer la licence MIT QuickJS-NG
installée dans `share/CyMCPSDK/licenses/QuickJS-NG-MIT.txt`.

## Intégration C++

```cpp
#include <cymcp/code_mode.hpp>
// application_tools contient les opérations et la politique décidées par l'hôte.
auto code = std::make_shared<cymcp::CodeModeGateway>(application_tools);
auto exposed_tools = code->tools(); // transmettre à McpServer ou provider.tools
auto resources = code->resources(); // même ResourceRegistry pour le serveur MCP

auto result = code->execute(R"(
  const values = [];
  for (const id of input.ids) {
    const item = await tools.call('get_item', {id});
    if (item.enabled) values.push({id, name: item.name});
  }
  return values;
)", {{"ids", {1, 2, 3}}}, context);
```

Le gateway expose les cinq opérations de découverte/appel/ressources habituelles
et `cy_tools_execute({code, input?})`. `code` est le corps d'une fonction `async`.
Seuls la valeur retournée et le nombre d'appels natifs terminés sont transmis au
client : `{"result": ..., "calls": 3}`. Les résultats intermédiaires restent dans
la VM ; les scripts peuvent les filtrer, agréger, parcourir et chaîner localement.
Un résultat final volumineux devient une ressource privée, découpée et temporaire,
à lire via `cy_resources_read`. Le TTL, les quotas et le propriétaire sont ceux
du `ResourceRegistry` partagé.

API disponible dans le script :

| API | Résultat |
| --- | --- |
| `tools.search('texte')` ou `tools.search({view?, category?, kind?, query?, cursor?})` | Fonctions, catégories ou index de documentation optionnel, métadonnées paginées |
| `tools.describe('nom')` | Description et schémas de l'opération |
| `await tools.call('nom', arguments)` | Résultat JSON complet, validé par le Registry d'origine |
| `await tools.call('nom', arguments, {grep:{text, ignore_case?, limit?, context_lines?}})` | Lignes correspondantes filtrées côté natif avant le transfert dans la VM |
| `resources.read('uri')` ou `resources.read({uri})` | Page de ressource ; suivre les liens du manifeste |
| `resources.grep({text, uri?, ignore_case?, limit?, context_lines?, cursor?})` | Recherche native dans les ressources publiques ou un résultat privé sélectionné |

Le [guide du grep intégré](ResultGrep.md) précise les formats, les limites et la
pagination des résultats filtrés, également disponibles sans Code Mode.
Le [guide de découverte](ToolDiscovery.md) décrit `view: 'categories'`, les
comptes de fonctions et le filtre `category`, disponibles dans les deux gateways.
L'[index de documentation optionnel](DocumentationIndex.md) ajoute la vue
`documentation`, compatible CyDoc et d'autres formats, sans lecture automatique.

Les appels natifs rejetés produisent une exception JavaScript avec `code` et
`message`, interceptable par `try/catch`. Les helpers de métadonnées et ressources
sont synchrones. Aucun répertoire, réseau ou environnement de l'hôte n'est exposé
implicitement. Le script peut utiliser seulement les capacités enregistrées par
l'application ; une opération enregistrée peut elle-même donner accès à un fichier
ou à un service, selon les permissions de l'hôte.

## Chat Lab

Compiler avec `CYMCP_BUILD_CODE_MODE=ON`, puis dans la configuration :

```json
{"app_commands":{"code_mode":true,"attach_to_ai":true,"mcp":true}}
```

`code_mode` sélectionne le gateway pour les outils de l'IA et du serveur MCP,
y compris quand `deferred_tools` est aussi activé. Par défaut, il est désactivé.
L'activer avec un binaire compilé sans le module produit une erreur explicite.

## CLI and API connections

Le moteur embarqué est indépendant du transport utilisé par l'agent. Le SDK doit
être compilé avec `CYMCP_BUILD_CODE_MODE=ON` ; le client appelle `cy_tools_execute`
et l'application exécute son corps JavaScript avec les mêmes politiques hôtes.

| Connexion | Configuration Chat Lab | Passage des outils |
| --- | --- | --- |
| Codex `app-server` | `code_mode:true`, `attach_to_ai:true` | Outils dynamiques fournis par le SDK |
| API avec appels d'outils | `code_mode:true`, `attach_to_ai:true` | Gateway fourni au transport API |
| CLI avec MCP natif | `code_mode:true`, `mcp:true`, `attach_to_ai:false` | Connexion MCP configurée dans le CLI |

Pour un CLI externe, ajouter l'adresse locale `/mcp` de l'application à sa
configuration MCP et les identifiants requis par le profil d'accès choisi.
Les détails de configuration restent ceux du CLI et de sa version. L'attachement
direct n'est pas implémenté par tous les adaptateurs, notamment `codex-exec`,
Claude Code et les agents ACP ; ils utilisent leur configuration MCP native.
Un refus `Unsupported` n'active pas une autre route automatiquement.

Le CLI n'installe aucun runtime JavaScript supplémentaire. Seule la capacité
`cy_tools_execute` du gateway est nécessaire. Le Code Mode interne éventuel du
client est distinct de celui embarqué dans CyMCPSDK.

## Limites d'exécution

Une nouvelle VM est créée par exécution, avec par défaut 64 Mio de mémoire,
256 Kio de pile, 5 secondes de temps actif JavaScript/pont natif, 1 Mio de source,
16 Mio par transfert JSON et 64 appels natifs en attente. L'attente asynchrone des
outils ne consomme pas le budget JavaScript. Le `CallContext` conserve le principal,
l'identifiant de requête, la portée du transport, les notifications et l'annulation.
Le moteur contrôle aussi le temps pendant les chaînes de microtâches et la
sérialisation. La mémoire des résultats des handlers C++ reste sous la responsabilité
de l'hôte ; la limite de VM ne constitue pas un quota global du processus.

Les handlers s'exécutent séquentiellement par défaut sur un worker dédié par exécution. L'hôte
peut choisir `CodeModeOptions::workers > 1` pour des handlers compatibles avec
des appels concurrents, puis utiliser `Promise.all`. Les appels déjà lancés sont
attendus avant de libérer la VM. L'annulation des handlers natifs reste coopérative :
ils doivent vérifier `context.cancellation`. Un handler bloqué sans cette vérification
ne peut pas être interrompu de force dans un processus embarqué.

Un échec ne rejoue et n'annule jamais les actions déjà réalisées. Une exception
non gérée, une promesse sans producteur ou une limite dépassée font échouer
l'exécution. Un nouvel appel crée une nouvelle VM sans état global précédent.
Les appels récursifs à `cy_tools_execute` via `tools.call` sont refusés.

Il s'agit d'une isolation des capacités dans le processus hôte, pas d'une frontière
de sécurité système : une faille native de l'interpréteur affecterait ce processus.
Seul du source est accepté ; aucun bytecode externe, module natif, module `std/os`,
shell, `require`, API Node ou chargeur de module n'est fourni.

## Validation locale

| Cible | Validation |
| --- | --- |
| Windows x64, MSVC 19.40 | SDK complet avec CyInsightLib, Code Mode, MCP et Chat Lab ; consommateur du SDK installé |
| Linux x64, Ubuntu 24.04 sous WSL, GCC 13 | Six suites Core/ressources/documentation/Code Mode ; validation antérieure en Debug avec AddressSanitizer |
| Android ARM64, NDK 27.2, cible API 26 | Six suites Core/ressources/documentation/Code Mode sur Quest 3 sous Android 14 / API 34 |

Les tests couvrent les appels asynchrones, la politique d'accès et les schémas,
les ressources privées, les limites de mémoire/pile/temps, les microtâches,
la sérialisation JavaScript, l'annulation, les deadlines, les VM concurrentes
et l'absence de rejeu après une mutation. L'archive locale Chat Lab contient
un seul exécutable d'application ; le moteur JavaScript y est intégré statiquement.
