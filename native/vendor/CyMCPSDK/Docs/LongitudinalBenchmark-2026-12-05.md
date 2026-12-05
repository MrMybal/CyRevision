# Tokens : catalogue de 10 000 API et conversation de 40 demandes

Mesures réelles avec **10 000 API décrites**, puis **40 demandes dans la même
conversation**. Les deux modes du SDK terminent à **40/40 réponses et états corrects**.
Le classique chargé intégralement échoue avant la première réponse dans ce client.
Le contexte initial est presque identique entre les deux modes du SDK ; le gain
de Code Mode apparaît dans les résultats filtrés et les relectures de l'historique.

| Condition | Entrée initiale | Cumul après 2 demandes | Cumul après 3 demandes | Cumul après 40 demandes |
| --- | ---: | ---: | ---: | ---: |
| MCP classique, 10 000 API | Usage indisponible : échec initial | Non atteint | Non atteint | Non atteint |
| Notre mode sans Code Mode | 8 954 | 1 140 272 | 1 930 094 | 101 684 927 |
| Notre mode avec Code Mode | 9 050 | 146 444 | 172 282 | 1 951 332 |

L'entrée initiale comprend les instructions communes et les outils du client.
Les cumuls additionnent les **entrées et sorties de toutes les réponses du modèle**,
cache inclus, y compris les compactions. Une demande utilisateur peut nécessiter
plusieurs appels au modèle. Ce n'est pas la taille du dernier contexte.

| Mesure sur la série complète | Sans Code Mode | Avec Code Mode |
| --- | ---: | ---: |
| Réponses utilisateur correctes | 40/40 | 40/40 |
| Appels API métier réels | 140 | 140 |
| Mutations correctes, une par identifiant | 20 | 20 |
| Réponses du modèle, compactions incluses | 483 | 90 |
| Appels d'outils MCP, hors bootstrap de protocole | 439 | 49 |
| Tokens d'entrée | 101 597 470 | 1 934 103 |
| Dont tokens d'entrée cachés | 90 401 920 | 957 568 |
| Tokens d'entrée hors cache | 11 195 550 | 976 535 |
| Tokens de sortie | 87 457 | 17 229 |
| Dont raisonnement, déjà inclus dans la sortie | 57 467 | 3 326 |
| Résumés automatiques du contexte | 3 | 0 |
| Contexte d'entrée au début de la 40e demande | 28 367 | 34 347 |

Dans ce scénario, Code Mode utilise **98,08 % de tokens cumulés en moins**,
soit un facteur 52,11. Les entrées hors cache diminuent de **91,28 %**.
Il a un surcoût initial observé de 96 tokens, puis conserve les grands résultats
d'inventaire dans la VM au lieu de les faire relire au modèle.

Sans Code Mode, l'agent a fait 243 lectures de ressources découpées, 46 recherches,
9 descriptions, 140 appels métier et une recherche grep. Avec Code Mode :
45 exécutions, 3 recherches et une description, pour les mêmes 140 opérations métier.
Aucun autre outil natif ou serveur n'a été utilisé par les agents participants.

![Contexte courant et tokens cumulés](../assets/benchmarks/2026-12-05-tokens.png)

Les marqueurs indiquent les demandes 13, 26 et 39 contenant un résumé automatique.
La baisse du contexte apparaît à la demande suivante ; elle n'efface pas les
tokens déjà consommés. Les trois résumés ont eux-mêmes utilisé 1 340 606 tokens,
déjà comptés dans le total. C'est pourquoi le contexte ponctuel à la demande 40
peut être plus petit sans Code Mode, tout en ayant coûté beaucoup plus de lectures.

[Données JSON, tous les tours](../benchmarks/results/2026-12-05-longitudinal-10000-api.json)
· [Tableau CSV](../benchmarks/results/2026-12-05-longitudinal-10000-api.csv)
· [Courbe vectorielle SVG](../assets/benchmarks/2026-12-05-tokens.svg)

## Cas classique à 10 000 opérations

Les 10 000 noms et descriptions complets sont présents dans la première requête
native tracée, sans chargement différé ni réduction de catalogue. Le client remonte
ensuite `Incomplete response returned, reason: max_output_tokens`, sans usage amont
mesurable. Le test ne fournit donc pas de nombre initial ni de cumul à 40 pour
cette condition ; les zéros de ses instantanés ne sont pas interprétés comme une
consommation nulle. L'erreur exacte ne prouve pas à elle seule une cause universelle
de dépassement de contexte.

Le même chemin classique démarre avec un contrôle à 63 opérations : 11 376 tokens
d'entrée mesurés. Deux tentatives séparées à 10 000 ont échoué avec la même erreur.
Ce constat concerne la configuration de client/fournisseur testée.

