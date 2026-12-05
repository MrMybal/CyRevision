# Petit comparatif de l'index documentaire — 5 décembre 2026

Les quatre agents neufs trouvent et utilisent le guide IA et les pages du manuel
CyDoc. Avec l'index, les deux agents choisissent spontanément la vue
`documentation` et consomment en moyenne **15,34 % de tokens totaux en moins**
sur l'initialisation et deux demandes. Les documents lus sont identiques ;
l'index raccourcit leur découverte.

La consultation CyDoc porte sur le **véritable manifest généré par CyDoc 0.2.0**,
fourni comme ressource MCP explicite par l'application. L'essai ne teste pas le
rendu du lecteur HTML. Le SDK ne s'est pas vu ajouter un interpréteur CyDoc :
c'est l'hôte de cette fixture qui expose le fichier généré.

## Protocole

- Quatre conversations natives Codex neuves, deux sans index et deux avec index.
  Chaque conversation contient une initialisation sans outil, puis les mêmes
  deux demandes successives dans le même contexte.
- Modèle réel : `gpt-6.1-sol`, configuration native existante. Exécution sous
  Windows le 5 décembre 2026, 13:58:27–13:59:39, heure de Paris.
- Même vrai serveur MCP HTTP loopback et cinq outils du gateway. La seule
  différence de configuration est `ToolGatewayOptions.documentation`, vide ou
  renseigné. La fonction ordinaire `help.documentation` et toutes les ressources
  restent disponibles dans les deux conditions : le témoin n'est pas privé de doc.
- Les consignes et les demandes sont identiques ; aucune stratégie de découverte
  n'est imposée. L'usage réel de l'index et des ressources est audité.
- Les deux premières conversations sont lancées ensemble, puis les deux suivantes,
  avec ordre des conditions inversé à la seconde répétition. Aucun compactage de
  contexte n'a lieu. Les quatre identifiants de conversation sont distincts.
- Aucun shell, fichier de l'hôte, serveur MCP externe, Code Mode ou agent auxiliaire
  n'est utilisé par les agents testés. L'authentification native existante sert à
  l'inférence ; aucun jeton n'est copié dans les résultats.

Le manuel est compilé et validé par le package CyDoc 0.2.0 déjà épinglé dans le
projet. Il comporte deux pages en anglais et leurs traductions françaises.
Le guide IA séparé fait 943 octets ; le manifest CyDoc fait 6 272 octets.
Les versions et empreintes des fichiers générés figurent dans les résultats JSON.
Les fichiers sont immuables pendant l'essai. Le serveur lit leur taille au
démarrage et n'ouvre leur contenu que dans le callback de lecture d'une ressource.

## Demandes et preuve d'utilisation

1. Trouver et lire les deux documents. Renvoyer le profil d'agent déclaré dans le
   guide IA, la durée de conservation des paquets hors ligne indiquée par CyDoc,
   l'URI du guide et l'adresse du lecteur CyDoc.
2. Préparer un plan d'export en lecture seule pour `ASSET-7`, avec le profil du
   guide IA et le préréglage d'archive du manuel CyDoc. Appeler la vraie fonction
   de planification de la fixture ; aucun fichier d'export n'est écrit.

Le profil `cobalt-review` n'est donné que dans le guide IA. La conservation de
37 jours, le format `tar-zstd` et le niveau de compression 7 sont indiqués dans
les pages CyDoc. Ces valeurs ne figurent ni dans les demandes, ni dans les
descriptions et schémas initiaux des outils. La fonction de planification rejette
un préréglage erroné sans révéler les bonnes valeurs dans son erreur.

Les audits corrèlent les callbacks de lecture et les faits effectivement livrés
au modèle, avant l'appel de planification. Les réponses et arguments sont ensuite
comparés exactement à un oracle inaccessible aux agents.

| Indicateur | Sans index | Avec index |
| --- | ---: | ---: |
| Agents ayant lu le guide IA | 2/2 | 2/2 |
| Agents ayant lu les pages CyDoc | 2/2 | 2/2 |
| Réponses finales correctes | 4/4 | 4/4 |
| Plans valides, une seule tentative chacun | 2/2 | 2/2 |
| Lecture de documents pendant l'initialisation | 0 | 0 |
| Consultation de l'index, par agent | 0 | 1 |
| Appel à la fonction d'aide, par agent | 1 | 0 |

Chaque agent lit le guide et le manifest une seule fois : **7 215 octets de
documentation source**. Les deux utilisent ensuite ce contenu déjà présent dans
la conversation pour préparer le plan. Les adresses du guide IA et du lecteur
CyDoc sont correctement retournées. Aucun agent n'ouvre la coquille HTML du
lecteur ; les faits viennent bien des pages compilées présentes dans le manifest.

## Tokens réellement consommés

