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

### Raccord retenu après audit

Le service C++ existe déjà : `buildDestinationField` consomme
`MovementSearchGraph`, dont les sources Ground/Volume énumèrent les arcs
entrants. Le transport possède ensemble géométrie, sampler, modèles,
source, vue physique et table ; il appelle ces services publics sans
réimplémenter leur recherche. Des handles copiés partagent ce propriétaire.
Leurs appels restent sur le thread propriétaire, sans réentrance. Les
callbacks hôtes vivent jusqu'au dernier handle ; Java doit retenir leur arena.

Les révisions source/graphe sont distinctes du monde. La destination est
l'ancre terminale canonique, sans projection implicite. L'hôte localise
explicitement chaque corps compatible ; le transport expose aussi l'état
canonique et la décision originale pour l'inspection. Une observation
actuelle et un budget par lecture produisent une préférence de vitesse,
pas une admission. La physique du lecteur reste à préparer séparément.
Le transport ne certifie pas la compatibilité de profils arbitraires.

Table, source et géométrie rapportent leurs octets séparément, avec
contrôles fixes identifiables et quotas de construction existants. Les
conversions temporaires sont bornées avant décodage. Une nouvelle API
native de planning ou une copie de graphe ferait double emploi ici.
Treuille motive le partage pour des buts communs ; Emerson distingue les
types de mouvement. Leurs modèles continus/grilles ne remplacent pas notre
graphe physique dirigé. Dijkstra motive le parcours inverse existant.
Les trois sources ci-dessus ont été revérifiées le 8 novembre ; Dijkstra
n'est accessible ici qu'en notice éditeur, pas en texte intégral. Ce
raccord ne change pas l'algorithme natif déjà qualifié T25f.

### Validation et prochaine action

Le [raccord C](docs/build.md#shared-destination-field-transport) est implémenté
avec les services natifs, dans transport/destination_field.cpp et son contrat
C à cinq catégories. Sept CTests de transport passent sur Windows/Linux x64,
ainsi que le contrat natif movement-graph-flow-field sur les deux OS.
Le formateur 22.1.8 passe et l'audit de nommage ciblé est sans diagnostic.
La tâche T167 reste ouverte.

Raccorder maintenant la façade Java à ces entrées natives. Réutiliser les
conversions GroundWire/VolumeWire et les callbacks existants. Plusieurs handles
Java doivent conserver la même arena de callbacks jusqu'à leur dernière
fermeture, avec accès propriétaire et garde commune contre la réentrance.
Ne pas recopier la géométrie, le graphe ou la recherche dans chaque lecteur.
Exposer les décisions, états, révisions et compteurs sans inférer la
compatibilité physique des profils ni la localisation depuis une position.

Qualifier le raccord complet C++/C/Java : décisions dirigées à coûts nuls,
racine, deux corps compatibles, observations/mondes périmés, absence de route,
source incomplète, quotas, fermeture des propriétaires et conservation des
callbacks. Faire préparer la préférence du champ avec le corps réellement
observé et vérifier un refus physique propre au lecteur. Régénérer FFM depuis
le même en-tête et vérifier les paquets installés sur Windows/Linux x64.
Ce lot ne clôt pas à lui seul le backlog produit.
