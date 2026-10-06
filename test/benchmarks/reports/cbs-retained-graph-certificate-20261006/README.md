# Marge des graphes CBS retenus : certificats hors ligne

PLAN-001 / ARCH-001, 6 octobre 2026, référence `49ee92c8`.
Diagnostic privé isolé : bibliothèque et headless de production inchangés.
L'observateur reçoit les poids déjà collectés/payés et la permutation certifiée ;
il copie seulement les valeurs dans un tampon possédé par la requête, préalloué
avant le verrou. Port const/noexcept, pas d'allocation/PMR/I/O/callback dans record,
pas de pointeur de vue conservé. Présentation après destruction du verrou/scratch.
Capacité1 024 captures chronologiques, troncature explicite, aucune sélection de scène
dans le code diagnostic. Son stockage hors PMR ne qualifie ni mémoire totale ni CPU.

## Quatre catégories bornées

1. **Capture sous contrat** :quatre catégories (copie/bords0 et64, trois refus
   structurels, saturation/troncature, propriétaires indépendants), ports mutables
   ou lançant rejetés, sink non copiable. Clang22/GCC13 mêmes résultats et ASan/UBSan
   passent ; deux unités strictes sous contrat/composition, résultats conservés.
   Refus initiaux des includes indirects, ownership et type d'étendue archivés ;
   réparations conservent le headless diagnostic byte-identique, aucun replay
   n'est revendiqué sur un binaire différent.
2. **Vérificateur indépendant** :68 graphes finis et oracle entier exhaustif,
   1 710 permutations,24 permutations/échelles,sept refus de témoins ou matrices,
   arrondi borné décliné au quota. K4 unitaire conserve un intervalle[2,3] :
   optimum fractionnaire2 ne certifie pas optimum entier2. Aucun statut ou seuil
   numérique du solveur n'est pris pour une preuve.
3. **Replays natifs** :cinq scènes,12 et24 dans les deux sens et24 aller
   transformé. Tous les champs non temporels, contrôles et scratch identiques à
   main. Captures52/0/13/16/26, aucun refus/troncature ; deux12 arrivent et trois24
   restent au million. L'instrumentation ne permet aucun gain de temps annoncé.
4. **Couverture certifiée des données capturées** :107 captures/18 graphes distincts.
   SciPy/HiGHS propose uniquement des témoins ; vérification rationnelle exacte
   de toutes les contraintes primales, charges duales≤1 et égalité des objectifs
   sur les poids entiers originaux. Arrondis floor/ceil bornés fournissent des
   couvertures entières vérifiées ; leur valeur rejoint le plafond entier dual
   ou le certificat de cycles reconstruit indépendamment. Les107 optima entiers
   sont ainsi certifiés. Marge au-dessus du maximum publié :zéro sur chacun.

Le premier arrondi naïf de tous les demi-entiers vers le haut laissait des
intervalles de1..2 unités :source, témoins et résultats conservés. La recherche
bornée d'arrondis les ferme sur ce corpus ; elle n'est pas un solveur exact
général de couverture entière. Les certificats initiaux et finaux restent séparés.

![Compteurs natifs identiques](resources.png)

Vert=égalité/baisse, rouge=hausse ; les cinq écarts sont zéro. Axes et quotas
communs. Zéro écart ne signifie ni arrivée des24 ni gain CPU.

Ces preuves concernent les graphes connus aux déclenchements actuels :inconnues
contribuent0 et les minima payés absents ne sont pas certifiés. Elles ne prouvent
ni optimum de la requête physique ni absence de bénéfice sur d'autres états.
Un solveur de couverture plus fort n'améliorerait pas ces107 bornes connues.
Prochaine action :observer les décisions d'éligibilité et la topologie des
identités complètes positives actuelles, puis tester un déclenchement plus utile
ou la réutilisation des observations payées sous les mêmes guards. Aucun quota
relevé, aucune exception de fixture, aucun mode/ABI/Java ou ticket clos.
