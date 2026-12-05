# Agents neufs : mesures MCP du 5 décembre 2026

Les 16 essais de la campagne ont réussi : réponse exacte, état final exact,
aucun outil extérieur au serveur de test et aucun échec MCP. Chaque essai
utilise un contexte Codex CLI neuf. Code Mode réduit les données MCP de 97,15 %
sur la tâche simple et de 92,37 % sur la tâche complexe, face à l'API directe.
Sur ce jeu, l'API directe reste la plus rapide et utilise le moins de tokens
d'entrée au total. La réduction des données MCP ne garantit donc pas une
réduction des tokens ou du temps d'agent.

Les [mesures JSON](../benchmarks/results/2026-12-05-fresh-agents.json) contiennent
les 16 résultats individuels, les compteurs natifs de tokens, les minimums et
maximums, les empreintes des sessions et des sources, ainsi que l'ordre des essais.
Les traces brutes restent localement dans `out/agent-benchmark-20261205/`.

## Protocole

- Windows x64, Codex CLI 0.170.0, modèle par défaut observé `gpt-6.2-sol`, effort
  de raisonnement par défaut `none`. Aucun modèle imposé par le lanceur.
- 4 conditions × 2 tâches × 2 répétitions = 16 sessions éphémères, 16 identifiants
  distincts vérifiés. Aucune reprise de session ni transmission de cette conversation.
- Le client utilise l'authentification Codex existante, avec `--ignore-user-config`
  et un dossier de travail vide pour chaque essai. Aucun jeton d'authentification
  n'est lu, copié ou fourni au modèle par le lanceur.
- Shell, web, plugins, recherche de skills et délégation désactivés dans les
  participants. Les appels observés proviennent exclusivement du serveur `cybench`.
- Ordre mélangé avec une graine fixe ; au maximum trois agents simultanés.
- Vrai serveur MCP HTTP sur loopback, vrai Registry et vrais ToolGateway/CodeModeGateway.
  Aucun mock de modèle et aucune réponse attendue dans les outils exposés.
- 63 opérations enregistrées : trois opérations métier et 60 opérations de
  référence distinctes, sans relation avec les tâches. Inventaire de 240 articles,
  avec 512 octets de description par article et quatre catégories tarifaires.
  Les données sont identiques dans les 16 essais, vérifiées par empreinte SHA-256.
- Les données sont entièrement synthétiques et l'unique mutation reste en mémoire
  dans le processus de test. Chaque session a son propre serveur et son propre état.
- Le fixture calcule l'oracle depuis les données C++ typées, indépendamment des
  handlers JSON et du moteur JavaScript. Un second calcul Python a confirmé les deux réponses.

Conditions :

| Condition | Capacités et consigne |
| --- | --- |
| API directe (`direct`) | Les 63 opérations sont exposées directement par MCP |
| Gateway (`gateway`) | Cinq outils : search, describe, call, resource read et resource grep |
| Code Mode proposé (`code`) | Même gateway, plus `cy_tools_execute` ; choix laissé à l'agent |
| Code Mode demandé (`code_required`) | Même serveur que `code`, avec consigne supplémentaire de filtrer et agréger dans la VM |

Les trois premières conditions ont exactement le même prompt pour une tâche
donnée. La quatrième est une mesure guidée distincte ; elle n'est pas assimilée
à une découverte spontanée. Les agents n'ont reçu ni exemple de solution ni oracle.

## Tâches et vérification

**Simple** : récupérer l'inventaire, compter les articles actifs avec du stock,
et additionner leurs stocks, sans mutation. Réponse attendue :

```json
{"enabled_in_stock_count":168,"total_stock":4006}
```

**Complexe** : récupérer l'inventaire et les règles de quatre catégories, appliquer
les seuils de stock et les remises en arithmétique entière, trier par prix remisé
puis identifiant, sélectionner cinq articles et sauvegarder une seule fois.
Réponse attendue et état réellement sauvegardé :

```json
{"item_ids":["sku-0019","sku-0079","sku-0139","sku-0199","sku-0038"],"total_cents":3765}
```

La réussite exige aussi une sortie normale du client/serveur, aucun timeout,
aucun outil hors serveur, zéro tentative de mutation pour le cas simple et une
seule tentative de mutation correcte pour le cas complexe. Les 16 essais satisfont
ces critères. Les huit cas complexes ont sauvegardé la sélection exacte une seule fois.

## Résultats

Moyennes de deux essais par ligne. Les tokens d'entrée comprennent le cache ;
les tokens de cache en sont une partie, à ne pas additionner à l'entrée.
Les tokens de sortie sont les compteurs natifs ; les tokens de raisonnement
rapportés sont nuls dans les 16 essais.

| Tâche | Condition | Réussite | Tokens entrée | Dont cache | Tokens sortie | JSON MCP reçu + envoyé, octets | Appels outils MCP | Temps agent, s |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Simple | Directe | 2/2 | 50 690 | 31 744 | 167 | 341 330 | 1 | 8,30 |
| Simple | Gateway | 2/2 | 120 366 | 104 896 | 487 | 388 514 | 9,5 | 20,41 |
| Simple | Code Mode proposé | 2/2 | 69 025,5 | 54 528 | 214,5 | 9 714,5 | 3 | 11,70 |
| Simple | Code Mode demandé | 2/2 | 69 226,5 | 46 656 | 221,5 | 9 759,5 | 3 | 11,45 |
| Complexe | Directe | 2/2 | 70 518 | 50 816 | 411,5 | 348 166 | 6 | 18,23 |
| Complexe | Gateway | 2/2 | 142 576,5 | 125 760 | 815 | 368 494,5 | 18 | 28,46 |
| Complexe | Code Mode proposé | 2/2 | 105 703,5 | 89 088 | 574 | 26 574,5 | 8 | 20,04 |
| Complexe | Code Mode demandé | 2/2 | 98 695,5 | 73 600 | 565 | 25 146 | 7,5 | 19,35 |

