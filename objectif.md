# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T167 — Champ de destination partagé dans les bindings

### Contexte et exigences

[T25f](docs/kernel.md#steering-fields) qualifie la table native
de destination et son suivi sur un graphe physique. T166 expose
les échantillons hôtes locaux. U02, U05, U06, U07 et U25 demandent
aussi le partage du calcul global entre corps compatibles et
l'accès à ce service depuis C et Java.

### Décisions à éprouver

Raccorder le constructeur de DestinationField et son suivi aux
propriétaires de sources physiques Ground et Volume existants.
Partager une table immuable sous quotas, avec une vue de graphe
et des révisions explicites pour décrire les actions d'origine.
Distinguer la mémoire retenue par la table de celle de cette vue.
Préserver l'épuisement complet de la source avant publication,
les coûts d'origine et l'absence de cycle à coût nul.

Une recherche par corps répéterait le parcours du graphe. Une
grille dense imposerait sa topologie et sa mémoire. Une copie
de la source dans chaque lecteur annulerait le partage demandé.
Le lecteur fournit son observation, sa localisation compatible
et ses propres crédits, puis fait préparer le mouvement du
corps courant. La consigne nulle à la destination reste distincte
du constat d'arrivée par l'autorité.
[Dijkstra](https://doi.org/10.1007/BF01386390) ·
[Treuille et al.](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf) ·
[Emerson](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf).

### Validation et prochaine action

Auditer le raccord aux sources et à la vue physique avant de
définir le transport possédé. Comparer les décisions sur graphes
dirigés avec la table native, y compris les coûts nuls et la
destination. Faire lire la même table par deux corps compatibles.
Vérifier les révisions périmées, l'absence de route, les sources
incomplètes, les quotas et les durées de vie après fermeture des
propriétaires de construction. Préparer la préférence avec le
corps observé et vérifier le refus physique. Rejouer les contrats
ciblés C++, C et Java et le paquet installé Windows/Linux x64.
