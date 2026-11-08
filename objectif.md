# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T115 — Charger le détail régional depuis Ground et Volume en C et Java

### Contexte et exigences

U07, U08 et U19 demandent une navigation distante et sobre à partir des
données de l'hôte. Le [binding régional](docs/build.md#java-regional-continuation)
enchaîne déjà les fenêtres sous une autorité. Il charge des graphes locaux
déclaratifs que l'hôte a préparés. Le noyau sait déjà produire les sources
locales Ground et Volume à partir de géométries bornées, comme le montre le
[banc régional natif](docs/kernel.md#native-regional-rolling).

### P01 — Composer les providers natifs dans le chargement régional

Réutiliser les entrées Ground et Volume et les builders natifs derrière
le chargement d'une région révisée. Les sources, leur géométrie et les
données dont elles dépendent restent possédées par la fenêtre. Leurs
allocations et conversions passent par le plafond du chargement. Les
ancres du port conservent leur identité locale, leur état complet et leur
repère. Les deux types de région restent raccordables au même monde et à
la même autorité, avec la physique et les permissions de l'hôte.

Convertir le résultat des builders en un graphe exhaustif côté Java
coûterait davantage de mémoire et dupliquerait la génération des
propositions. Préconstruire toutes les régions ferait dépendre la
résidence de la distance. Les graphes déclaratifs restent utilisables
pour les hôtes qui possèdent déjà leur détail. Le raccord porte sur le
chargement des fenêtres et laisse le recalcul du guide à son propriétaire.
[Detour, tuiles et références locales](https://recastnav.com/DetourNavMesh_8h_source.html) ·
[Museth, VDB et structure creuse](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[OpenJDK, frontières de mémoire étrangère](https://openjdk.org/jeps/454).

### P02 — Emprunter les entrées et conserver les sources natives

Le chargement reçoit exactement un descripteur Ground ou Volume pour la
révision demandée. Les tableaux et callbacks de construction sont empruntés
jusqu'au prochain chargement ou au retour. Ground conserve un adaptateur
de révision après avoir échantillonné le maillage. Volume ne conserve pas
le callback de classification. La fenêtre garde la géométrie et la source
ensemble. Leurs données variables et les conversions utilisent la ressource
de la fenêtre. Les modèles immuables peuvent survivre aux sources et gardent
leur propriété indépendante. Le plafond de transfert borne leur nombre.
Ce choix garde les ancres Ground dans l'ordre fourni et les deux ancres
Volume sous les identités du builder. Les repères sont contrôlés par le
raccord natif. Voir les trois sources de P01.

### Critères de fin

1. Les bindings chargent à la demande une région Ground depuis sa géométrie
   et une région Volume depuis les requêtes de classification de l'hôte,
   via les builders natifs et le plafond de la fenêtre.
2. Les ancres, transformations et ports régionaux sont validés par le
   raccord existant. Les données manquantes, périmées ou trop coûteuses
   restent distinguées, avec restitution du détail après refus.
3. Qualifier au moins un parcours Ground et un parcours Volume à plusieurs
   régions, avec reprise du transfert sous la même autorité et reçu final.
   Vérifier que la résidence est bornée indépendamment de la longueur.
4. Rejouer les contrats directs et documenter les durées de vie et les
   limites des deux providers dans le binding.

### Prochaine action

Les quatre critères sont vérifiés dans les
[contrats des providers régionaux](docs/build.md#java-regional-geometry).
Commiter et passer au renouvellement du permis de continuation.
