---
id: git-graphs
title: Réseau de commits et graphes
description: Explorer la topologie et les relations dans un échantillon.
section: Parcours / Git
parent: git-history
order: 15
sourceRevision: 3
previous: git-history
next:
---

Utilisez les graphes Git pour répondre à une question précise : quels commits partagent un ancêtre, ou quels fichiers ont changé ensemble ? L'analyse du dépôt est en lecture seule : ni fetch, ni modification de l'index, ni réécriture de l'historique.

## Analyser {#analyze}

1. Sélectionnez un dépôt Git contenant des commits et ouvrez **Git > Git graphs**.
2. Choisissez les limites de commits/fichiers et l'inclusion des branches. Commencez modestement sur un grand dépôt.
3. Lancez **Analyze repository**, attendez la fin et vérifiez la taille de l'échantillon avant de conclure.

**Résultat attendu :** la vue choisie affiche l'échantillon analysé. Un dépôt sans commit n'a pas de topologie. S'il paraît vide, vérifiez périmètre et filtres, puis utilisez Fit ou relancez l'analyse ; voir le [dépannage des graphes](doc:troubleshooting#graph-empty).

## Interpréter {#interpret-the-views}

- **Commit network :** ascendance parent/enfant et voies de fusion. La géométrie ne mesure ni le temps écoulé ni le travail.
- **File relations :** fichiers modifiés ensemble dans l'échantillon. Une modification commune ne prouve pas une dépendance à l'exécution.
- **Git activity :** comptages dans le périmètre et l'échantillon choisis. Elle ne mesure pas la productivité individuelle.
- **Dépendances Unreal :** relations disponibles dans les métadonnées et prises en charge par l'analyseur. Ce n'est pas un chargement complet dans Unreal Engine.

### Lire un exemple de fusion {#merge-example}

Cette petite illustration utilise des données explicatives indépendantes de votre dépôt. Suivez les connexions du parent vers l'enfant : A → B, A → C, puis B → M et C → M. M est une fusion car il a deux parents. Sélectionnez un nœud pour lire son rôle ; sa position ne représente pas une date.

```graph
{"id":"commit-topology","title":"Exemple : deux branches puis une fusion","controls":"minimal","nodes":[{"id":"A","title":"A · origine commune","description":"A précède B et C. Deux branches partagent ce même ancêtre.","x":0,"y":110,"outputs":[{"id":"children","label":"Descendants","type":"data"}]},{"id":"B","title":"B · travail de fonctionnalité","description":"B descend de A sur la branche de fonctionnalité. Il est un parent de M.","x":320,"y":0,"inputs":[{"id":"parents","label":"Parents","type":"data"}],"outputs":[{"id":"children","label":"Descendants","type":"data"}]},{"id":"C","title":"C · travail sur main","description":"C descend de A sur main. Il est l’autre parent de M.","x":320,"y":230,"inputs":[{"id":"parents","label":"Parents","type":"data"}],"outputs":[{"id":"children","label":"Descendants","type":"data"}]},{"id":"M","title":"M · commit de fusion","description":"M possède deux parents : B et C. Cela décrit l’ascendance, pas un ordre de transfert de fichiers.","x":640,"y":110,"inputs":[{"id":"parents","label":"Parents","type":"data"}]}],"links":[{"from":["A","children"],"to":["B","parents"]},{"from":["A","children"],"to":["C","parents"]},{"from":["B","children"],"to":["M","parents"]},{"from":["C","children"],"to":["M","parents"]}]}
```

Le graphe laisse d'abord la page défiler normalement. Choisissez **Explorer le graphe** pour déplacer, zoomer à la molette ou utiliser les flèches ; +/− règle le zoom et Début cadre l'ensemble. Échap quitte l'exploration. **Vue texte : nœuds et connexions** présente les mêmes relations avec recherche et commandes Afficher. L'agrandissement reste dans cette fenêtre.

## Naviguer {#navigate}

Dans la **vue Git graphs de l'application**, glissez pour déplacer ; la molette défile verticalement, Maj+molette horizontalement et Ctrl+molette zoome là où indiqué. Fit ou double-clic recentre. Sélectionnez un nœud ou une ligne pour examiner les métadonnées du commit. Agrandissez une fenêtre trop étroite. Ces commandes de l'application diffèrent de celles de l'exemple du lecteur ci-dessus.

Le schéma ci-dessous répond à une autre question : comment un travail enregistré devient un commit, puis est éventuellement publié. Stage/Commit/Push sont des actions de travail, distinctes des liens d'ascendance entre commits.

```image
{"id":"git","src":"assets/git.fr.svg","alt":"Fichiers de travail, index, commit local et dépôt distant décrivent la publication, distincte de l’exemple d’ascendance ci-dessus.","controls":"minimal"}
```

[Examiner les vrais commits et fichiers](doc:git-history) · [Pratiquer un commit local](doc:git-workflow#create-a-revision)
