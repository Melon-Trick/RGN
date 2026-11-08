# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T117 — Repartir d'un arrêt régional observé en C et Java

### Contexte et exigences

Le [renouvellement T116](docs/build.md#java-regional-renewal) conserve
l'autorité si le corps peut rejoindre la première phase entrante. Le refus
peut demander un arrêt. Le [noyau de reprise régionale](docs/kernel.md#regional-stop-replanning)
sait qualifier un nouveau guide vers le même but et le raccord depuis l'état
arrêté. Le [cas d'un monde édité](docs/kernel.md#regional-resumption-after-world-edit)
demande une observation fraîche et une validation dans le nouveau monde.
Le binding doit relier ces opérations pour couvrir U04, U07 et U08.

### P01 — Lier le départ au reçu et au but abstrait

Tracer l'identité de destination du guide jusque dans le plan régional.
Utiliser le reçu d'arrêt de l'autorité précédente comme preuve de départ.
Vérifier le nouvel ancrage et conserver le but d'origine. Après un arrêt hors
ancre, l'hôte fournit la déclaration du raccord et le noyau valide le corps
dans le monde courant. La nouvelle autorité est admise explicitement et
confirme l'observation avant sa première commande. Les crédits de cette
nouvelle recherche et de ce plan sont explicites. La preuve d'arrêt doit
rester utilisable après restitution des fenêtres précédentes.

Projeter l'état arrêté effacerait l'écart physique. Retenir le guide entier
dans le plan pour prouver la destination ferait croître sa résidence. Retenir
un identifiant stable du but et l'observation réglée maintient une preuve
locale. Une édition du monde demande une révision fraîche et un raccord
physique déjà prévu par le noyau.
[Botea et al., guide et raffinement local](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Koenig et Likhachev, recalcul depuis le départ courant](https://publications.ri.cmu.edu/d-lite) ·
[OMPL, validation du raccord](https://ompl.kavrakilab.org/stateValidation.html).

### P02 — Partager la validation native avec les guides du binding

Un plan régional retient le propriétaire de topologie et l'identifiant
du but, sans copie du guide. Le nouveau guide doit porter le même but
et le même corps. L'arrêt est lu depuis l'autorité précédente, qui reste
empruntée le temps de créer le plan. Le builder valide l'observation avant
le chargement, puis réutilise le raccord physique et les gardes d'admission
du chemin natif. Le binding choisit le fournisseur, conserve ses grants
explicites et réutilise les deux transports de détail. Une nouvelle
recherche implicite doublerait le travail de recherche. Voir les sources de P01.

### Critères de fin

1. C et Java peuvent lire le reçu d'arrêt confirmé et raffiner un nouveau
   guide vers le but initial. Le reçu incertain, un autre corps, un autre
   but et une observation périmée sont refusés avant chargement.
2. L'ancre exacte et le départ hors ancre empruntent le constructeur natif
   avec leurs quotas. Le cas d'un monde édité valide le raccord dans sa
   nouvelle révision. L'admission contrôle l'identité et la fraîcheur.
3. Qualifier Ground et Volume avec arrêt observé, départ et arrivée au but.
   Vérifier un refus physique du raccord et la restitution du détail.
4. Rejouer les contrats directs et les bancs natifs de reprise ciblés.
   Documenter les frontières de durée de vie et de grant.

### Prochaine action

Les quatre critères sont vérifiés dans le
[contrat de départ régional](docs/build.md#java-regional-restart).
Commiter et passer au recalcul explicite après échec d'un port.
