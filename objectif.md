# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T42 — Qualifier les passages régionaux coordonnés Ground

### Contexte et exigences

Les [fenêtres T41](docs/studio.md#studio-rolling-coordination) bornent
la recherche du calendrier sur des routes déjà préparées. Le
[parcours régional T34b](docs/studio.md#studio-regional-native-course)
partage des détails Volume chargés à la demande entre deux corps.
Le [parcours Ground T37](docs/studio.md#coordinated-ground-desktop)
qualifie les contacts horizontaux dans le conducteur local. U02, U07
et U08 demandent maintenant de composer les passages régionaux et les
contacts Ground sous une résidence bornée. Le détail, les résumés et
les reçus doivent garder leur cycle de vie actuel.

### P01 — Raccorder le provider Ground au transfert existant

Auditer le fournisseur de détails de T34b et les gardes physiques
du transfert à deux corps. Comparer un détail Ground partagé à
deux constructions par corps. Le partage est possible pour une
géométrie et un profil de raster communs. Les ancres, les corps
et les permissions restent propres à chaque requête. Conserver
les propriétaires d'exécution et le règlement des permis régional
et coordonné sur le même reçu.

Les gardes qui supposent le vol doivent être remplacées au point où
l'hôte peut prouver des appuis continus et une séparation sur la
trajectoire réellement appliquée. La première qualification couvre
des supports coplanaires et des jonctions au repos. Detour motive
les détails en tuiles, OMPL la validation séparée de chaque mouvement
et Hönig et al. le règlement observé avant libération des protections.
Ces sources guident la composition et ne remplacent pas les preuves
de corps et de contact.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Distinguer le repos en appui du repos libre

Les quatre contrôles Volume de référence passent. Le transfert exige
actuellement l'absence d'appui, y compris pour le corps qui attend.
Le repos Ground doit conserver un appui identifié et le programme
doit exiger son contrôle continu. La vérification du mouvement
réel et la preuve de séparation restent deux contrôles distincts.
Un seuil spatial unique ou le seul résultat du raster ne prouvent
ni le repos ni le balayage du corps. Les contacts mixtes et les
transitions à impulsion restent hors du transfert coordonné.

Le fournisseur conserve deux baux de détail immuable pour le domaine
choisi. Les boîtes sont intersectées avec la région avant le raster
Ground. La scène complète reste accessible à l'oracle physique.
Les deux acteurs partagent le raster et les solides immuables, puis
construisent chacun leurs ancres et leur source. Les choix s'appuient
sur les trois sources de P01, respectivement pour le découpage,
la validation indépendante et le transfert observé.

### P03 — Conserver la recherche locale entre deux frames

Le test Ground montre que la recherche d'un passage reste en cours
après la première tranche d'expansions. Conserver une seule requête
locale et son bail jusqu'à sa réponse, dans le même conducteur et
sous les mêmes crédits. Augmenter la tranche aurait seulement repoussé
le problème. La mémoire des fenêtres inclut la fenêtre en préparation
et la scène Studio ne préconstruit plus le maillage complet pour ce
scénario. Detour, OMPL et Hönig et al. (P01) guident respectivement
la durée de vie du détail, la séparation entre recherche et validation
et l'ouverture du mouvement après les preuves et reçus nécessaires.

Le premier tracé au sol ne laissait aucune permutation certifiable
avec l'enveloppe conservatrice des corps Ground. Les jonctions de
la scène d'essai sont placées pour laisser une marge géométrique
vérifiable, tout en conservant le croisement des deux itinéraires,
le gabarit d'origine et les contrôles de séparation existants.

### Critères de fin

1. Deux corps Ground règlent plusieurs passages régionaux sous
   forces avec appuis observés, séparation et arrivée confirmée.
2. Exercer un reçu inconnu et un refus de support ou de quota.
   Vérifier la conservation des baux pendant le règlement et leur
   restitution à l'arrivée ou à l'arrêt confirmé.
3. Mesurer séparément le pic de détail et de fenêtres ainsi que la
   résidence des résumés sur deux longueurs. Rejouer les contrats
   directs de transfert Volume et de coordination Ground.

### Prochaine action

Les [résultats T42](docs/studio.md#studio-regional-ground-course)
documentent le corpus et les limites. Vérifier le nommage puis
remplacer cette tâche par la reprise régionale coordonnée.
