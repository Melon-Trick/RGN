# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T43 — Reprendre après la fermeture d'un passage régional coordonné

### Contexte et exigences

Le [parcours T42](docs/studio.md#studio-regional-ground-course)
enchaîne des passages coordonnés avec détail Ground partagé. Son
[repli](docs/studio.md#studio-regional-pair-fallback) peut régler
les arrêts des deux corps. Le [recalcul natif T28d](docs/kernel.md#regional-stop-replanning)
reprend un itinéraire individuel depuis un arrêt confirmé. U02,
U03, U07 et U08 demandent de composer la reprise des deux corps
avec le calendrier et le détail régional sous quotas.

### P01 — Invalider le port puis reconstruire le suffixe coordonné

Commencer par la fermeture explicite d'un port dans la topologie,
avec une couverture physique qui permet encore l'arrêt. Le nouveau
plan part des états arrêtés observés, garde les deux destinations
et repasse par l'admission commune. L'exécution en cours conserve
son identité et ses protections jusqu'au règlement des reçus.
Le préfixe confirmé demeure distinct des nouveaux suffixes.

Comparer une recherche bornée dans la nouvelle topologie au
réemploi incrémental quand les identités sont stables. Une mise à
jour locale du raster renseigne le planning et ne prouve pas le
mouvement de raccord. Éviter un calendrier de remplacement tant
que l'un des reçus d'arrêt reste inconnu. D* Lite guide le choix
du départ et la réutilisation des résultats, Detour la durée de
vie du détail et Hönig et al. la coordination des exécutions
avec observations et dépendances explicites. Les quotas déjà
engagés continuent à s'appliquer sur les deux suffixes.
[Koenig et Likhachev](https://publications.ri.cmu.edu/d-lite) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Conserver la preuve d'itinéraire et les quotas distincts

Studio résout actuellement les étapes puis construit directement
leurs plans régionaux. Le départ arrêté du noyau appartient au
raffinement qui vérifie aussi la révision de la topologie. Raccorder
les passages existants à ce raffinement avant de lui confier les
deux arrêts. Il accepte la ressource des fenêtres séparément de
celle de la recherche. La fenêtre en préparation garde son bail
et sa mesure jusqu'au transfert ou au refus.

Un quota unique changerait la pression exercée par la recherche
sur la résidence régionale. Un départ arrêté ajouté directement
à la construction d'une fenêtre perdrait la preuve du suffixe.
Le choix reprend les trois références de P01 pour la durée de
vie des tuiles, l'invalidation des plans et le maintien des
autorisations pendant les reçus. Le corpus T42 vérifie la parité
de résidence et T28d exerce la séparation des ressources.

### P03 — Rechercher un suffixe depuis les deux reçus d'arrêt

La fermeture du port change la topologie pendant que la couverture
physique permet encore le freinage. Garder les deux exécutions jusqu'à
validation des départs arrêtés. Le port alternatif possède une ancre
physique déclarée par l'hôte et un identifiant d'action distinct.
L'entrée de la région révisée part de l'état arrêté observé. Les
détails raster ou Volume restent partagés par révision physique.

Repartir d'une recherche bornée quand une ancre change de sens.
D* Lite peut réutiliser les coûts si les identités et les transitions
restent stables. Le corpus reconstruit ses ancres à la reprise et
conserve uniquement le préfixe confirmé, sous les mêmes crédits.
Detour sépare la validité du corridor de celle du détail, et Hönig
et al. motivent le maintien des protections jusqu'au reçu des deux
corps. Références indépendantes en P01.

### Critères de fin

1. Ground et Volume règlent l'arrêt commun, prennent un passage
   alternatif et atteignent les deux buts depuis les états observés.
2. Un reçu retardé garde les protections. Une nouvelle révision
   invalide le suffixe avant publication. Un refus de couverture
   ou l'absence de route laisse un résultat explicite.
3. Les budgets cumulés, le pic régional et les résumés sont
   distingués. Rejouer les régressions T42 et le départ arrêté T28d.

### Prochaine action

Les [résultats de fermeture](docs/studio.md#studio-regional-closure)
couvrent la reprise Ground et Volume, le reçu retardé, le refus
sans port et la révision devenue périmée. Vérifier les contrôles
de style puis ouvrir le lot de coordination simultanée régionale.
