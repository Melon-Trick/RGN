# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T58 — Arrêter et reprendre après la fermeture d'un créneau régional partiel

### Contexte et exigences

[T57](docs/studio.md#studio-regional-partial-course) coordonne des
traversées partielles et des maintiens locaux au sol et en Volume.
Le [freinage du créneau complet](docs/studio.md#studio-regional-joint-brake)
qualifie le règlement après fermeture pour deux corps en mouvement.
Pendant un créneau partiel, une même horloge couvre des traversées
avec bail régional et des maintiens dans la tuile de départ ou
d'arrivée. U02, U07, U08 et U18 demandent de composer ces capacités
sous un propriétaire par corps et des quotas partagés.

### P01 — Auditer le freinage avant d'étendre la publication

Auditer les préconditions du freinage commun, les baux qu'il protège
et l'état des maintiens après un reçu différé. Comparer une transaction
de freinage couvrant tous les corps à un arrêt séparé des traversées
et à un refus de tout créneau partiel exposé à une fermeture.
Des arrêts séparés demandent une preuve commune jusqu'au repos.
Le refus protège le contrat actuel et laisse le trajet interrompu.
La proposition à vérifier est de réutiliser la transaction existante,
avec une trajectoire de freinage ou de maintien issue de chaque
autorité et un point d'arrêt commun sur l'horloge observée.
[Hönig et al.](https://whoenig.github.io/publications/2019_RA-L_Hoenig.pdf) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Andreychuk et al.](https://ijcai.org/proceedings/2019/6)

### P02 — Freiner les traversées et les maintiens sous une seule preuve

La transaction garde les mêmes autorités et le même modèle physique
qu'avant la fermeture. Une traversée requiert une fenêtre encore
courante. Un maintien doit être engagé à sa pose exacte, avec une
trajectoire de freinage de durée nulle suivie du même repos. Les
enveloppes sont contrôlées ensemble jusqu'à la même échéance avant
publication. Le pilote conserve le bail local et les fenêtres
régionales jusqu'au règlement de tous les reçus.

La reprise ferme les ports du sous-groupe qui traversait, repart des
observations confirmées et laisse les autres ports disponibles. Les
corps déjà arrivés conservent leur état. Les routes préparées des
corps en attente sont libérées avant la nouvelle recherche. Un arrêt
indépendant des corps déplacerait le risque vers les interactions
entre leurs continuations. L'option de refuser le créneau dès sa
préparation préserverait la sécurité et retirerait cette capacité
de reprise. Les trois sources de P01 motivent le contrôle commun,
l'horizon borné et la frontière de reprise à une horloge commune.

### Critères de fin

1. Vérifier au sol et en Volume la fermeture d'un port après un
   transfert partiel avec des corps encore en maintien local.
2. Prouver l'arrêt pour tous, préserver les baux jusqu'au dernier
   reçu, et repartir depuis les poses observées ou attendre la
   couverture manquante sans réutiliser une preuve périmée.
3. Vérifier le refus atomique par quota ou révision et mesurer
   le travail, le scratch et les pics régionaux avec le même modèle.
4. Rejouer les régressions directes sur Windows et Linux et les
   nouveaux cas sous ASan/UBSan.

### Validation

Le [banc T58](docs/studio.md#studio-regional-partial-brake) vérifie les
quatre critères sur la fermeture Studio avec couverture disponible.
Les 96 tests ciblés par OS et les sept cas sous ASan/UBSan passent.
