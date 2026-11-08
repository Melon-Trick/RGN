# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T146 — Session révisable mixte Ground et Volume

### Contexte et exigences

U19, U22 et U25 demandent un builder commun, des mouvements hôtes
déclarés et un contrôle comparable depuis C++ et Java. Le [plan mixte
statique](docs/build.md#mixed-navigation-profile) traverse Ground et
Volume sous une autorité. Les [sessions révisables par domaine](docs/build.md#incremental-navigation-profile)
réparent déjà leur graphe sous quotas. Il manque un contrat révisable
qui conserve les passages entre domaines et la même autorité.

### Décisions à éprouver

Auditer les sources mixtes et révisables existantes. Vérifier si les
identités de ports, de liaisons et d'états canoniques suffisent à
construire une vue dirigée commune sous les quotas de la
[famille incrémentale](docs/kernel.md#incremental-family). L'hypothèse
à éprouver est de changer explicitement les liaisons concernées,
puis de réutiliser la session et les contrôles de mouvement existants.
Une refonte de géométrie sans correspondance stable demande un
redémarrage explicite.

Comparer cette vue commune à la réparation indépendante de chaque
domaine et à une recherche statique complète. Des réparations locales
isolées peuvent rater un détour qui change de domaine. Une recherche
complète reste une référence de coût et un redémarrage explicite.
Aucune de ces approches ne dispense de valider les transitions et
leurs mouvements dans le monde courant.

[Koenig et Likhachev, D* Lite et révisions d'arcs](https://www.cs.cmu.edu/~motionplanning/papers/sbp_papers/integrated3/koenig_dstarlite_aaai02b.pdf) ·
[Detour, liaisons traversables définies par l'hôte](https://recastnav.com/structdtOffMeshConnection.html) ·
[LaValle, composition de trajectoires sous contraintes](https://lavalle.pl/planning/ch14.pdf).

### Validation et prochaine action

Identifier la plus petite source mixte réutilisable et consigner les
invariants de repère, d'identité et de ressources avant l'implémentation.
Éprouver en C++ un trajet sol–volume–sol, la fermeture d'un passage avec
détour entre domaines, la réouverture et le refus d'une révision sans
correspondance. Comparer le coût réparé à une recherche fraîche et
vérifier la séparation du snapshot de planning, du monde courant et de
l'autorité observée avant le raccord Java.

### Premier lot natif

`JoinedMovementSource` possède déjà le transport rigide et les IDs
par port. Ses liaisons sortantes portent l'ordinal de leur table
immuable. La session existante répare un changement de validation
physique en gardant une source canonique. Ajouter la présence et
l'énumération entrante au join, avec un index inverse facultatif
trié par cible puis ordinal. Un propriétaire de source fournit et
conserve l'index avec la table, sous ses propres quotas. Le join
vérifie sa permutation sans stockage de travail et ne construit
aucun cache par agent. Un appel entrant garde l'orientation et
l'action originales. Le chemin statique conserve sa table seule.

Une fermeture ou réouverture change le snapshot de validation.
L'hôte annonce les deux extrémités de chaque arc affecté. Les
liaisons, repères et IDs canoniques de la source restent identiques.
Remesher ou réordonner la table des passages exige une nouvelle
source et un redémarrage. La suppression des arcs de recherche
résulte du refus physique, même si leurs propositions restent
présentes dans la source. Cette tranche compare une session native
au solveur frais avant de raccorder le profil C et Java.

### Raccord du profil

Réutiliser la construction mixte qui résout déjà les rôles Ground,
Volume et transferts du catalogue. Le chemin de session fournit
l'index entrant et le profil de réparation au propriétaire
`NavigationSession` existant. Les sources et leurs données de
génération restent liées à l'ouverture. Les mises à jour remplacent
le validateur de planning, et le monde d'exécution reste indépendant.
Exposer aux appelants les IDs canoniques exacts des extrémités des
transferts. Les IDs composés sont clairsemés et la plage dense des
sessions Ground ne les représente pas.

Qualifier l'ouverture C et Java, les changements de validation
et la protection des reçus. Pour le banc à deux transferts,
une fermeture sans autre liaison doit donner une absence de route.
Le détour entre deux départs est couvert par le banc natif.

L'ouverture renvoie les deux paires orientées avec la révision de
source. Elle utilise le même transport de réparation que Ground
et Volume et conserve la paire d'ancres existante du profil mixte.
Le sampler et le classificateur sont empruntés à l'ouverture.
Le validateur et la pose de planning vivent avec leur snapshot,
tandis que les callbacks du monde courant vivent avec la session.
Le binding Java conserve ces durées via les arènes du propriétaire
de session. [OpenJDK FFM et durée de vie des arènes](https://openjdk.org/jeps/454).
