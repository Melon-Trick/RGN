# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T138 — Reprise Volume après un arrêt déplacé

### Contexte et exigences

U02 distingue le voisin observé des agents coopératifs. U18 et U19
maintiennent les propriétaires de navigation et d'exécution communs.
[T36b](docs/studio.md#external-transition-detour) qualifie la reprise
depuis un arrêt qui conserve la pose et l'heure du refus. Le reproducer
T138 injecte un déplacement pendant le règlement d'un arrêt. Une fois
le reçu réglé, la pose et l'heure diffèrent du départ refusé. L'essai
ouvre une recherche au nouvel état, puis le voisin peut encore refuser
la transition suivante. Le prototype et le reproducer sont conservés
dans le stash local `7b2a4f226`. Le backlog reste ouvert.

### Contrat et hypothèses à vérifier

L'exécution courante conserve l'autorité jusqu'au reçu corrélé qui
confirme l'arrêt et la libération. La nouvelle tentative part de
l'observation arrêtée, avec le même but, les crédits restants et
une preuve à jour de la borne du voisin. La preuve de départ doit
correspondre à la pose et à l'heure du nouveau départ. Un résultat
de recherche reste une proposition. L'hôte valide les commandes
suivantes au moment de l'admission.

Le refus ancien sert au diagnostic et à la décision d'ouvrir la
reprise. Réappliquer son filtre temporel à une pose déplacée pourrait
écarter un chemin valide ou autoriser une transition devenue dangereuse.
Un nouvel épisode lancé avant règlement pourrait créer deux autorités
sur le corps. L'attente ou le refus explicite restent des issues valides
si l'observation ou les crédits manquent. Le périmètre est le voisin
externe Volume dans Studio et ses tests directs.
[Hönig et al., progression physique observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[RFC 5531, corrélation des reçus et effet inconnu](https://www.rfc-editor.org/rfc/rfc5531.html#section-5) ·
[Phillips et Likhachev, état temporel et intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf).

### Validation et prochaine action

Relire le prototype local puis reproduire le second refus dans les
builds Studio existants. Comparer pose, heure, version, propriétaire,
preuve externe et crédits entre le refus initial, le reçu d'arrêt,
la première proposition du nouveau plan et la transition refusée.
Choisir la correction d'après cette trace et le contrat de l'hôte.

Qualifier l'arrivée après déplacement, l'annulation pendant le
règlement, le refus avec budget insuffisant et la perte d'observation.
Rejouer l'arrêt sans déplacement et les détours directs de T36.
Vérifier les cas ciblés sous Windows et Linux, puis les régressions
d'arrêt et de perte sous ASan et UBSan dans le build Linux existant.
Consigner les résultats et limites dans [docs/studio.md](docs/studio.md).
