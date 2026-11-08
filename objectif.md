# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T102 — Exposer la recherche des transitions déclarées aux bindings

### Contexte et exigences

U03, U07, U18 et U19–U22 demandent que l'hôte fournisse les
mouvements et que RGN compose ses services. Le
[contrat T101](docs/kernel.md#sampled-movement-search) qualifie le
détour dans le noyau. Le binding sait déjà préparer une séquence
déclarée échantillonnée, tandis que son planificateur Volume
génère des transitions à partir de paramètres continus.
Paper doit pouvoir soumettre des choix exécutables au noyau
avant de régler leurs commandes observées.

### P01 — Une source bornée de données sous le plan existant

Pour la première tranche, transmettre un graphe fini figé,
avec états canoniques, transitions indexées et traces du format
existant. Étudier les tableaux contigus et les plages sortantes
par état pour borner l'énumération et garder O(V+A) d'index pour
V états et A actions. Les bornes de cardinalité, d'octets et de
travail précèdent les allocations et les accès. Le propriétaire
natif retient les données nécessaires à l'avance incrémentée
par tranches. La géométrie reste au callback hôte existant.

Réutiliser le `RgnPlan`, `MovementSource`, le builder, le
registre de recherche et le transfert d'autorité déjà présents.
Comparer la représentation compacte à une API de callbacks
pour générer les choix à chaque expansion. Les callbacks sont
utiles pour les grands domaines, mais ajoutent une frontière
de réentrance et de durée de vie à cette première tranche.
Une matrice dense croît avec le carré des états. La topologie
reste stable pour la durée d'un plan. Les changements,
la génération à la demande et la certification du client
Paper sur un détour sont des étapes distinctes.
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Boost.Graph, stockage des arêtes en tableaux compacts](https://www.boost.org/doc/libs/1_61_0/libs/graph/doc/compressed_sparse_row.html) ·
[Java 25, tailles et durées de vie des segments natifs](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)

### Critères de fin

1. Ouvrir le graphe échantillonné depuis C et Java, conserver
   ses données après fermeture de l'arène d'entrée et faire
   sélectionner le détour par le noyau commun.
2. Récupérer les phases et régler les reçus sous la même
   autorité. Préserver les identités, les états de jonction
   et le refus de publication hors couverture.
3. Exercer les entrées incohérentes, les quotas distincts et
   la durée de vie des callbacks. Vérifier le binding généré
   et les consommateurs C et Java sous Windows et Linux x64.

### Prochaine action

Comparer `declared_sequence.cpp` et l'ouverture statique Volume.
Identifier le décodage de traces et le propriétaire de plan
réutilisables, puis raccorder une source native compacte avec
un premier contrat C avant d'ouvrir le builder Java.
