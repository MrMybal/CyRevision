# Petit comparatif des catégories — 5 décembre 2026

Sur cet essai, les deux parcours trouvent exactement les bonnes fonctions et
produisent toutes les réponses attendues. La découverte par catégories consomme
en moyenne 0,47 % de tokens totaux supplémentaires : **aucune économie de tokens
n'est démontrée sur ce petit échantillon**. Les variations entre deux agents d'un
même parcours sont beaucoup plus grandes que cet écart moyen.

## Protocole

- Quatre agents Codex neufs : deux en recherche globale, deux guidés par les
  catégories. Chaque agent possède son serveur MCP et sa conversation éphémère.
- Chaque conversation contient une initialisation sans outil, puis deux demandes
  successives dans le même contexte. Aucun historique externe n'est fourni.
- Modèle réel : `gpt-6.1-sol`, configuration native existante. Exécution sous
  Windows le 5 décembre 2026, 13:20:00–13:21:07, heure de Paris.
- Même API synthétique : **240 fonctions dans 12 catégories de 20 fonctions**.
  Les deux catalogues et les cinq définitions SDK exposées sont identiques,
  vérifiés par empreintes SHA-256. Les cinq outils figurent dans les premières
  requêtes natives, sans découverte différée.
- Le témoin utilise des recherches globales sans `category` ni vue `categories`.
  L'autre parcours commence par une liste des catégories, puis combine filtres
  de catégorie et recherche textuelle. Cette liste peut être réutilisée lors de
  la seconde demande. Les stratégies sont imposées ; leur choix autonome n'est
  pas évalué.
- Les fonctions sont découvertes dans les résultats de recherche, puis décrites
  avant d'être appelées. Le grep et le Code Mode ne sont pas utilisés.

Ce comparatif mesure l'usage des catégories, pas le retrait de leur définition
du bootstrap : le témoin dispose du même SDK et respecte une consigne de
recherche globale. Les consignes propres aux parcours diffèrent, comme les
itinéraires de recherche et les résultats du cache natif.

## Demandes et choix des bonnes fonctions

1. Vérifier la connexion de l'imprimante `MX-4` et son transport. Fonction
   attendue : `devices.get_connection({device_id:"MX-4"})`.
2. Retrouver l'étape de livraison du colis `SH-203` et le montant restant de sa
   facture. L'agent doit appeler `shipping.get_progress`, lire l'identifiant
   `INV-83` dans sa réponse, puis appeler `billing.get_balance` avec cet identifiant.

L'oracle est inaccessible aux agents. Les réponses et les appels réels sont
comparés exactement aux valeurs attendues. Les audits confirment que les noms
appelés avaient été reçus dans la recherche et leurs schémas chargés ensuite.

| Indicateur, somme des deux agents du parcours | Recherche globale | Avec catégories |
| --- | ---: | ---: |
| Réponses métier correctes | 4/4 | 4/4 |
| Appels métier exacts, dans l'ordre attendu | 6/6 | 6/6 |
| Fonctions métier inutiles ou erronées appelées | 0 | 0 |
| Schémas de fonctions non pertinentes chargés | 0 | 0 |
| Appels de recherche, toutes vues | 10 | 10 |
| Dont listes des catégories | 0 | 2 |
| Dont recherches de fonctions | 10 | 8 |
| Recherches de fonctions sans résultat | 2 | 0 |
| Descriptions de fonctions chargées | 6 | 6 |
| Appels d'outils au total | 22 | 22 |
| Inférences natives, initialisations comprises | 28 | 28 |

Les catégories évitent ici deux recherches vides. En recherche globale, les deux
agents commencent par plusieurs mots, par exemple `printer connected transport`.
La recherche du SDK traite la chaîne comme une sous-chaîne : cette requête ne
trouve rien, puis `printer` trouve la bonne fonction. Le parcours par catégorie
commence directement avec `category:devices, query:printer`.

