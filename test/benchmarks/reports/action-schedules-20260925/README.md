# Lecture et prévision des actions — ABI 1.97

Le même pas natif avance les courbes d’action en C++/C/Java et dans Studio.
La prévision reprend le temps local courant, borne le nombre de ticks et
ne publie aucun horaire partiel. La vitesse finale reste celle avant contact :
une réception ou un arrêt ne sont pas inventés pour obtenir une réservation.
Les horaires continus acceptent une attente finale nulle pour la composition ;
la récupération de groupes exige toujours une occupation finale positive.

Validation Windows ARM64 Release, base source `a4af732c` + manifeste archivé :

- 9/9 contrats ciblés et Java FFM/check/Spotless/Javadoc/publication, 25,75 s
  au total dans cette boucle incrémentale. Les tests sont réellement exécutés.
- 8/8 contrats consommateurs, dont les corpus Recast Studio de réservations,
  reprise et freinage ; 3/3 contrats action/ABI dans la configuration minimale.
- 14 unités clang-tidy validées après correction des includes. Les premiers
  refus, la correction et les logs finaux sont conservés.
- 483 fonctions C et 46 configurations contrôlées ; GUI et headless compilés.
- jscpd conserve les trois clones d’imports Java préexistants (38 lignes) et
  refuse donc toujours le seuil zéro ; aucun nouveau clone détecté.
- Deux benchmarks historiques, `kinematic-pathfinding` et `trajectory`, passent
  huit paires alternées et les contrôles référence, contre `209a4af3`, sans
  modification de seuil. Le rapport diagnostic ne vaut pas campagne globale :
  son champ `diagnostic_passed` est vrai, son champ global `passed` reste faux.

Les quatre replays échelle/parkour, aller et retour, réussissent la navigation.
Durées, temps lents et nombres d’actions restent identiques ; l’écart maximal de
distance est inférieur à 0,000001 m. Les binaires avant/après sont identifiés par
hash dans les rapports. Leur code de sortie 3 conserve le certificat physique
incomplet : ce n’est pas une preuve de toute la physique.

![Replays natifs aller et retour](catalog.png)

Les traces, commandes, rapports JSON/XML, contrôles temporels et scènes sont dans
`evidence.tar.xz`. `replay-comparison.json` donne les mesures avant/après.
Les titres des images ajoutent seulement le sens du parcours aux rapports natifs.

Reste ouvert : composition marche/action/contact, contrôles de capacité et
exécution/reprise réservée complète dans Engine/Studio. Les courbes isolées ne
suppriment pas le refus explicite actuel des trajets composites réservés.
