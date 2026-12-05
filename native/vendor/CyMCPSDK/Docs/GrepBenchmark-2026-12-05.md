# Petit comparatif du grep — 5 décembre 2026

Sur ce petit essai, le grep avec deux lignes de contexte est utile : réponses
correctes, 46,2 % de données d'outils en moins et 2,3 % de tokens totaux en moins.
Le grep sans contexte coûte au contraire 45,0 % de tokens de plus : l'agent doit
relire des ressources pour retrouver les relations entre les lignes.

## Protocole

- Trois conversations natives Codex neuves, une par condition. Chacune comporte
  une initialisation sans outil, puis **deux demandes successives dans le même
  contexte**, sans réinitialisation ni renvoi manuel de l'historique.
- Modèle réellement utilisé : `gpt-6.1-sol`, configuration native existante.
  Exécution le 5 décembre 2026, 12:52:55–12:53:37, heure de Paris.
- Vrai serveur MCP HTTP loopback, vrai `ToolGateway` et vrai grep C++ du SDK.
  Les cinq définitions complètes du gateway sont vérifiées dans la première
  requête native de chaque conversation, sans chargement différé ni Code Mode.
- Même fixture de deux API : 80 lignes de logs (6 021 octets bruts) et 24 services
  JSON (4 663 octets compacts). Les tâches et les données sont identiques.
  Seule la consigne de récupération change : sans grep, contexte 0, contexte 2.
- Demande 1 : retrouver les deux événements `level=ERROR` avec leur identifiant
  de requête, leur code et leur cause. Les identifiants sont sur la ligne
  précédente, les causes sur la suivante. Deux notes INFO mentionnent aussi ERROR.
- Demande 2 : retrouver les identifiants et nœuds des deux services dégradés.
  Dans le JSON indenté, ces champs précèdent la ligne `status`.
- Les valeurs attendues sont conservées dans un oracle inaccessible à l'agent.
  Les réponses finales sont comparées exactement. Chaque API métier est exécutée
  une seule fois par condition ; les compléments proviennent des ressources retenues.

Les mesures de tokens proviennent des `rawResponse/completed.usage`, dédupliqués
par `(threadId,responseId)`. Les entrées incluent leurs répétitions à chaque
inférence et les parties servies depuis le cache. Les tokens de raisonnement
sont déjà compris dans les sorties. Aucun montant financier n'est déduit.

## Tokens réellement consommés

Les totaux cumulés comprennent l'initialisation, les appels d'outils, les réponses
intermédiaires et la réponse finale de chaque demande.

| Condition | Entrée de la première inférence | Après la demande 1, total cumulé | Après la demande 2, total cumulé | Écart final |
| --- | ---: | ---: | ---: | ---: |
| Sans grep | 8 937 | 56 850 | 103 439 | Référence |
| Grep, contexte 0 | 8 939 | 80 110 | 149 945 | +45,0 % |
| Grep, contexte 2 | 8 939 | 56 520 | 101 091 | −2,3 % |

Cette première entrée comprend les instructions et les outils communs du client
natif ; ce n'est pas le coût du SDK seul. Les mêmes cinq outils SDK sont présents
dans chaque condition. Aucun compactage de contexte n'a eu lieu.

| Condition | Entrées cumulées | Dont en cache | Entrées hors cache | Sorties cumulées | Réponses correctes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Sans grep | 103 133 | 60 288 | 42 845 | 306 | 2/2 |
| Grep, contexte 0 | 149 289 | 99 072 | 50 217 | 656 | 2/2 |
| Grep, contexte 2 | 100 765 | 68 096 | 32 669 | 326 | 2/2 |

Avec contexte 2, les entrées hors cache diminuent de 23,7 % sur cet essai.
Les différences de cache contribuent à ce résultat : ce n'est pas une estimation
stable du coût ni une preuve que cette réduction se reproduira sur d'autres tâches.

## Ce que l'agent reçoit réellement

Les octets ci-dessous sont ceux des résultats transmis au modèle, en UTF-8 : une
seule copie structurée lorsqu'elle est disponible, toutes les réponses d'outils
incluses, y compris découverte, schémas et relectures. Ce ne sont ni les octets
HTTP complets ni seulement les résultats des deux commandes métier.

