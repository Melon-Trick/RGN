# Publication des minima CBS et inclusion de routes

PLAN-001 / ARCH-001, 6 octobre 2026, référence 58dbd2bc
(sources et binaires natifs du lot intégré aad38b23).

**Résultat privé : une borne héritée est admissible pour des masques inclus,
à acteurs/ticks et monde/révision/objectif/fenêtre identiques. L’historique
des préparations complètes fournit 583 plis avec borne potentiellement plus
forte à capacité16, 827 à capacité147.** Ce sont des couvertures connues
certifiées hors moteur, après borne parent ; pas une mesure de gain natif.
Le calcul de couverture, les lectures et la mémoire doivent encore être admis
et chargés. Aucune réutilisation ni politique nouvelle activée dans main.

Le contrat privé distingue explicitement CbsInheritedPairFloor du résultat
canonique CbsPairEstimate. Un minimum complet sur un superset reste une
borne inférieure du sous-ensemble ; il n’est pas forcément son minimum exact.
Un cutoff de masque partiel est une borne supérieure du minimum : il ne peut
pas servir de borne inférieure héritée. NoPath complet se transmet au
sous-ensemble du même oracle ; aucun noPath partiel ne le peut.
L’augmentation des ticks est refusée ici : le port générique d’une stratégie
ne démontre pas la monotonie de toutes ses relaxations.

## Quatre catégories bornées

1. **Inclusion et provenance.** 34 656 comparaisons parent/enfant du vrai
   CbsRoutePairMinimum contre une énumération indépendante : quatre tables,
   six échelles dyadiques(-1074 à900), deux ordres et bits0/31/63.
   Les 361 inclusions de masques par variante conservent le minimum/noPath
   du même oracle. Dix-neuf refus couvrent owner/monde/révision/objectif/fenêtre,
   capacité, acteurs, masques, ticks, partiel et nombres invalides. Deux cas
   distinguent plancher hérité et cutoff supérieur. Assertions actives sous
   NDEBUG, Clang22/GCC13 Linux/ASan-UBSan passent.
2. **Ownership et architecture.** Sept cas : copies après mutation, propriétaires
   isolés, interruption, normalisation/partiel, capacité fixe/zéro et exception
   readonly. Six cas de frontière : résultat complet de préparation, deux
   enfants avec le même parent, reset de racine, refus/exception de préparation.
   Les six contrats/adaptateurs privés précédents sont repris byte-identiques,
   chaque nouvel adaptateur/propriétaire/report reste dans son fichier.
   Deux unités réelles strictes passent ; capture record7/begin5/prepared6,
   serializer12, fixture maximale13, aucune annotation d’exemption.
   Refus initial d’import mémoire conservé. La CI seule acceptait la fixture
   de complexité55 ; revue architecturale refusée, puis20 encore au-dessus
   de17 ; décomposition par matrice/variantes, mêmes34 656 cas, seuil conservé.
3. **Replays natifs et frontière réelle.** Cinq scènes, tous champs non temporels
   exacts : travail, PMR, admissions, conflits, mouvement/statut. Deux12 arrivent,
   trois24 restent au million. 3 407 snapshots/19 743 appels minimum copiés,
   aucune troncature aux capacités privées4 096/32 768 ;61 152 lectures pures
   supplémentaires de l’objectif. Un propriétaire de9 076 776 octets est alloué
   avant verrou hors PMR, rapport après destruction du verrou/scratch.
   La première analyse comparait seulement le pli : conservée mais exclue.
   Le search combine ensuite l’ancêtre ; adaptateur de domaine sous contrat
   copiant ce plancher et le résultat final de prepare, sans vue/pointeur de
   nœud retenu. Seules les préparations complètes acceptées publient l’historique.
   Refus/normalisation/interruption restent exclus. Aucun coût/probe/cache ou
   crédit de replay ajouté dans le calcul initial. Total mémoire/CPU non qualifiés.
4. **Historique et témoins indépendants.** Vingt configurations : cinq scènes,
   capacités1/16/147/2 048. Historique FIFO avec renouvellement de clé, uniquement
   minima complets à ticks zéro, même preview immuable. Les snapshots antérieurs
   complets publient avant les suivants ; aucun enregistrement du pli courant
   ne se présente comme un ancêtre. LP numérique uniquement pour proposer,
   primal/dual rationnels et couverture entière contrôlés exactement.
   12 664 graphes évalués/467 distincts, tous optima entiers connus certifiés.
   Recontrôle séparé de71 433 arêtes/provenances et57 080 comparaisons avec
   les minima complets réellement payés des enfants : aucun dépassement.
   Les graphes inconnus restent à zéro. Ces plis peuvent être plusieurs
   préparations du même nœud ; ils ne comptent pas des arrivées/nœuds uniques.

| Entrées historiques | Plis avec borne plus forte | Comparaisons hypothétiques à charger |
| --- | ---: | ---: |
| 1 | 39 | 3 331 |
| 16 | 583 | 53 148 |
| 147 | 827 | 249 384 |
| 2 048 | 827 | 249 384 |

![Métriques natives exactes](resources.png)

Vert : baisse/égalité ; rouge : hausse. Cinq écarts zéro par métrique.

![Opportunité et coût d’accès de l’historique](opportunities.png)

Vert : plis renforçables par une couverture connue certifiée. Orange :
comparaisons du modèle hors moteur, pas des lectures déjà admises ni un gain
de contrôles natif. Coût du solveur/publication non inclus dans ces comparaisons.

## Suite concrète et limites

Essai privé borné à16 entrées, sous contrats séparés de plancher hérité,
publication synchrone et historique PMR. Admettre la mémoire, charger chaque
lecture avec cancellation avant accès, conserver kernel/certificats/priming
canoniques et support de routes ; calcul de couverture via le kernel partagé
affectation/cycles, aucun solveur recopié. Mesurer les refus, charges, pics
et les mêmes replays avant toute intégration ; un gain de borne n’est pas
un gain CPU. L’ancien pli payé3 260 graphes sans gain et le refus forestier
+88 559 contrôles restent conservés.

Les1 488 entrées natives et binaires production sont identiques. Les preuves
CBS11/Recast18 édité deux sens/coordination35/Java-publication, vrai Studio
launcher3 et comparatifs contrôlés du lot aad38b23 restent datées ; elles
ne sont pas une nouvelle campagne de ce diagnostic privé. Onze tickets,
huit refus24, Placement.validate35, Ground/GPU/streaming/ARCH global ouverts.
Aucun dossier propriétaire vidé ni fichier Foxglove modifié.

Sources et fixtures finales/intermédiaires, revue initiale refusée, traces
complètes, témoins, commandes et producteurs dans evidence.zip. Chaque entrée
et l’archive ont leur SHA-256 ; CRC et hashes vérifiés. Les références binaires
Linux et leur métadonnée Git détachée restent intactes.
