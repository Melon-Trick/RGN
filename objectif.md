# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T59 — Intégrer un voisin autonome dans la coordination régionale

### Contexte et exigences

U02, U07, U08 et U18 demandent une navigation coordonnée à mémoire
bornée, y compris face aux autres corps observés par l'hôte.
Le [freinage régional T58](docs/studio.md#studio-regional-partial-brake)
traite les corps dont Studio possède l'autorité. Le
[banc de voisin indépendant](docs/studio.md#external-force-admission)
qualifie une autre autorité dans un parcours Volume. Le pilote
régional construit aujourd'hui sa population avec les seuls membres
du groupe et une couverture déclarée pour une scène fermée.

### P01 — Identifier les preuves de séparation réutilisables

Raccorder les voisins comme observations fournies par l'hôte.
Comparer l'utilisation d'une vitesse observée avec marge, la
preuve sur une enveloppe de déplacement déclarée et l'hypothèse
de partage réciproque de la responsabilité. La vitesse observée
décrit un instant. La réciprocité suppose une politique de l'autre
corps. La proposition à vérifier utilise l'enveloppe conservatrice
du service de [séparation existant](docs/kernel.md#external-avoidance-trace),
avec couverture et validité explicites sur l'intervalle prouvé.
Elle permet de conserver une phase seulement pendant la validité
de sa preuve, et d'admettre une autre phase ou un arrêt à partir
d'une observation suffisante.
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

### P02 — Séparer la prévision et l'admission observée

Le pilote compose les corps contrôlés et les observations externes
dans le même index de voisinage. Le flux de l'hôte fournit la région
de complétude, le repère et une promesse de déplacement versionnée
avec échéance. Le calendrier consomme des prévisions sous cette
promesse. Le départ, le transfert et le freinage requièrent chacun
une observation fraîche. L'exécution garde l'identité de la
promesse et la fin de la phase prouvée, sans retenir le snapshot.
Une perte d'échantillon permet de finir la seule phase déjà prouvée.
Une révocation empêche le pas suivant. Un arrêt est confirmé par
les reçus d'une preuve distincte.

L'hôte conserve l'autorité sur le voisin autonome.
Une trajectoire qui supposerait sa coopération ou prolongerait
la seule vitesse instantanée aurait d'autres préconditions. Le
contrôle utilise l'enveloppe de déplacement du service existant.
Les créneaux série historiques de la paire exigeraient un raccord
d'admission séparé. Le pilote utilise les créneaux ForceGroup en
présence du flux. Les sources de P01 motivent l'intervalle prouvé,
la non-réciprocité de l'acteur et la distinction entre refus et arrêt.

### Critères de fin

1. Qualifier un parcours régional à trois corps avec un voisin autonome
   et une couverture fraîche. Vérifier l'absence d'autorité de mouvement
   du groupe sur ce voisin.
2. Refuser une interception ou choisir un créneau physique admissible
   en présence du même voisin. Inclure les maintiens locaux dans la
   preuve de séparation.
3. Exercer une perte de couverture au départ ou au transfert. Fonder
   les décisions pendant une phase sur l'intervalle encore prouvé et
   distinguer une preuve d'arrêt d'un résultat indécidable.
4. Mesurer le travail et les allocations avec le parcours sans voisin
   comme référence. Rejouer les cas ciblés et les régressions directes
   sur Windows et Linux, puis sous ASan/UBSan.

### Validation

Le [banc T59](docs/studio.md#studio-regional-external-actor) vérifie
les quatre critères sur le parcours Studio Volume. Les 108 tests
ciblés par OS et les huit cas instrumentés sous ASan/UBSan passent.
