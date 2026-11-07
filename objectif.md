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

Tracer le passage de la forme composée et de l'état d'orientation
dans la génération, la validation et les reçus Studio. Identifier
les enveloppes réutilisables, les endroits qui supposent des axes
fixes, et préparer une scène dont le contact intermédiaire est
vérifiable indépendamment.