Cela ne suffit pas à réduire le nombre total de recherches : les deux listes
initiales des catégories remplacent les deux requêtes vides évitées. Un agent
de chaque parcours effectue aussi des recherches exploratoires plus larges après
avoir déjà reçu un résultat pertinent. Les huit réponses finales restent exactes.

## Tokens réellement consommés

Les compteurs viennent de `rawResponse/completed.usage`, dédupliqués par
`(threadId,responseId)`. Les entrées répétées à chaque inférence et les parties
servies depuis le cache sont incluses. Le raisonnement fait déjà partie des
sorties. Les montants financiers ne sont pas calculés.

**Les quatre agents reçoivent chacun 9 017 tokens d'entrée à leur première
inférence**, sans entrée en cache à cette étape. Ce nombre inclut les instructions
et les outils communs du client natif ; ce n'est pas le coût du SDK seul.

| Parcours et répétition | Après initialisation, total cumulé | Après demande 1, total cumulé | Après demande 2, total cumulé |
| --- | ---: | ---: | ---: |
| Global 1 | 9 032 | 55 398 | 124 371 |
| Global 2 | 9 032 | 78 105 | 156 562 |
| Catégories 1 | 9 032 | 77 621 | 156 482 |
| Catégories 2 | 9 032 | 55 910 | 125 767 |

Les deux premières conversations sont lancées ensemble, puis les deux suivantes,
en inversant l'ordre de lancement des parcours pour la seconde répétition.
Aucun compactage de contexte n'a lieu.

| Moyenne par agent, initialisation et deux demandes comprises | Recherche globale | Avec catégories | Écart |
| --- | ---: | ---: | ---: |
| Tokens totaux, entrées + sorties | 140 466,5 | 141 124,5 | +0,47 % |
| Tokens d'entrée hors cache | 46 347,5 | 46 700,5 | +0,76 % |
| Octets de réponses d'outils reçus par le modèle | 5 769 | 5 962 | +3,35 % |

Le volume correspond à une seule copie des résultats structurés, y compris
recherches, schémas et réponses métier ; il exclut l'encapsulation HTTP/MCP.
Les hits du cache sont observés, sans leur attribuer un effet reproductible.

## Ce que cet essai permet de conclure

Les catégories fonctionnent pour orienter la recherche et restreindre les
fonctions proposées à un domaine. Sur ces demandes claires, la recherche globale
trouve elle aussi les bonnes fonctions. Le coût de la liste des catégories
compense le gain de ciblage : **pas d'amélioration de précision ni d'économie de
tokens démontrée ici**.

Deux agents par parcours ne permettent pas de conclure à une différence stable.
L'essai ne porte pas sur un catalogue de 10 000 fonctions, un besoin ambigu, ou
une longue conversation réutilisant les catégories sur de nombreuses demandes.
Ces cas demanderaient des mesures distinctes ; les résultats présents ne les
préjugent pas.

## Artifacts et reproduction

- [Résultats JSON](../benchmarks/results/2026-12-05-categories-small.json) :
  compteurs, réponses, appels métier et requêtes de recherche.
- [CSV par demande](../benchmarks/results/2026-12-05-categories-small.csv) :
  consommation de chaque demande et cumul après celle-ci.
- Traces brutes locales : `out/categories-small-20261205/`, ignoré par Git.

```powershell
python benchmarks/run_categories.py `
  --fixture out/build-insight-on/cymcp_categories_mcp_fixture.exe `
  --output out/categories-small-NOUVEL-ESSAI `
  --export benchmarks/results/NOUVEL-ESSAI-categories-small
```

La fixture est construite uniquement avec `CYMCP_BUILD_BENCHMARKS=ON`, MCP et
HTTP. Elle n'est ni installée ni incluse dans les releases. Les agents utilisent
l'authentification native existante, sans copie de jetons, sans accès aux autres
serveurs MCP configurés et sans modification des réglages permanents.
