# Découvrir les catégories et les fonctions d'une API

La [vue de documentation optionnelle](DocumentationIndex.md) expose aussi les
liens vers le guide IA et le manuel complet, sans charger leur contenu.

`cy_tools_search` peut renvoyer les catégories de l'API avec leur nombre de
fonctions, puis les fonctions d'une catégorie. Il s'agit de métadonnées : aucune
fonction métier n'est exécutée et aucun schéma complet n'est envoyé à cette étape.
Le gateway conserve ses cinq outils, ou six avec Code Mode.

## Catégories et comptes

```json
{
  "name": "cy_tools_search",
  "arguments": {"view": "categories"}
}
```

Exemple de réponse pour une API comportant trois catégories :

```json
{
  "categories": [
    {"name": "diagnostics", "functions": 12},
    {"name": "inventory", "functions": 35},
    {"name": "pricing", "functions": 8}
  ],
  "total_categories": 3,
  "total_functions": 55,
  "revision": "REVISION_RETOURNEE"
}
```

La catégorie est le préfixe avant le premier point :

| Fonction enregistrée | Catégorie |
| --- | --- |
| `diagnostics.get_logs` | `diagnostics` |
| `inventory.stock.get` | `inventory` |
| `inventory_admin.list` | `inventory_admin` |
| `get_counter` | `general` |
| `.internal` | `general` |
| `general.help` | `general` |

La casse des noms est conservée : `Diagnostics` et `diagnostics` sont deux
catégories distinctes. Les fonctions sans préfixe non vide rejoignent `general`.
Le SDK ne devine pas de catégories sémantiques à partir des descriptions.

## Fonctions d'une catégorie

```json
{
  "name": "cy_tools_search",
  "arguments": {"category": "inventory"}
}
```

La vue par défaut est `tools`. La réponse contient `tools`, avec pour chaque
fonction `name`, `category`, une courte `description` et ses `annotations`.
Le filtre de catégorie est exact : `inventory` n'inclut pas `inventory_admin`.
Une catégorie inconnue produit une liste vide.

Il est possible de combiner catégorie et texte :

```json
{
  "name": "cy_tools_search",
  "arguments": {"category": "inventory", "query": "stock"}
}
```

`query` cherche une sous-chaîne dans les noms et descriptions complets des
fonctions, avec repli des lettres ASCII. Le même critère s'applique dans la vue
`categories` : les comptes et les totaux portent alors sur les fonctions qui
correspondent aux filtres, même si leurs noms de catégories ne contiennent pas le
texte recherché. Sans filtre, les totaux couvrent tout le registre.

## Pagination et mises à jour

Les deux vues utilisent `ToolGatewayOptions::page_size`, 20 éléments par défaut.
Les catégories sont triées par nom, les fonctions par nom complet. Les totaux de
la vue `categories` couvrent toutes les pages du résultat filtré.

Si `nextCursor` est présent, rappeler `cy_tools_search` avec `cursor: nextCursor`
et les mêmes `view`, `category` et `query`. Le curseur est lié à ces options et à
la révision du catalogue. Un ajout, remplacement ou retrait de fonction invalide
les anciens curseurs ; les comptes sont recalculés au prochain appel.

Les catégories et leurs comptes décrivent les fonctions enregistrées. Les
permissions d'exécution de chaque fonction restent celles de son Registry.
Après la recherche, charger le schéma avec `cy_tools_describe`, puis appeler
`cy_tools_call` si l'opération est nécessaire et autorisée.

## Code Mode et C++

Les mêmes options sont disponibles dans la VM embarquée :

```js
const groups = tools.search({view: 'categories'});
const selected = tools.search({category: 'inventory', query: 'stock'});
return {groups, selected};
```

Sans Code Mode, l'application peut utiliser directement son gateway C++ :

```cpp
auto groups = gateway.tools()->invoke(
    "cy_tools_search", {{"view", "categories"}}, context);
```

Cette découverte appartient à `CyMCP::Core`, sans exécutable auxiliaire, sur
Windows, Linux et Android. Un registre exposé directement sans `ToolGateway` ou
`CodeModeGateway` conserve ses propres commandes et schémas.

Le [petit comparatif avec quatre agents neufs](CategoriesBenchmark-2026-12-05.md)
mesure les tokens et les fonctions effectivement trouvées avec ou sans navigation
par catégories, sur deux demandes dans un catalogue de 240 fonctions.
