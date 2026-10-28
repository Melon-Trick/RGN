# Observations réservées figées

96 observations conservées le 28 octobre, issues de
[`initial-pose-contract-20261028`](../../../benchmarks/reports/initial-pose-contract-20261028/README.md).
La [reconstruction contrôlée](../../../benchmarks/reports/historical-reserved-20261028/README.md)
retrouve les mêmes départs/buts et éditions dans le producteur commité du
24 septembre. Aucun export brut original complet n'est disponible ; sa
reproduction intégrale garde des écarts de routes et de provenance explicites.
Les fichiers restent des entrées de test ; aucun nom ou ID de cas ne sélectionne
un comportement de production.

Chaque CSV contient 32 lignes : huit observations pour chacun des deux
providers, avant puis après édition. Colonnes : `ordinal, phase, streamed,
raw_valid, start_x/y/z, goal_x/y/z, anchor_x/y/z, edit_x/y/z`.
`raw_valid` décrit seulement le premier pas conservé, pas une arrivée.
Les valeurs décimales reproduisent les coordonnées binaire32 de la preuve.
Le centre d'édition explicite remplace le nouveau tirage d'un centre de polygone.
Tous les IDs sont uniques ; une phase, un provider, un indicateur ou une
cardinalité invalide refuse l'entrée complète.

Rejeu natif : `rgn.ground-corpus OBJ --reserved-cases CSV walk|links`.
Le parcours reconstruit le provider monolithique et le stream avec les réglages
partagés de la fixture ; il vérifie l'ancre conservée, le premier pas brut,
puis une expérience distincte depuis l'ancre choisie explicitement par l'hôte.
Cette seconde expérience exige réservation, replanification, destination
collective, placement fin et état terminal réussi sous les mêmes budgets.
Les anciens refus bruts restent observables ; une amélioration n'est acceptée
que si le nouveau premier pas respecte ses bornes et son certificat de monde.

`--check-reserved-cases CSV` ne construit aucun monde. Le garde CTest exerce LF,
CRLF, dernière ligne sans newline, champs malformés, IDs, doublons, cardinalité,
édition incohérente et fichier absent. Ses fichiers temporaires appartiennent
au répertoire explicitement fourni par CMake et sont retirés après chaque run.

Corps ponctuel hérité, source stable pendant chaque parcours, contact hôte non
simulé : ce lot ne qualifie ni corps non sphériques, ni action entre providers,
ni mutation d'un plan déjà publié. Les mondes édités sont rebâtis avant navigation.
Les normes indépendantes portent sur le premier pas brut ; les parcours complets
vérifient les commandes valides et l'état terminal Engine, sans second oracle
physique indépendant à chaque pas.
La provenance et les empreintes sont dans `provenance.json` ; ne pas régénérer
silencieusement ces poses lorsqu'un nouveau maillage ou algorithme les refuse.
