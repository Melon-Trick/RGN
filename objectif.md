# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T78 — Reprendre un long trajet après une édition du monde physique

### Contexte et exigences

U05, U07, U08 et U18 demandent la reprise sur de longs trajets sous des
quotas explicites et un noyau commun. [T77](docs/build.md#minecraft-ground-resumption-after-reopening)
qualifie une reprise locale après réouverture sous une nouvelle révision
physique. La [reprise régionale](docs/kernel.md#regional-stop-replanning)
peut sélectionner un autre suffixe et libérer l'ancien détail, mais
exige encore une observation dans la révision physique du reçu d'arrêt.

### P01 — Raccorder le même arrêt à une nouvelle vue régionale

Auditer les propriétaires de réparation et de raffinement existants.
Utiliser la preuve de T77 pour qualifier le même corps libre et le même
état complet sous la nouvelle révision. Exiger un connecteur explicite
effectivement préparé dans le monde courant avant d'admettre le suffixe.
Garder la destination abstraite, la vérification des versions, le
propriétaire unique et la provenance du nouveau trajet. La vue régionale
est construite pour la nouvelle révision avec un grant explicite.
L'ancien effet doit rester résolu et le détail retiré doit rester libéré.

Accepter un nouveau monde sans observation fraîche ou reprendre
l'ancienne vue sous sa révision périmée casserait ces garanties. Charger
un graphe physique global ferait dépendre la résidence de la longueur
du trajet. Réutiliser le raffinement par fenêtres et limiter ce lot
aux trajectoires dont le raccord est physiquement vérifiable.
[Botea, Müller et Schaeffer, abstraction et raffinement régional](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord d'états complets](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[LaValle, observation et retour d'état](https://lavalle.pl/planning/ch8.pdf)

### Critères de fin

1. Qualifier la reprise Ground et Volume après adoption de la nouvelle
   révision physique. Vérifier le raccord et l'arrivée au but initial.
2. Refuser un résultat incertain, une observation périmée ou un
   raccord invalide sans charger inutilement de détail ni prendre
   l'autorité. Vérifier les régressions dans une même révision.
3. Sur 4 et 12 régions, vérifier les quotas, les pics de résidence
   et la libération des fenêtres pendant le suffixe repris.
4. Rejouer les cas régionaux ciblés et les régressions locales de
   reprise sur Windows et Linux x64.

### Prochaine action

Tracer l'usage de l'observation dans le raffinement, la préparation et
l'admission régionales. Étendre les cas existants de reprise pour
observer une révision physique nouvelle sans réintroduire de fenêtre
de l'autorité précédente.
