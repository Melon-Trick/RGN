# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T121 — Exposer la résolution des cibles de steering en C et Java

### Contexte et exigences

[T120](docs/build.md#java-steering-extended) expose les variantes de
composition. Les hôtes doivent aussi pouvoir produire les cibles du
noyau qui alimentent ces variantes pour U04, U06, U07 et U19.
Les contrats natifs séparent la [prédiction](docs/kernel.md#bounded-interception),
le [choix régional](docs/kernel.md#steering-region-target) et le
[suivi d'une trace](docs/kernel.md#observed-target-trail) de l'admission
du mouvement. Leur raccord couvre les résolveurs stateless déclarés
dans steering.h.

### P01 — Produire des cibles possédées à partir d'observations hôtes

Raccorder la prédiction et l'interception, le point et la pose d'un
repère, la trace, la région et les propositions d'exploration. Les
résultats réutilisent les cibles et observations du binding steering,
avec leurs repères, dates et modèles temporels. L'hôte garde l'état
du tirage et choisit quand adopter son nouvel offset après exécution.
Une proposition géométrique ne certifie ni l'accessibilité ni la
réalisation physique.

Calculer les cibles en Java dupliquerait la validation et les résultats
numériques. Cacher un cache de cibles ou un générateur aléatoire dans
le binding déplacerait l'ownership des observations et de l'exécution.
Utiliser les résolveurs existants conserve leurs résultats et leurs
refus. Le raccord ne change aucun modèle natif.
[Reynolds, séparation des cibles et du mouvement](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[OMPL, objectifs et régions fournis par l'hôte](https://ompl.kavrakilab.org/core/goalRepresentation.html) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Borner les fenêtres de l'hôte et leurs conversions

Emprunter les entrées pour un appel, avec nombre de points ou
d'échantillons, octets de conversion et travail sous limites
explicites. Vérifier les plafonds avant conversion et conserver les
statuts et diagnostics de chaque résolveur. Une entrée invalide,
périmée ou hors quota ne produit pas de cible partielle. Une vue
reinterpretée supposerait la disposition C++ du noyau côté ABI. Une
copie bornée maintient cette séparation. Les appels à taille fixe
utilisent des records locaux. Voir les trois sources de P01.

### P03 — Rendre les résultats réutilisables après l'appel

Les huit points d'entrée utilisent des rapports typés avec le même
diagnostic de présence, statut, travail et octets. Une cible C
contient son observation en ligne. Java restitue les records
Target et FacingObservation déjà acceptés par le steering. Les
statuts spécifiques de la trace et de l'interception sont exposés
par les nouveaux résolveurs. Les rapports de composition T119 et
T120 gardent leur comportement.

Pour N points ou échantillons, l'arena Java et le tableau natif
utilisent chacun O(N) octets temporaires sous leur quota. La copie
native débite N crédits, avant allocation, puis le résolveur dépense
le reste du même grant. Une région intérieure saute le tableau.
Le tirage natif reste borné par les crédits de tirage, même si le
transport prépare le tableau entier. Emprunter le résultat à
l'arena ou conserver les tableaux entre appels compliquerait leur
durée de vie et leur comptabilité. Voir les trois sources de P01.

### Critères de fin

1. Qualifier la prédiction, l'interception, l'offset et la pose avec
   des valeurs et époques comparables aux résolveurs natifs.
2. Qualifier les traces et régions avec des entrées bornées, des
   observations périmées et la conversion vers une cible de composition.
3. Vérifier l'exploration déterministe à seed et offset identiques,
   l'absence de cible en cas de refus et les budgets de tirage.
4. Rejouer les contrats C, Java et natifs ciblés sur Windows et Linux
   et le paquet applicable. Documenter la limite d'admission physique.

### Prochaine action

Les contrats directs, les 14 régressions natives et le paquet Windows
passent. Publier le lot puis remplacer le bloc.
[Bilan de réalisation](docs/build.md#java-steering-targets).