L'adaptateur natif simplifie aussi trois schémas métier en retirant des bornes
textuelles/numériques et des contraintes de tableau ; le contrôle indépendant
signale ces différences. Les 9 997 schémas de référence, tous les noms et toutes
les descriptions restent présents. Les contrôles côté Registry conservent leurs
contraintes d'origine. Les deux modes gateway passent le contrôle d'équivalence
des schémas, avec une seule normalisation bénigne : `properties:{}` ajouté à un
objet dont le schéma l'omet.

## Ce qui est comparé

Le serveur contient exactement **10 000 opérations décrites**, dont trois
opérations métier et 9 997 opérations de référence. Les descriptions de référence
font entre 180 et 240 caractères. Le catalogue MCP compact pèse 4 602 837 octets ;
son empreinte est identique dans les trois conditions.

| Condition | Catalogue fourni au modèle au départ |
| --- | --- |
| MCP classique | Les 10 000 noms et descriptions, avec les schémas adaptés par le client natif |
| Notre mode sans Code Mode | Les cinq outils du ToolGateway ; les 10 000 opérations restent recherchables |
| Notre mode avec Code Mode | Le même gateway, plus `cy_tools_execute` et sa description |

Le client de test parcourt **toutes** les pages `tools/list` du vrai serveur MCP.
Il utilise les outils dynamiques du client Codex pour les présenter au modèle,
puis relaie leurs appels au serveur MCP par HTTP loopback. Il transmet une seule
copie structurée du résultat au modèle, en évitant de doubler le texte et
`structuredContent` identiques de l'enveloppe MCP.

Le client Codex 0.170.0 possède son propre mode d'exposition différée. Pour qu'il
ne masque pas le coût du classique, les trois variantes utilisent la même
exposition directe des fonctions (`deferLoading:false` et namespace `functions`
en `direct_only_tool_namespaces`). Les traces des requêtes réellement construites
sont contrôlées : nombre de noms, présence intégrale des descriptions, schémas,
absence de chargement différé et empreintes des payloads. Le Code Mode comparé
est celui du SDK. Les appels effectifs du modèle sont aussi vérifiés pour exclure
l'utilisation d'un autre outil d'exécution ou d'un autre serveur.

## Conversation et tâches

Une seule session éphémère native est créée par condition. On envoie uniquement
le nouveau message à chaque tour ; le client conserve réellement l'historique.
Il n'y a pas de remise à zéro entre les demandes.

Le tour **0** demande une réponse JSON de disponibilité, sans outil métier. Son
entrée mesure le contexte initial déjà chargé. Les **40 demandes métier** suivent
dans la même session, avec des relevés aux paliers 1, 2, 3, 10, 20 et 40. Le cumul
inclut cette précharge initiale et toutes les réponses du modèle qui suivent.

- 20 demandes simples : nouvel inventaire, filtre par catégories/stock, comptage
  et somme des stocks, sans mutation.
- 20 demandes complexes : nouvel inventaire, quatre règles de catégories, seuils,
  calcul des remises en arithmétique entière, tri, sélection de cinq articles et
  sauvegarde finale une seule fois.

Chaque demande a un `request_id` distinct et des données/règles qui changent.
Les 40 snapshots sont distincts. L'agent doit donc relire l'API ; une ancienne
réponse ne remplace pas un nouvel appel. Le minimum attendu est de 140 appels
natifs et de 20 mutations indépendantes par condition complète. L'oracle C++
calcule séparément les réponses et l'état attendu pour chaque identifiant.

Les consignes sont identiques dans les trois conditions. Elles demandent de
faire les agrégations dans `cy_tools_execute` lorsque celui-ci est disponible,
et d'utiliser les opérations ordinaires sinon. Cette campagne compare donc
l'utilisation du mode demandé, et non le choix spontané d'un agent entre modes.

La réussite est contrôlée par la réponse exacte, les lectures réellement faites
pour chaque identifiant, les quatre règles lues dans les cas complexes et l'état
réellement sauvegardé. Les appels à des outils hors API sont détectés dans les
traces, même s'ils ne passent pas par le proxy MCP.

## Mesures de tokens

Les usages viennent des notifications natives `rawResponse/completed`, une par
réponse amont, dédupliquées par identifiant de réponse et recoupées avec les
payloads de réponse tracés. Ce sont des compteurs de tokens rapportés par le
fournisseur, pas une conversion d'octets ou de caractères.

- **Entrée initiale** : premier appel au modèle, outils déjà présentés, avant
  tout retour d'opération métier. Les instructions communes du client sont incluses.
- **Entrée au début d'une demande** : première génération normale de ce tour,
  incluant l'historique conservé. Une précompaction est identifiée séparément.
- **Entrées de la demande** : somme de toutes ses générations, y compris les
  nouveaux retours d'outils et les anciens messages relus aux appels suivants.
