# Grep intégré aux résultats des commandes

Le filtre fait partie de `CyMCP::Core` : aucun shell, processus, `grep` ou `rg`
externe n'est lancé. Il fonctionne sur Windows, Linux et Android, avec ou sans
Code Mode. Le module optionnel `FileSearch`, destiné aux fichiers d'un dossier
choisi par l'hôte, utilise séparément un exécutable ripgrep.

## Filtrer dès le premier appel

Avec les outils du `ToolGateway` ou du `CodeModeGateway` :

```json
{
  "name": "cy_tools_call",
  "arguments": {
    "name": "app.get_diagnostics",
    "arguments": {},
    "grep": {
      "text": "error",
      "ignore_case": true,
      "limit": 20,
      "context_lines": 1
    }
  }
}
```

La commande s'exécute une fois. Son résultat complet est conservé comme ressource
privée temporaire ; seules les correspondances demandées sont renvoyées à l'agent.
Un résultat de type chaîne est parcouru comme du texte brut. Les autres résultats
sont sérialisés en JSON indenté de deux espaces, puis recherchés ligne par ligne.
Les numéros de ligne désignent cette représentation, à partir de 1. Les retours
à la ligne à l'intérieur d'une chaîne JSON restent échappés dans cette dernière.

Chaque élément de `matches` contient `uri`, `name`, `line`, `text`, `byteOffset`
(première occurrence dans la ligne), `lineByteOffset`, `excerptByteOffset`,
`lineBytes`, `truncated` et `readUri`. Les offsets sont des octets UTF-8. Les lignes
courtes sont renvoyées entièrement. Une longue ligne produit un extrait UTF-8
d'au plus 512 octets près de l'occurrence ; `readUri` permet d'en lire le contenu
depuis son début. `before` et `after` contiennent les lignes de contexte demandées,
elles aussi limitées à 512 octets chacune. Une ligne correspondante apparaît une
fois, même si elle contient plusieurs occurrences ; elle peut également apparaître
dans le contexte d'une correspondance voisine.

`resource.uri` désigne le résultat complet retenu. `complete` indique si le parcours
est terminé. S'il reste des lignes à parcourir, reprendre avec `cy_resources_grep`
en recopiant **toutes les options de recherche**, en ajoutant ce `uri` et
`cursor: nextCursor`. Ne pas rappeler la commande pour obtenir la page suivante.
Une dernière page vide est possible lorsque la limite tombe en fin de contenu.

## Rechercher dans un résultat déjà reçu

```json
{
  "name": "cy_resources_grep",
  "arguments": {
    "uri": "cymcp://result/IDENTIFIANT_RETOURNE",
    "text": "timeout",
    "ignore_case": true,
    "limit": 20,
    "context_lines": 1
  }
}
```

Le `uri` doit être celui de la ressource, et non celui d'un morceau. Sans `uri`,
le grep conserve son comportement antérieur : recherche parmi les ressources
publiques enregistrées, sans explorer les résultats privés ou le système de fichiers.
Les résultats déjà retenus sans filtre restent dans leur format original : du JSON
compact peut donc constituer une seule longue ligne. Pour obtenir des lignes JSON
indentées, fournir `grep` dès `cy_tools_call`.

## Code Mode et C++

```js
const page = await tools.call('app.get_diagnostics', {}, {
  grep: {text: 'error', ignore_case: true, limit: 20, context_lines: 1}
});
return page.matches;
```

Le filtre natif s'applique **avant** le transfert du résultat dans la VM JavaScript.
`resources.grep({uri, text, ignore_case?, limit?, context_lines?, cursor?})` permet
de changer la recherche ou de continuer le parcours du même résultat.

Pour une intégration C++ directe :

```cpp
cymcp::ResourceGrepOptions query;
query.text = "error";
query.ignore_case = true;
query.limit = 20;
query.context_lines = 1;
auto result = resources->grep_result(command_result, query, context);
// Ou query.uri = handle_uri; resources->grep(query, context);
```

## Bornes et permissions

- Recherche littérale, sans expression régulière ni classement sémantique.
  `ignore_case` replie uniquement les lettres ASCII ; les autres caractères sont
  comparés exactement en UTF-8. Motif d'une seule ligne, de 1 à 4096 octets.
- `limit` : 1 à 100 correspondances par page, 50 par défaut. `context_lines` : 0 à 5
  lignes avant et après, 0 par défaut. Le parcours et les buffers sont incrémentaux.
- Le filtre est validé avant d'appeler la commande. Les permissions et schémas de
  l'opération d'origine restent appliqués. La lecture exige la politique
  `resources.read` ; un résultat privé appartient à son `CallContext::principal`.
- Les mêmes TTL et quotas mémoire/disque que les autres résultats retenus
  s'appliquent. Un curseur expire après 60 secondes et ne prolonge pas le TTL du
  résultat. Il est lié au propriétaire, au texte, au URI et aux options exactes.
- Si la rétention ou le grep échoue après l'exécution, `ResultFilterFailed` indique
  que la commande s'est déjà terminée. Aucune réexécution automatique n'a lieu.
  L'application peut adapter `ResourceOptions` à la taille de ses résultats.

Les deux gateways gardent leurs cinq ou six outils de découverte. Les registres
exposés directement, sans gateway, conservent les schémas de leurs commandes.

Le [petit comparatif avec trois agents](GrepBenchmark-2026-12-05.md) mesure les
tokens réels et montre pourquoi le contexte des lignes peut éviter des relectures.
