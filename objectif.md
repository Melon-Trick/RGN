# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T49 — Réduire les reconstructions du détail glissant

### Contexte et exigences

Le [détail partagé](docs/studio.md#studio-regional-native-course)
déduplique les chargements simultanés. La carte retire le dernier
bail à la jonction. Une région déjà utilisée comme successeur peut
alors être reconstruite quand elle devient courante.
[T48](docs/studio.md#studio-rolling-regional-detail) mesure un pic
stable sur 2 et 8 passages et une attente sans détail résident.
U07 et U08 demandent de réduire le travail en conservant ces bornes.

### P01 — Mesurer puis comparer le transfert d'un bail natif

Mesurer les reconstructions et les crédits de génération de
Ground et Volume séparément des contrôles physiques. Capturer
un profil CPU opt-in dans l'arbre existant sous taille bornée.
Si les mesures confirment la reconstruction du successeur,
évaluer la conservation temporaire d'un seul détail immuable
au passage d'une fenêtre à l'autre. La même révision et le même
quota doivent couvrir ce transfert. Une attente, une annulation
ou une révision périmée rendent le détail.

Comparer à la restitution immédiate et à un cache persistant.
La restitution conserve le contrat actuel. Un cache persistant
ajouterait une politique de résidence et de rétention au-delà du
besoin. Detour motive la gestion par tuile, Gregg la lecture des
piles CPU et Google Benchmark la mesure répétée hors capture.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Gregg](https://www.brendangregg.com/flamegraphs.html) ·
[Google Benchmark](https://google.github.io/benchmark/user_guide.html#benchmark_repetitions)

### Critères de fin

1. Établir un profil et des compteurs reproductibles sur deux longueurs.
2. Mesurer le gain net sur le chargement et le pic régional. Garder
   l'optimisation uniquement si elle réduit le travail sous les plafonds.
3. Qualifier la parité physique, les quotas, la révision périmée et
   la restitution des fenêtres, y compris durant l'attente T48.
4. Rejouer les régressions directes et documenter les hypothèses du gain.

### Prochaine action

Reproduire les comptes de construction du fournisseur et isoler
les piles CPU de génération Ground sur un parcours glissant.