- **Sorties** : texte, arguments d'appels et scripts générés par le modèle, ainsi
  que sa réponse finale. Un résultat MCP reçu devient une entrée du modèle au
  prochain appel ; il n'est pas une sortie générée par le modèle.
- **Cache** : sous-ensemble des tokens d'entrée, conservé dans une colonne
  distincte. Il ne faut pas l'ajouter une deuxième fois au total.
- **Cumul** : addition des usages uniques depuis le tour 0, entrée et sortie,
  avec le coût des compactions visibles. La taille du contexte courant est une
  autre mesure : une fenêtre de 50 000 tokens peut être relue plusieurs fois.

Les instantanés `thread/tokenUsage/updated` servent de contrôle secondaire. Ils
peuvent contenir des estimations ou un remplissage synthétique de fenêtre lors
d'un dépassement ; ils ne sont pas additionnés pour fabriquer un usage.
Un compteur absent reste **indisponible**, pas égal à zéro.

## Histoire, cache et compaction

La compaction automatique reste active, de manière identique dans les trois
conditions. Le mode asynchrone de compaction est désactivé afin de conserver les
compactions au premier plan dont le coût est observable. Les requêtes, usages et
installations de résumés sont journalisés, sans redémarrage du fil de conversation.

Le format de réponse structuré varie selon la demande et inclut son identifiant.
Cette variation est commune aux trois conditions et peut limiter la réutilisation
du cache entre demandes. Les formats structurés font partie des réglages qui
affectent le préfixe caché ; un format stable ou des mises à jour de format peuvent
donner d'autres taux de cache. Voir la [documentation du cache de préfixe](https://developers.openai.com/api/docs/guides/prompt-caching).
Le rapport conserve donc à la fois les entrées totales, les entrées cachées et
les entrées hors cache. Aucune estimation de prix n'en est déduite.

Les formats de sortie retirent `uniqueItems`, refusé par le profil strict du
fournisseur. L'unicité reste vérifiée par le Registry sur les mutations et par
l'oracle sur le résultat exact. Les schémas métier d'origine restent inchangés.

## Portée

Cette exécution utilise Codex CLI **0.170.0**, modèle **gpt-6.1-sol**, effort
**xhigh**, fenêtre native rapportée **475 000 tokens**. Le modèle et son effort
sont ceux de la configuration native au lancement, consignés dans les traces ;
aucun changement de modèle n'est imposé par le lanceur.
Cette campagne est distincte du précédent essai à 63 opérations sur des sessions
à une demande. Il s'agit d'une conversation par condition, de données synthétiques
et d'un hôte Windows ; ce n'est pas une moyenne universelle sur tous les modèles.

La campagne principale a duré le 5 décembre 2026 de 03:55:17 à 04:46:23,
heure de Paris (Europe/Paris).
Les pilotes de calibration, les calculs sans IA et le travail de l'orchestrateur
sont exclus des compteurs principaux. Les traces indépendantes recoupent les
573 réponses amont mesurées (570 générations et trois compactions), sans conflit
d'usage ; la génération classique rejetée n'a pas d'usage mesurable.

Le SDK et le serveur tournent réellement. Aucun résultat de modèle n'est simulé.
Les données ne touchent aucun fichier métier ; les mutations sont en mémoire,
sur le seul serveur de test. L'authentification reste celle du client natif ;
aucun jeton n'est copié, affiché ni fourni à l'agent. Les configurations de serveurs
MCP natifs sont désactivées pour le fil, sans modification persistante de l'utilisateur.

## Reproduction

Construire localement la cible `cymcp_agent_mcp_fixture` avec les options
`CYMCP_BUILD_BENCHMARKS`, `CYMCP_BUILD_CODE_MODE`, `CYMCP_BUILD_MCP` et
`CYMCP_BUILD_HTTP` activées. Le fixture n'est pas installé dans le SDK ni livré
dans les releases Chat Lab.

```text
python benchmarks/run_longitudinal.py --fixture CHEMIN/cymcp_agent_mcp_fixture.exe --codex CHEMIN/codex.exe --output out/longitudinal-NOUVEAU --tools 10000 --turns 40 --parallel 3 --turn-timeout 360
python benchmarks/audit_longitudinal_traces.py out/longitudinal-NOUVEAU --output out/longitudinal-NOUVEAU/trace-audit.json
python benchmarks/summarize_longitudinal.py out/longitudinal-NOUVEAU --json out/longitudinal-NOUVEAU/summary.json
```

`--startup-only` mesure seulement la précharge. Le dossier doit être neuf.
Les courbes optionnelles nécessitent Matplotlib et `--plot-prefix CHEMIN` ;
`--plot-deps CHEMIN` permet d'utiliser un dossier de dépendances isolé.
Les vrais appels au modèle consomment son quota. Les payloads bruts restent dans
`out`, les exports partageables conservent les compteurs et les empreintes.