Le nombre d'appels inclut la découverte et les descriptions réalisées via des
outils, mais exclut les méthodes de protocole telles que `initialize` et
`tools/list`. Ces méthodes restent incluses dans les volumes JSON ci-dessus.
Les compteurs de protocole complets figurent dans les résultats individuels.

## Lecture des mesures

Face au gateway classique, Code Mode proposé utilise 42,65 % de tokens d'entrée
en moins dans le cas simple et 25,86 % de moins dans le cas complexe. Il évite
de faire passer tout l'inventaire par les ressources découpées et le contexte du modèle.

Face à l'API directe, Code Mode proposé transmet beaucoup moins de JSON MCP,
mais utilise 36,17 % de tokens d'entrée en plus dans le cas simple et 49,90 %
de plus dans le cas complexe. Les tours supplémentaires conservent le contexte
commun du client, et les agents demandent plusieurs descriptions avant le script.
L'API directe traite ces deux tâches avec peu de tours d'IA, malgré sa réponse volumineuse.

Les agents avec Code Mode proposé l'ont choisi spontanément dans les quatre
essais de la campagne. Un pilote séparé avait choisi le chemin classique sur
le même serveur : le choix du moteur ne peut pas être considéré comme garanti.
La consigne explicite n'a pas supprimé tous les appels redondants : les cas
complexes guidés ont fait huit appels natifs en moyenne, contre six nécessaires
en direct. Les cas complexes spontanés en ont fait 9,5 en moyenne.

Le gateway réduit le bootstrap : environ 7,5 ko au lieu de 25,2 ko dans le cas
simple. Pour ce besoin qui exige de lire tout l'inventaire, ses pages et ses
enveloppes coûtent ensuite davantage que le retour direct complet. Son intérêt
de découverte ne doit pas être confondu avec une réduction systématique des données métier.

## Portée et limites

- Les octets mesurent exactement les JSON MCP compacts canoniques UTF-8 après
  parsing, requêtes plus réponses. Le compteur inclut `content.text` et
  `structuredContent`, même lorsqu'ils portent la même donnée. La décomposition
  bootstrap/métier est fournie séparément dans le JSON.
- Ce ne sont pas les octets TCP : en-têtes HTTP, éventuelle compression, annonces
  de découverte et trafic entre Codex et le fournisseur du modèle sont exclus.
- Les tokens sont ceux de `turn.completed.usage`, cumulés sur les tours du client.
  Ils comprennent ses instructions communes et les relectures de contexte. Ils
  ne sont pas estimés à partir des octets MCP et ne mesurent pas uniquement l'API.
- Une session neuve n'implique pas un cache fournisseur vide. Le cache partagé
  était partiellement préchauffé et varie entre essais. Les compteurs de cache
  et les tokens d'entrée hors cache sont conservés ; aucune estimation de prix
  n'est déduite de ces mesures.
- Deux répétitions par cas, un modèle, un hôte et un jeu synthétique constituent
  une mesure exploratoire. Les latences incluent réseau, fournisseur et concurrence ;
  elles ne constituent pas une mesure de vitesse native du SDK.
- Les tâches sollicitent discovery/search/describe, appels métier, ressources
  découpées et Code Mode. Elles ne constituent pas un essai d'agent du grep de
  documentation ou du grep de fichiers, ni un audit de sécurité complet.
- Ces essais d'agents ont tourné sous Windows. Les tests natifs Windows/Linux/Android
  précédents du module restent un contrôle distinct.

## Pilotes et autorisations

Un pilote initial a échoué avant les appels métier : le client Codex exigeait
une approbation MCP et son mode non interactif ne pouvait pas la demander.
Le lanceur configure désormais `mcp_servers.cybench.default_tools_approval_mode="approve"`
uniquement pour le serveur synthétique de cette invocation, conformément à la
[documentation MCP du client](https://learn.chatgpt.com/docs/extend/mcp?surface=cli).
Le sandbox de fichiers reste en lecture seule et aucune configuration utilisateur
persistante n'est modifiée. Le pilote corrigé a réussi. Les deux pilotes sont
conservés sous `out/agent-benchmark-pilot*-20261205/` et exclus des 16 mesures.

## Reproduction

Construire localement le SDK avec `CYMCP_BUILD_BENCHMARKS=ON`,
`CYMCP_BUILD_CODE_MODE=ON`, `CYMCP_BUILD_MCP=ON` et `CYMCP_BUILD_HTTP=ON`,
puis compiler la cible `cymcp_agent_mcp_fixture`. Les dépendances normales du SDK
s'appliquent. Le fixture n'est ni installé ni distribué dans les releases.

Avec un client Codex CLI authentifié et son exécutable natif :

```text
python benchmarks/run_agents.py --fixture CHEMIN/cymcp_agent_mcp_fixture.exe --codex CHEMIN/codex.exe --output out/agent-benchmark-NOUVEAU --repeats 2 --parallel 3 --timeout 240
python benchmarks/summarize_agents.py out/agent-benchmark-NOUVEAU --json out/agent-benchmark-NOUVEAU/summary.json
```

Chaque lancement implique de vrais appels au modèle et consomme son quota.
Le dossier de campagne doit être neuf. `run_agents.py` conserve les résultats
individuels et les événements ; `summarize_agents.py` vérifie les identités de
compteurs, l'unicité des sessions et celle du jeu de données avant l'export.
Les empreintes remplacent les identifiants de sessions dans l'export partageable.
