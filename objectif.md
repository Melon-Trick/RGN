# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T61 — Qualifier un corps composé orientable en déplacement

### Contexte et exigences

U18, U19 et U21 demandent de composer les mouvements fournis par
l'hôte et de tenir compte du corps et du monde physiques. Le
[raccord T60](docs/kernel.md#noncardinal-movement-frames) qualifie le
repère fixe des sources. Le [banc de rotation T18a](docs/kernel.md#compound-body-rotation)
vérifie une forme composée à centre fixe. Studio qualifie déjà la
translation de boîtes composées. La tranche suivante doit faire
coïncider la translation, la rotation du corps et les effets
confirmés par l'autorité de mouvement.

### P01 — Auditer les formes et les observations sur une phase

Comparer les tests de poses échantillonnées, l'enveloppe continue
conservatrice d'une boîte orientée et une preuve de distance sur
les formes convexes. Les échantillons laissent un intervalle à
prouver. Une enveloppe continue peut refuser certains dégagements
réels. Une preuve de distance apporte de la précision avec un
coût supplémentaire. Auditer d'abord les contrats existants de
trajectoire et de validation hôte pour décider quelle preuve suffit
au lot initial. L'hôte porte l'orientation et ses limites. Le
kernel conserve les mêmes responsabilités de recherche,
d'admission et d'exécution.
[Gottschalk, Lin et Manocha](https://techreports.cs.unc.edu/papers/96-013.pdf) ·
[Redon et al.](https://diglib.eg.org/items/13aac165-e652-4c78-a0a6-0b42305f0753) ·
[Gilbert, Johnson et Keerthi](https://graphics.stanford.edu/courses/cs164-09-spring/Handouts/paper_GJKoriginal.pdf)

### P02 — Partager le balayage continu des boîtes

Le monde de boîtes accepte un encadrement de lacet fourni par
l'hôte pour la même trajectoire et le même temps local. Deux
cartes bornées de Cayley couvrent le lacet. Sur une carte, les
projections se calculent par intervalles à partir des extrêmes
et du maximum du cosinus. Le monde réutilise son découpage
temporel, son index et le même budget. Une boîte extérieure
séparée prouve le dégagement. Une boîte intérieure témoin prouve
le contact, avec le cas cardinal exact et un cube inscrit pour
une pose générale. L'absence de ces preuves donne un refus
de couverture.

La preuve par poses isolées laisserait un intervalle inconnu.
Une distance convexe continue serait plus précise pour certaines
configurations et demanderait un autre contrôle de convergence.
L'encadrement des boîtes réutilise les contrats du monde de
forces et borne le stockage en fonction de la profondeur.
Le premier banc exerce les deux chemins de validation avec un
modèle de test qui porte son propre état d'orientation.
[Shuster](https://malcolmdshuster.com/Pub_1993h_J_Repsurv_scan.pdf) ·
[Redon et al.](https://diglib.eg.org/items/13aac165-e652-4c78-a0a6-0b42305f0753) ·
[Gottschalk et al.](https://techreports.cs.unc.edu/papers/96-013.pdf)

### Critères de fin

1. Vérifier une trajectoire de translation et de rotation d'un corps
   composé, avec poses observées et reçus sous une autorité.
2. Exercer le contact intermédiaire entre deux poses libres, un
   dégagement prouvé et le refus par limite physique ou couverture.
3. Qualifier la composition du même contrat sur support et en espace
   libre. Mesurer travail et mémoire face à la référence en
   translation, avec des plafonds explicites.
4. Rejouer les nouveaux cas et les régressions directes Windows/Linux,
   puis les cas instrumentés sous ASan/UBSan.

### Prochaine action

Le [banc géométrique](docs/studio.md#studio-yaw-box-sweep)
qualifie le contact, le dégagement, la subdivision et la couverture
sur support et en volume. Les 119 tests ciblés par OS et quatre
cas ASan/UBSan passent.

Raccorder le même encadrement à la phase du propriétaire ForceHost.
Lier la loi d'orientation au programme validé, aux limites
angulaires et à l'état intégré, puis vérifier le même angle dans
l'observation et le reçu physique. Le banc doit exercer les commandes
sur support et en volume.
