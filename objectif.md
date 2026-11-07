# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T82 — Suivre un guide mixte sans déplacer ses ports

### Contexte et exigences

U18, U19, U21 et U24 demandent un moteur commun aux domaines et
des stratégies composables sélectionnées par profil. Le
[lissage T81](docs/studio.md#studio-mixed-smoothing) protège les ports
d'un guide individuel sol–vol–sol. Le
[suivi physique](docs/kernel.md#steering-guide-junctions) ajuste déjà
certaines jonctions de guides homogènes sous une autorité observée.
Le suivi actif reste désactivé en mode mixte.

### P01 — Borner le suivi au tronçon et à son état de sortie

Composer la préférence de suivi avec la séquence préparée et le
même propriétaire d'exécution. Partager l'identification des
ports avec le lissage, sur la révision effectivement admise.
Le profil autorise les modèles ajustables. Les jonctions de
transfert fixent l'état complet et bornent l'anticipation.
Le noyau prépare à nouveau les deux phases concernées par une
vitesse proposée et conserve le guide préparé pour les jonctions
protégées. La validation physique et les reçus restent obligatoires.

Un suivi séparé par domaine imposerait de transférer l'autorité.
Une anticipation libre pourrait choisir une vitesse dirigée au-delà
d'une réception obligatoire. Une préférence commune sous contraintes
conserve la continuité aux ports, avec un horizon et des crédits
explicitement bornés. Cette tranche couvre le trajet individuel du
simulateur de forces, puis laisse la coordination et la reprise
automatique mixtes à leurs propres qualifications.
[Reynolds, séparation du suivi et de la locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[Pivtoraiko et al., raccords d'état réalisables](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation des mouvements](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Observer une préférence qui change une vitesse sur un tronçon
   autorisé, avec ou sans une chaîne de lissage déjà admise.
2. Observer les deux ports, les reçus et la destination sous une
   seule autorité, avec des vitesses et appuis imposés aux raccords.
3. Vérifier les refus de permission et de faisabilité sous crédits
   bornés, ainsi que l'invalidation d'une préparation par édition.
4. Rejouer les catégories mixtes et de suivi directement concernées
   sur Windows et Linux x64.

### Prochaine action

Vérifier comment le suivi actuel limite l'anticipation et prépare
les deux phases adjacentes. Raccorder à sa permission les mêmes
ports que le lissage, sur le guide final, puis comparer les commandes
d'un détour mixte avec et sans préférence.