Les mesures proviennent de `rawResponse/completed.usage`, dédupliqués par
`(threadId,responseId)`. Les entrées répétées à chaque inférence et les entrées
en cache sont incluses. Le raisonnement fait déjà partie des sorties. Les totaux
ne sont pas des tailles de réponses MCP ni des estimations monétaires.

| Première inférence | Sans index | Avec index |
| --- | ---: | ---: |
| Tokens d'entrée, pour chacun des deux agents | 9 047 | 9 102 |
| Entrées en cache à cette étape | 0 | 0 |

Le surcoût observé au départ est de **55 tokens**. Les premières requêtes natives
ont été vérifiées : les cinq définitions SDK sont présentes, sans chargement
différé, et aucune URI documentaire ou valeur propre au guide/manuel n'est
incluse dans ce contexte initial. Les instructions et outils communs du client
natif contribuent à ces nombres ; ce n'est pas le coût du SDK seul.

| Conversation | Après initialisation, total cumulé | Après découverte/lecture, total cumulé | Après planification, total cumulé |
| --- | ---: | ---: | ---: |
| Sans index 1 | 9 062 | 78 612 | 115 951 |
| Sans index 2 | 9 062 | 78 606 | 115 873 |
| Avec index 1 | 9 117 | 49 441 | 98 159 |
| Avec index 2 | 9 117 | 49 432 | 98 104 |

| Moyenne par agent, initialisation et deux demandes comprises | Sans index | Avec index | Écart |
| --- | ---: | ---: | ---: |
| Tokens totaux, entrées + sorties | 115 912 | 98 131,5 | −15,34 % |
| Tokens d'entrée hors cache | 45 819 | 43 548 | −4,96 % |
| Appels d'outils | 8 | 6 | −25 % |
| Inférences natives | 11 | 9 | −18,18 % |
| Octets de réponses d'outils livrés au modèle | 10 974 | 10 008 | −8,80 % |

Les octets livrés au modèle correspondent à une seule copie structurée lorsqu'elle
est disponible, en incluant recherches, schémas, contenus documentaires et réponses
métier. Ils excluent l'encapsulation HTTP/MCP. Le cache varie entre agents ; les
entrées hors cache sont une mesure observée, sans garantie de réduction stable du coût.

## Parcours observés

Sans index, les agents choisissent d'abord les catégories, puis la liste des
fonctions, décrivent `help.documentation` et l'appellent pour obtenir les liens.
Ils lisent ensuite le guide et le manifest. Cette découverte des fonctions leur
fournit aussi le nom de la fonction d'export pour la seconde demande.

Avec l'index, les agents demandent immédiatement `view:documentation`, puis lisent
les deux ressources. Ils cherchent et décrivent la fonction d'export seulement
à la seconde demande. Le témoin utilise donc moins d'appels à cette seconde
étape, ce qui compense une partie du bénéfice initial. Au total, l'index garde
un avantage de deux appels par agent dans les itinéraires réellement choisis.

L'index n'abrège pas la documentation : il fournit une voie directe pour la
trouver. Le gain mesuré dépend du parcours d'aide disponible dans l'application,
de la taille des documents et des requêtes choisies par le modèle.

## Portée et reproduction

Il s'agit de deux agents par condition, de trois fonctions natives et d'un petit
manuel. Les résultats sont indicatifs : ils ne préjugent pas d'une longue session,
d'un très grand manuel, d'un lecteur graphique ou d'autres formats documentaires.
Une recherche plus directe de la fonction d'aide pourrait aussi réduire le coût
du témoin. Aucune conclusion statistique ou financière n'est tirée.

- [Résultats JSON](../benchmarks/results/2026-12-05-documentation-small.json) :
  compteurs, réponses, arguments et preuves de lecture.
- [CSV par demande](../benchmarks/results/2026-12-05-documentation-small.csv) :
  consommation de chaque demande et cumul après celle-ci.
- Traces brutes : `out/documentation-small-20261205/`, ignoré par Git.
- Export CyDoc et provenance : `out/documentation-agent-assets-20261205/`, ignoré par Git.

```powershell
python benchmarks/build_documentation_assets.py `
  --output out/documentation-assets-NOUVEL-ESSAI

python benchmarks/run_documentation.py `
  --fixture out/build-insight-on/cymcp_documentation_mcp_fixture.exe `
  --documents out/documentation-assets-NOUVEL-ESSAI/Documentation `
  --output out/documentation-NOUVEL-ESSAI `
  --export benchmarks/results/NOUVEL-ESSAI-documentation
```

Le compilateur CyDoc installé du projet est nécessaire uniquement pour générer
ces documents de test. La fixture est compilée seulement avec
`CYMCP_BUILD_BENCHMARKS=ON`, MCP et HTTP ; elle n'est pas installée ni distribuée
dans les releases. Aucun runtime de documentation n'est ajouté au SDK.
