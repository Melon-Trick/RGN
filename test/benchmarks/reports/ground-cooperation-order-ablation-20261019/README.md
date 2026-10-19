# Ablation d’une politique coopérative sur le contre-exemple dense

19 octobre 2026. Diagnostic privé sur le noyau livré `d74fbc0f` ; aucun changement
de production, aucun fallback livré. Le [rejeu historique](../ground-historical-cooperation-20261019/README.md)
reste refusé sur ses neuf grands flux et sur son garde individuel à temps égal.

## Trois contrôles de causalité

1. **Identité de liaison.** Le rapporteur relinké sans modification depuis l’archive
   native gelée `c35fe838…` doit reproduire exactement le SHA-256 `8346527e…` du
   rapporteur livré. Ce garde passe avant la substitution ; commandes, flags et
   identités complètes sont conservés. Aucun SDK reconstruit avec d’autres options.
2. **Une seule substitution.** Le build privé remplace uniquement
   `improveStoppingPair`, sous sa signature et son contrat : validation des indices,
   interruption propagée, groupe déjà complet conservé sans essai optionnel.
   Journal des conflits, admission des maintiens, primitives, anciennes propositions,
   rollouts, budgets et normalisation finale restent ceux de `d74fbc0f`.
   La substitution O(1) temps/espace ne choisit aucune scène ou identité d’acteur.
   Elle n’est enregistrée dans aucun catalogue de production. Le contrôle vérifie
   que cette ablation compile et se lie, sans prétendre qualifier une nouvelle
   implémentation publique sur toute la suite.
3. **Rejeu à temps égal.** Même scène de passage inversé à 64 acteurs, 1800 pas,
   observation diagnostique explicite `--observe-stalls`, premier échec conservé,
   verdict `failed` et sortie 1. L’ablation retrouve les 24 événements d’arrivée
   et 26 fins observées du parent `bc783ac5`, et **tous les faits natifs par acteur
   identiques**, hors temps de requête. Le comparateur individuel passe, sans perte,
   et l’audit est sûr. Le noyau coopératif livré faisait 27/27 mais perdait quatre
   anciens arrivants et cinq fins individuelles dans ce même diagnostic.

Le responsable est ainsi isolé à l’étape coopérative dans ce contre-exemple,
sans l’attribuer aux extractions partagées ou au journal. Cela ne détermine pas
encore quelle acceptation de paire introduit chaque perte, et ne prouve pas que
supprimer la coopération soit une correction : les quatre petits refus lents
résolus par cette étape doivent aussi rester protégés. Ni 24/26 ni 27/27 ne sont
des navigations réussies à 64 acteurs. Aucun résultat négatif n’est masqué.

Prochaine action : capturer la première divergence des décisions de paire, puis
revoir le critère de coordination sous un contrat partagé ; conserver le garde
individuel à temps égal, les variations d’ordre et les anciens succès. Aucune
hausse de quota, de watchdog, de tolérance ou exception par fixture.

`qualification.json` est le résultat de l’ablation, pas une certification de
progression du noyau livré. L’archive conserve source substituée, build et logs,
entrées, sorties natives, commandes, identités et comparaison ; chaque membre
est relu et vérifié par SHA-256. Exécutables et objets exclus. Recettes sous
`build/ground-cooperation-order-ablation-20261019`, également conservées dans
l’archive. Aucune nouvelle campagne Windows/C/Java/GUI/performance.
