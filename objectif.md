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

### Critères de fin

1. Observer l'arrivée au même but après une route bloquée par un voisin
   indépendant, avec le nouveau trajet admis à partir de l'état réel.
2. Exercer l'absence de détour, le signal périmé et le reçu inconnu, et
   vérifier la protection et l'absence d'effet non autorisé.
3. Comparer travail, mémoire et progression observée avec le passage
   direct, puis rejouer les régressions de reprise et d'évitement.

### Prochaine action

Tracer le scénario de conflit avant effet et le repli après engagement
dans les contrôles Volume. Identifier la preuve datée disponible à
chaque frontière et le point où un candidat alternatif peut réutiliser
le builder et les grants du parcours.
