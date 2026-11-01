# Un arrêt reste certifiable avant le refus de contact

1er novembre 2026, ARCH-001/KIN-001 ; parent `c1a234df2`.

Sur les deux OS, des continuations physiques complètes sont certifiées au pas389
du parcours masse3/sans amortissement, avant son refus au pas390. Cela justifie
de conserver une continuation d'arrêt avant d'admettre un nouveau suivi, plutôt
que chercher seulement une commande après le refus. Aucun raccord de cette
orchestration ni succès supplémentaire de la matrice n'est livré par ce diagnostic.

| Source réelle, sur chaque OS | Constante : échantillons certifiés | Rampe | Profil raccordé à v/a |
| --- | ---: | ---: | ---: |
| 200 | 46 | 47 | 46 |
| 300 | 39 | 43 | 47 |
| 350 | 31 | 38 | 46 |
| 375 | 30 | 37 | 46 |
| 380 | 2 | 38 | 46 |
| 385 | 2 | 38 | 46 |
| 389 | 0 | 2 | 37 |
| 390 | 0 | 0 | 0 |

Chaque évaluation rejoue la vraie branche fermée avec les8+64 pas existants,
les dérivées natives réelles, le support balayé et la règle `GroundRestRule`.
La recherche native existante reste bornée à un sweep. L'objectif diagnostique
est la somme des carrés de la vitesse et de l'accélération finales, uniquement
pour ces sondes ; il n'est pas un réglage moteur livré. Les comptes ci-dessus
incluent la réévaluation finale ; ce ne sont pas des commandes toutes distinctes.
Une sélection finie sans certificat ne prouve pas l'infaisabilité globale.

Les24 relevés sont exactement identiques entre Windows et Linux. Les391 lignes
du parcours original sont inchangées hors crédits supplémentaires réellement
dépensés : les sondes ne publient aucune commande et ne déplacent pas le World.
Les deux autres masses terminent toujours ; le groupe reste en échec2/3 par OS,
sans assertion désactivée. Plafonds2048/jambe et81 920 000 crédits inchangés.

L'idée d'admissibilité avec possibilité d'arrêt est décrite dans le
[DWA original](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).
La [présentation MPC du MIT](https://underactuated.mit.edu/trajopt.html) distingue
la faisabilité récursive de la simple optimisation à horizon fini. Nous en
déduisons ici une direction d'architecture, pas une preuve pour les contacts
Jolt : candidat composé et suffixe possédé, revalidation de la vraie source,
un seul propriétaire d'application, refus sans retry/grant implicite. Un état
de repos observé ne garantit pas sa résistance à toute perturbation future.

La première compilation de sonde échoue sur six promotions float/double ;
les deux échecs sont retenus, puis les mêmes builds réutilisés après correction.
Le hook temporaire est retiré des sources. La matrice reste non intégrée et sa
[preuve initiale](../ground-body-matrix-20261101/README.md) garde le patch de rejeu.
Pour reproduire le diagnostic historique : parent ci-dessus, patch de matrice
sans la fixture déjà intégrée, hook `instrumented-journey.h` et `probe.h`
archivés, puis `probe.py window-corrected`. Aucun nouveau SDK/ABI/mode public.

`analysis.json` et les sources/commandes/logs sont dans l'archive SHA-256 indexée.
Scratch16MiB par plateforme ; aucun SDK,binaire ou worktree copié.
`storage.json` indique le retrait vérifié du scratch exact et les limites de
conservation de `/tmp`. `python -B verify.py` vérifie la preuve sans compilation.
Compteur128/222 et11 tickets actifs inchangés ; cas masse/amortissement ouvert.
