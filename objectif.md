# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T74 — Réparer et changer de départ dans une même opération C et Java

### Contexte et exigences

U05, U18 et U21 demandent une recherche incrémentale composée par le
noyau et une exécution liée à l'état observé. Les bindings ont déjà
la [réparation de graphe et le départ canonique séparés](docs/build.md#binding-incremental-strategies)
ainsi que la [reprise après un arrêt](docs/build.md#binding-observed-stop-resumption).
Le noyau expose aussi une transaction qui adopte le nouveau graphe et un
départ canonique ensemble. Les bindings ne permettent pas encore de l'appeler.

### P01 — Exposer l'adoption conjointe existante

Ajouter un point d'entrée C et une surcharge Java qui prennent le lot
de changements et l'identité du départ canonique à résoudre. Réutiliser
les propriétaires de snapshot, de callback, de grant et de rapport de
la réparation actuelle. Appeler une seule fois la surcharge native
qui résout l'état canonique avant l'adoption. Le graphe, le départ et la
requête changent au même commit. La stratégie et le noyau décident des
refus. Une autorité engagée et ses reçus gardent leur propriétaire.

Deux opérations publiques imposent deux épisodes et peuvent laisser un
graphe adopté malgré le refus du départ. Un redémarrage explicite reste
nécessaire lorsque la source change sans correspondance. Ce lot ne
combine que le départ canonique et la réparation. Un connecteur physique
depuis un arrêt reste soumis à son contrat d'observation.
[Koenig et Likhachev, réparation et départ mobile dans D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Stentz, réparation depuis le nouvel état dans D*](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/stentz_anthony__tony__1994_1/stentz_anthony__tony__1994_1.pdf) ·
[Herlihy et Wing, un point d'effet observable par opération](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

### Critères de fin

1. Depuis C et Java, adopter ensemble les révisions et le départ pour
   D* Lite et D*. Vérifier le chemin et le départ physique exact.
2. Vérifier qu'un départ absent, un lot périmé, un grant insuffisant
   ou un déplacement incompatible avec LPA* ne publie aucun état partiel.
3. Vérifier la durée de vie du snapshot, le reçu en attente et
   l'admission conditionnée à l'observation du nouveau départ.
4. Rejouer les contrats C, Java et du paquet, ainsi que les cas natifs
   de départ et réparation, sur Windows et Linux x64.

### Prochaine action

Extraire le point d'entrée partagé de la réparation C autour de la
sélection de la surcharge du noyau. Garder la durée de vie des callbacks
Java sur le même chemin d'adoption. Préparer le banc de refus et de
reprise du graphe avant d'étendre la qualification.