| Condition | Données d'outils reçues | Appels MCP d'outils | Dont relectures de ressources | Inférences natives |
| --- | ---: | ---: | ---: | ---: |
| Sans grep | 12 209 octets | 7 | 0 | 10 |
| Grep, contexte 0 | 20 538 octets | 10 | 3 | 13 |
| Grep, contexte 2 | 6 567 octets | 7 | 0 | 10 |

Le contexte 2 réduit ce volume de 46,2 %. Le nombre d'allers-retours reste
identique à celui du témoin : sur ces petits résultats, le gain de tokens totaux
est donc bien inférieur au gain en octets des réponses.

Sans contexte, l'agent reçoit d'abord peu de données, puis récupère le résultat
complet pour répondre correctement. Pour les logs, il essaie d'abord le lien de
la ligne correspondante avant de lire la ressource entière. Les trois relectures
annulent le bénéfice du filtre initial et ajoutent des inférences.

## Pertinence des extraits

Un second contrôle déterministe effectue les mêmes appels sans modèle, afin
d'isoler le contenu des premiers résultats de l'itinéraire choisi par l'agent.

| Premier résultat métier | Logs | Services JSON | Toutes les valeurs nécessaires présentes ? |
| --- | ---: | ---: | --- |
| Sans filtre | 6 103 octets | 4 663 octets | Oui, pour les deux |
| Contexte 0 | 954 octets | 942 octets | Non, pour les deux |
| Contexte 2 | 2 767 octets | 2 357 octets | Oui, pour les deux |

Ce contrôle de présence des valeurs n'est pas à lui seul une preuve universelle
que les relations entre enregistrements sont conservées. Les réponses exactes des
agents confirment ici leur récupération correcte pour les deux demandes.

Le motif générique `ERROR` retourne quatre lignes, dont deux notes INFO sans
erreur courante. Le motif `level=ERROR` retourne les deux événements attendus.
Le grep est littéral : la précision du motif et le contexte choisi déterminent
son utilité. Il n'effectue pas une sélection sémantique.

## Portée et reproduction

Il s'agit de six réponses métier, une seule conversation par condition, sans
répétition statistique. Le mode de récupération est imposé pour permettre la
comparaison : cet essai ne mesure pas le choix autonome d'utiliser ou non le grep.
Les consignes propres aux conditions et les taux de cache diffèrent. Aucune
nouvelle validation du SDK Android/Linux n'est revendiquée par ce benchmark
exécuté sous Windows ; celles du grep sont décrites dans le compte rendu
d'implémentation.

Le résultat justifie l'usage de `context_lines: 1` ou `2` lorsque la réponse dépend
des lignes voisines. Un filtre sans contexte reste approprié lorsque chaque ligne
contient déjà toutes les informations demandées. Pour des relations JSON plus
complexes, un filtre structuré de l'API ou le Code Mode reste à évaluer séparément.

Les [résultats JSON](../benchmarks/results/2026-12-05-grep-small.json) et le
[CSV par demande](../benchmarks/results/2026-12-05-grep-small.csv) contiennent les
compteurs détaillés et les réponses attendues/obtenues. Les traces brutes restent
dans `out/grep-small-20261205/`, ignoré par Git.

```powershell
python benchmarks/run_grep.py `
  --fixture out/build-insight-on/cymcp_grep_mcp_fixture.exe `
  --output out/grep-small-NOUVEL-ESSAI

python benchmarks/summarize_grep.py `
  --input out/grep-small-NOUVEL-ESSAI/results.json `
  --output benchmarks/results/NOUVEL-ESSAI-grep-small
```

La fixture est compilée seulement avec `CYMCP_BUILD_BENCHMARKS=ON`, MCP et HTTP.
Les trois agents utilisent l'authentification native existante ; aucune connexion
MCP de l'utilisateur n'est activée pour eux, aucun jeton n'est copié dans les
rapports et aucune configuration permanente n'est modifiée.
