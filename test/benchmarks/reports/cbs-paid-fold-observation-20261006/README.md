# Contraintes CBS déjà payées pendant le pli

PLAN-001 / ARCH-001, 6 octobre 2026, référence aad38b23.

**Résultat : 3 260 graphes connus, 408 graphes distincts, optimum entier
certifié pour chacun ; aucune borne supplémentaire au-delà de la publication
actuelle.** Ce diagnostic écarte une nouvelle couverture sur les seules
contraintes observées dans ces plis. Il ne démontre pas un optimum physique
global ni l'absence d'une meilleure borne fondée sur d'autres informations.
Aucune forêt, collecte de coûts ou nouvelle borne activée dans main.

Le résultat typé et le minimum injecté permettent une observation privée des
minima et lectures retenues réellement payés. Les adaptateurs de matching,
oracle, minimum et raffinement ont chacun leur fichier et leurs contrats.
Le propriétaire copie l'identité du nœud, les unités de l'objectif complet et
les résultats ; normalisation, noPath, clé périmée, ticks ambigus, objectif
incompatible et exception déclinent. Un partiel ne devient pas une arête positive.
La garde RAII annule aussi un raffinement interrompu après un pli complet.

Le sink générique dépend de CbsRetainedGraphObserver et réutilise la capture/
le rapport antérieurs. Fenêtre chronologique par composition, capacité1 024
inchangée, aucune décision par scène, coordonnées, ordre ou nombre d'agents.
Les fenêtres0/1 024 sont injectées dans les binaires privés ; aucune lecture
d'environnement ni état global mutable. Capture avant verrou hors PMR,
présentation après verrou et scratch. Les61 152 lectures pures additionnelles
de l'objectif sont explicites ; aucune sonde physique/cache supplémentaire ou
crédit de replay. Buffer d'environ32 Mio et snapshot courant hors PMR :
total mémoire et CPU non qualifiés.

## Quatre catégories bornées

1. **Contrats, refus et ownership.** CI active sous NDEBUG :288 snapshots,
   masques uint8/uint64, six échelles dyadiques(-1074 à900),24 permutations ;
   contraintes pondérées2/3/2 indépendantes. Vingt-quatre refus :normalisation,
   noPath, identité périmée, partiel, capacité non supportée, objectif différent,
   lecture readonly indisponible, hors-lattice, taille65, ticks ambigus et
   interruption annulation/budget. Deux propriétaires restent isolés ; neuf
   fenêtres, onze cas de parsing. Clang22/GCC13 Linux/ASan-UBSan passent.
   Les trois headers du sink antérieur sont byte-identiques ; ses quatre
   catégories de copie/bornes/refus/troncature/ownership sont rejouées sous
   les trois compilations, aucune limite historique relevée.
2. **Architecture et revue réelle.** Contrats explicites, propriété synchrone,
   adaptateurs séparés et kernel de minima unique ; aucune référence de contexte,
   callback ou vue de nœud conservée. Deux unités réelles strictes passent :
   record10, begin9, retained9, window2, garde1, nouvelles fixtures≤13.
   Avant qualification :adaptateurs séparés, exception de l'objectif déclinée,
   annulation RAII partagée et objectif du snapshot vérifié. Refus stricts
   initiaux conservés :taille/imports puis getenv non sûr pour les threads/
   accès statique par instance. Aucun NOLINT ni seuil relâché. Le producteur
   initial ajoutait deux macros au second build :refus conservé. Commandes
   indépendantes, liens vers la bonne bibliothèque et binaires distincts
   des deux fenêtres vérifiés ensuite.
3. **Consommateurs natifs et couverture de capture.** Cinq scènes, six replays
   finaux, tous les champs non temporels exacts contre main :travail, scratch,
   admissions, conflits, mouvement et statut. Deux12 arrivent, trois24 au million.
   Premier préfixe tronqué sur12 aller :517 événements après1 024, conservé.
   Deux fenêtres bornées complètent les1 541 événements sans modifier la
   capacité ; union exactement égale au flux positif. Autres cas97/685/311/626
   graphes. Préfixes finaux égaux aux initiaux, comptes de pli identiques entre
   fenêtres. Total3 407 plis,3 406 terminés,41 normalisés,25 infeasibles,
   1 interrompu,257 partiels,19 751 complets(19 037 paires distinctes par pli),
   26 lectures retenues inconnues,2 ticks ambigus écartés et aucune clé périmée.
   Les1 488 entrées natives et binaires production sont intacts. Le lot intégré
   aad38b23 garde ses propres preuves CBS11/Recast18/coordination35,
   Java/publication, vrai Studio launcher3 et benchmarks contrôlés ; ce
   diagnostic privé ne les réannonce pas comme une nouvelle campagne.
4. **Témoins mathématiques indépendants.** LP numérique uniquement pour proposer
   des témoins ; fractions exactes, contraintes primal/dual, égalité des
   objectifs, couverture entière arrondie et plancher de permutation vérifiés
   indépendamment. Les3 260 optima entiers connus sont certifiés, écart à la
   borne publiée zéro. Quatre graphes ont un arbre pertinent, également sans
   gain. Checker antérieur rejoué :586 forêts pondérées contre énumération
   exhaustive matching/couverture entière,96 permutations/échelles d'un chemin
   où un gain abstrait est possible. Ce résultat ne signifie pas « toute forêt
   inutile ». Coûts inconnus à zéro ; aucun optimum physique complet annoncé.

![Compteurs natifs exacts](resources.png)

Vert :égalité/baisse ; rouge :hausse. Les cinq écarts sont zéro par métrique,
mêmes scènes et quotas ; aucune mesure du total mémoire.

![Graphes connus complètement retenus](known-graphs.png)

Prochaine action : étudier la subsomption des domaines de routes/ticks et la
rétention à la publication des minima complets. Prouver même géométrie/révision/
objectif, distinguer borne inférieure héritée et coupure supérieure de masque,
mesurer mémoire/charges et refuser les snapshots incompatibles avant replay
ou intégration. Le refus forestier antérieur +88 559 contrôles reste exclu.
Onze tickets, huit refus24, Placement.validate35, Ground/GPU/streaming et
ARCH global restent ouverts ; aucun dossier propriétaire vidé.

Sources finales/intermédiaires, refus, scènes, commandes, graphes complets,
témoins rationnels, rapports et producteurs dans evidence.zip ; CRC/SHA-256
de chaque entrée vérifiés. Références binaires conservées sous Linux, Git
détaché intact ; aucun fichier Foxglove modifié.
