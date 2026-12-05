# Index de documentation optionnel

L'application peut exposer les liens vers son guide IA et son manuel complet.
L'index appartient à `CyMCP::Core`, sans lecteur de documents ni exécutable
auxiliaire, sur Windows, Linux et Android.

Il est **désactivé par défaut**. Aucun document n'est ouvert à la construction du
gateway, lors de la découverte des outils ou à l'affichage de l'index. Les URI et
métadonnées des documents ne sont pas incluses dans le bootstrap. Lorsque l'option
est activée, seul le schéma de recherche annonce la vue `documentation`.

## Configuration C++

```cpp
cymcp::DocumentationLink ai;
ai.id = "ai-guide";
ai.title = "Guide IA de mon application";
ai.uri = "app://documentation/ai";
ai.kind = "ai";
ai.format = "markdown";
ai.mime_type = "text/markdown";
ai.language = "fr";
ai.version = "1.0";

cymcp::DocumentationLink manual;
manual.id = "app-manual";
manual.title = "Documentation complète";
manual.uri = "file:///D:/MyApp/Documentation/Documentation.html#/fr/overview";
manual.kind = "app";
manual.format = "cydoc";
manual.mime_type = "text/html";
manual.language = "fr";

cymcp::ToolGatewayOptions options;
options.documentation = {ai, manual};
cymcp::ToolGateway gateway(registry, options, resources);
```

Adapter les chemins et routes à l'application. Un vecteur `documentation` vide
désactive l'index. Pour Code Mode, renseigner la même option dans
`CodeModeOptions::gateway.documentation` avant de construire le gateway.

Les champs requis sont `id`, `title` et `uri`. `kind` vaut `ai` ou `app`, avec
`app` par défaut. `format` est une étiquette libre, avec `link` par défaut.
`mime_type`, `description`, `language` et `version` sont optionnels. La description
renvoyée est limitée à 240 octets UTF-8 ; sa version complète reste recherchable.

## Consultation à la demande

```json
{"name":"cy_tools_search","arguments":{"view":"documentation"}}
```

Pour ne recevoir que le guide IA :

```json
{"name":"cy_tools_search","arguments":{"view":"documentation","kind":"ai"}}
```

Exemple d'entrée lorsque la ressource textuelle est enregistrée et autorisée :

```json
{
  "id": "ai-guide",
  "title": "Guide IA de mon application",
  "uri": "app://documentation/ai",
  "kind": "ai",
  "format": "markdown",
  "mimeType": "text/markdown",
  "language": "fr",
  "version": "1.0",
  "readable": true
}
```

La réponse contient `documentation`, `total_documents`, `revision` et, si
nécessaire, `nextCursor`. Le total couvre toutes les entrées correspondant aux
filtres. Les entrées sont triées par `id` et paginées selon
`ToolGatewayOptions::page_size`, 20 par défaut.

`query` recherche les métadonnées : identifiant, titre, description complète,
format, langue, version et URI. Elle n'ouvre jamais les documents. Pour continuer,
recopier `view`, `kind` et `query`, puis ajouter `cursor: nextCursor`. Les curseurs
sont propres à la configuration de l'index et à ses filtres ; ils ne sont pas
interchangeables avec ceux des fonctions ou des catégories.

Dans Code Mode :

```js
return tools.search({view: 'documentation', kind: 'ai'}).documentation;
```

## Accès au contenu

`readable: true` signifie que l'URI correspond à une ressource enregistrée dans le
`ResourceRegistry` partagé et que son accès est autorisé pour le contexte courant.
L'agent peut alors appeler :

```json
{"name":"cy_resources_read","arguments":{"uri":"app://documentation/ai"}}
```

Les documents volumineux utilisent les manifestes et morceaux habituels. Le grep
peut rechercher une ressource textuelle enregistrée en précisant son `uri`.
L'application fournit le callback `Resource::read` de son document ; l'index ne
l'enregistre pas et ne l'ouvre pas automatiquement. Ce callback peut fournir une
lecture différée d'un instantané autorisé par l'hôte.

`readable: false` signifie qu'aucune lecture MCP de cette entrée n'est actuellement
disponible. Un lien HTTP(S), `file:` ou propre à un lecteur reste utilisable avec
les capacités du client. L'index ne donne pas à la VM Code Mode un accès implicite
au réseau ou au système de fichiers.

## CyDoc et autres formats

| Format déclaré | Exemple d'URI | Utilisation |
| --- | --- | --- |
| `cydoc` | `file:///D:/MyApp/Documentation/Documentation.html#/fr/overview` | Lecteur CyDoc complet, route et langue conservées |
| `markdown` | `app://documentation/ai` | Guide IA fourni comme ressource textuelle |
| `html` | `https://docs.example/manual/index.html` | Manuel web |
| `pdf` | `https://docs.example/manual.pdf` | Document à ouvrir avec un lecteur adapté |
| `openapi` | `https://docs.example/openapi.json` | Référence d'API JSON/YAML |
| Format personnalisé | `help+custom://manual/start` | Lecteur ou ressource choisi par l'application |

L'index conserve les liens et leur type. Il n'interprète pas les bundles CyDoc,
ne convertit pas les PDF et ne télécharge pas les sites web. Pour une consultation
MCP hors ligne, l'application peut exposer son guide IA ou des pages textuelles
comme ressources, en complément du lien vers son lecteur CyDoc.

## Option Chat Lab

Le [fichier d'exemple complet](../examples/chat-documentation.json) contient :

```json
{
  "app_commands": {
    "attach_to_ai": true,
    "documentation": {
      "enabled": true,
      "entries": [
        {
          "id": "ai-guide",
          "title": "Guide IA",
          "uri": "file:///D:/MyApp/Documentation/DocAI.md",
          "kind": "ai",
          "format": "markdown"
        },
        {
          "id": "app-manual",
          "title": "Manuel complet CyDoc",
          "uri": "file:///D:/MyApp/Documentation/Documentation.html#/fr/overview",
          "kind": "app",
          "format": "cydoc"
        }
      ]
    }
  }
}
```

Remplacer les chemins d'illustration avant utilisation. L'activation sélectionne
le gateway pour rendre l'index accessible, même si `deferred_tools` est faux.
Avec `code_mode: true`, le gateway Code Mode est utilisé. Les cinq ou six outils
restent les mêmes. `attach_to_ai` et `mcp` gardent leur rôle d'exposition des outils.

Omettre `documentation`, fournir `enabled: false`, ou passer un vecteur vide à
`Commands::configure_documentation` désactive cette option. Une configuration
activée nécessite des entrées. Configurer les liens avant de démarrer le serveur
MCP ; une configuration invalide conserve le précédent index fonctionnel.

## Bornes

Au plus 1024 entrées, avec identifiants uniques de 1 à 128 caractères ASCII parmi
lettres, chiffres, `_`, `-`, `.`. Le titre est limité à 256 octets, l'URI à 4096,
le format à 64, le MIME à 256, la langue à 64, la version à 128 et la description
à 16384. Les métadonnées doivent être UTF-8.

L'URI comporte un schéma et ne contient ni espace brut, contrôle ou antislash.
Utiliser des URI `file:///...` pour les chemins locaux et encoder les espaces.
Les liens de script et les contenus `data:` ne sont pas des entrées acceptées.
Les permissions de lecture des documents restent celles de l'hôte.

Le [petit essai avec quatre agents neufs](DocumentationBenchmark-2026-12-05.md)
compare la découverte et l'usage réels du guide IA et de pages générées par CyDoc,
avec les compteurs natifs de tokens et sans documents dans le contexte initial.
