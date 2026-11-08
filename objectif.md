# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T132 — Réduire le coût des propositions de mouvement Ground

### Contexte et exigences

[T131](docs/studio.md#studio-long-regional-group) stabilise la résidence
physique sur 32 passages à huit corps. Les compteurs imputent 89,4 % des
crédits de navigation Ground à la construction du détail. Le profil CPU
Debug fait aussi apparaître une branche de `ProposalIndex::walk` à
32,62 % de poids inclusif, avec des trames manquantes. U05, U07, U08 et
U09 demandent de réduire le coût sans affaiblir les refus ou la fidélité
des propositions. Le poids inclusif du parcours comprend les rappels et
ne justifie pas à lui seul de modifier Recast ou l'arbre.

### P01 — Distinguer l'index, les choix et la validation

Mesurer le parcours existant avec les entrées de T131 et un oracle
natif de propositions. Séparer les boîtes visitées, les états testés,
les choix offerts et les appels de validation. Utiliser un puits de
mesure qui consomme les mêmes offres sans la physique et rejouer le
même chemin avec la physique pour identifier le propriétaire du coût.
Garder la télémétrie dans le banc ou dans le rapport de travail déjà
possédé si elle ne crée aucun état par candidat. Vérifier la qualité
des piles avant d'utiliser un poids CPU comme preuve.
[Gregg, poids inclusifs d'un FlameGraph](https://www.brendangregg.com/flamegraphs.html) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/) ·
[Guttman, recherche par boîtes englobantes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf).

### P02 — Conserver l'ordre et les limites du contrat Ground

Évaluer une simplification du parcours ou un élagage conservateur
sur le poste mesuré. Les deux sens doivent conserver l'ordre des IDs,
les actions, les offres aux bornes de portée et les refus de révision,
de portée numérique et de ressources. Le test exact du modèle reste
commun. Le quota couvre le travail réellement effectué et aucun cache
par arête ou par acteur ne doit être ajouté. Un nouvel index trié ou
des voisinages matérialisés obligeraient à retrouver l'ordre canonique
et augmenteraient la résidence. Tester d'abord une amélioration locale
avec la représentation partagée de T65. Écarter les variantes sans
gain reproductible et documenter leur coût.
[Bentley, recherche spatiale](https://cs.wmich.edu/gupta/teaching/cs6310/lectureNotes_cs6310/kdtree-bentley.pdf) ·
[Guttman, filtrage par boîtes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf) ·
[Kalibera et Jones, comparaison expérimentale](https://kar.kent.ac.uk/33611/).

### P03 — Calculer une fois le seuil de la même règle de rejet

L'essai conserve la règle d'origine qui écarte une boîte si la moitié
d'un écart axial dépasse la portée. Pour une portée normale, doubler
la portée déplace le seuil sans changer la décision. Sous la plage
normale, tester le premier flottant suivant le double avec l'ancienne
division conserve son arrondi. Saturer au maximum évite un débordement
de seuil, car l'index ne s'active que pour des écarts finis.
Le parcours compare alors chaque écart au seuil et s'arrête au premier
axe séparateur. Le seuil coûte O(1) par requête. Les V boîtes, l'ordre,
la pile et les crédits restent identiques. Le test exact de distance
et les rappels physiques sont inchangés.

Un seuil géométrique plus serré aurait demandé une nouvelle preuve sur
la norme calculée et sur les limites. Le banc vérifie le seuil proposé
contre les offres ordonnées et mesure séparément un puits sans
allocation et le rejeu Studio avec validation physique. Les deux
mesures gardent chacune leurs propres entrées entre versions.
[Goldberg, arrondi et sous-normaux](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[WG14 N1570, flottant représentable suivant](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) ·
[Guttman, rejet de boîtes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf).

### Critères de fin

1. Rejouer les mêmes propositions entrantes et sortantes avec un
   oracle linéaire. Exercer les ancres partagées, la portée à la
   frontière, les étendues numériques et les refus de quota ou de
   fraîcheur.
2. Comparer avant et après le parcours seul et le trajet avec validation,
   à offres et géométrie égales. Rapporter travail, mémoire et temps.
   Garder uniquement une amélioration vérifiée ou documenter le poste
   prioritaire si le parcours lui-même ne domine pas.
3. Rejouer sous Windows et Linux les contrats Ground directement
   concernés et le groupe régional T131. Exercer les catégories natives
   instrumentées et documenter les limites de la mesure.

### Prochaine action

Les 19 contrôles ciblés passent sur les deux systèmes et les cinq
catégories instrumentées passent sous Linux. Les corpus isolés gagnent
16 à 20 % à crédits et octets égaux. L'effet du rejeu complet Linux
reste variable dans les cinq paires. Publier
[les mesures et la qualification](docs/kernel.md#ground-proposal-gap-threshold)
puis examiner le coût de construction du détail Ground.
