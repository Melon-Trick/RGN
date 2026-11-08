# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T153 — Garde de proximité et point d'ancrage

### Contexte et exigences

U06 demande `GUARD` autour d'une cible ou d'un lieu et
`ANCHOR` près d'un point fixe. Les deux intentions restent
différées dans le [catalogue](docs/steering_coverage.csv).
Le registre possède déjà l'arrivée et la régulation de bande.
Il faut qualifier leur composition avec les mouvements,
les contacts et les reçus actuels.

### Décisions à éprouver

Pour ANCHOR, composer l'arrivée vers un point fixe avec
les rayons d'arrêt et de ralentissement configurés.
Pour GUARD, éprouver une bande radiale à borne basse nulle
autour d'une cible observée. À l'intérieur, conserver sa
dérive si elle bouge. À l'extérieur, corriger vers le rayon
configuré. Réutiliser le contrôle de vitesse, le balayage
et les replis du pipeline. La cible et les limites restent
fournies par l'hôte et le profil.

Un maintien à distance fixe repousserait inutilement un corps
déjà à l'intérieur. Une attractivité vers le centre ne laisserait
pas la même liberté dans la zone. Si l'hôte exige un rayon
inviolable, il lui faut une preuve d'invariance ou une admission
géométrique distincte sur toute la phase. La préférence seule
vise le retour dans la zone sous limites. La perception des
menaces et les décisions tactiques de garde restent côté hôte.

[Reynolds, arrivée et ralentissement](https://www.red3d.com/cwr/steer/Arrival.html) ·
[Khatib, champs de préférence et environnement](https://khatib.stanford.edu/publications/pdfs/Khatib_1986_IJRR.pdf) ·
[Ames et al., invariance d'un ensemble sûr](https://ames.caltech.edu/ames2017cbf.pdf).

### Validation et prochaine action

Lire les tests d'arrivée et de bande. Vérifier le retour vers
l'ancre et le repos dans son rayon, puis la garde au bord,
le retour depuis l'extérieur et le maintien avec une cible
mobile. Exercer Ground et Volume, le refus physique et la
perte de fraîcheur d'une cible mobile. Comparer les préférences
du binding aux contrats natifs et documenter les conditions
d'usage avant de mettre à jour le catalogue.
