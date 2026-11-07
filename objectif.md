# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T36 — Reprendre le trajet après un blocage par un voisin indépendant

### Contexte et exigences

Le [banc Volume](docs/studio.md#external-volume-desktop) exécute un passage,
refuse un conflit avant le premier effet et règle l'arrêt après perte de
signal. Le voisin intervient à l'admission. La recherche prépare son
détour avec la seule géométrie statique. La
[reprise du guide](docs/kernel.md#stop-replanning) dispose déjà d'un départ
observé, de révisions et d'une autorité unique. U02, U07 et U08 demandent
une composition multi-agent bornée qui conserve la destination distante.

### P01 — Séparer le blocage temporaire de la fermeture d'un passage

Auditer l'instant du refus, l'état physique réellement disponible et la
durée de validité de la borne du voisin dans SceneJourney. Distinguer le
départ confirmé sans effet, l'arrêt confirmé après mouvement et la
commande à effet inconnu. Le dernier cas garde la protection et passe
par le règlement existant. Une tentative suivante part d'une observation
valide et conserve le but ainsi que les crédits restants. Le voisin
indépendant conserve sa borne entière et l'admission vérifie le balayage
au moment de la commande.

Comparer un détour local proposé par le graphe existant, une attente
bornée avec observation fraîche et la planification par intervalles
sûrs. Les intervalles exigent une couverture temporelle qui dépasse un
échantillon instantané. Une réparation incrémentale convient aux
changements canoniques du graphe. Un refus d'admission à une heure donnée
reste lié à cette observation et à cet horizon. Les premières mesures
doivent déterminer le plus petit raccord réutilisable dans l'autorité et
le registre existants.
[ORCA, hypothèses de réciprocité](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Koenig et Likhachev, D* Lite](https://publications.ri.cmu.edu/d-lite) ·
[Phillips et Likhachev, SIPP](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

### P02 — Écarter un départ refusé sans effet, sous la même observation

L'hôte peut refuser le premier ordre après contrôle du balayage et du
maintien terminal. Il lie ce refus à l'identité de commande et à la
révision de la borne externe. Après règlement, SceneJourney vérifie la
pose au repos, la version, l'horloge et la fraîcheur de l'observation.
Une vue de recherche écarte le mouvement refusé à ce départ précis.
Elle réutilise le provider Volume, la destination, le builder et les
grants restants. L'hôte vérifie de nouveau chaque commande du détour.

Ce raccord opté effectue une seule recherche de reprise par intention.
Il retient O(1) données et ne modifie ni le graphe ni la géométrie.
Le refus concerne un mouvement à un instant donné. Une recherche après
arrêt et changement d'instant devra obtenir une preuve fraîche, et le
règlement d'une commande inconnue reste préalable à toute reprise.
Une attente nécessite sa propre couverture physique. Un solveur espace
temps nécessite une prévision bornée pour ses intervalles.
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Koenig et Likhachev, départ mobile et réparation](https://publications.ri.cmu.edu/d-lite) ·
[ORCA, séparation et réciprocité](https://gamma-web.iacs.umd.edu/ORCA/)
[Dellin et Srinivasa, sélection et validation des arcs](https://arxiv.org/abs/1603.03490)

### P03 — Réconcilier l'arrêt avant de remplacer une route engagée

Une transition refusée conserve l'autorité précédente. Le conducteur
attend le reçu d'arrêt appliqué, avec un propriétaire libéré et une
nouvelle version. Le refus peut suivre cet arrêt si le corps, sa pose
au repos, la scène, l'horloge et la borne du voisin correspondent encore.
Un changement de pose ou d'heure écarte cette preuve et laisse l'arrêt
confirmé. Le nouvel itinéraire garde le but et les grants de l'intention.
Une annulation explicite retire la possibilité de reprise automatique.

Cette preuve O(1) ne contient aucune trajectoire copiée. L'arrêt de la
phase en cours et la validation du nouveau balayage restent des effets
distincts, réglés par les mêmes propriétaires et leurs reçus. Le chemin
alternatif reste soumis aux contrôles de chaque phase, y compris après
ce premier départ. Une nouvelle preuve temporelle devient nécessaire
si le freinage change l'état du départ.
[Hönig et al., exécution fondée sur la progression observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Phillips et Likhachev, validité temporelle des intervalles](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Dellin et Srinivasa, validation des arcs](https://arxiv.org/abs/1603.03490)

### Critères de fin

1. Observer l'arrivée au même but après une route bloquée par un voisin
   indépendant, avec le nouveau trajet admis à partir de l'état réel.
2. Exercer l'absence de détour, le signal périmé et le reçu inconnu, et
   vérifier la protection et l'absence d'effet non autorisé.
3. Comparer travail, mémoire et progression observée avec le passage
   direct, puis rejouer les régressions de reprise et d'évitement.

### Prochaine action

Le [départ sans effet T36a](docs/studio.md#external-departure-detour)
réutilise le builder et les grants. Raccorder ensuite le refus d'une
transition après un préfixe appliqué. Quand le corps est au repos,
`ForceHost::safetyTick` valide le maintien puis publie l'arrêt sans
avancer l'horloge. Vérifier ce cas et la validité de la borne après
libération. Un arrêt qui change l'heure ou l'état exige une preuve
adaptée au nouveau départ. Exercer le reçu d'arrêt inconnu dans ce
raccord avant de conclure T36.
