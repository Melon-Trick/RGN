# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18c : Ground physique sur plusieurs niveaux

### Contexte et exigences

U18–U21 demandent que les mondes avec relief et niveaux partagent
la recherche et la préparation physique. [T18b](docs/studio.md#studio-compound-journeys)
qualifie le corps composé en translation dans les parcours Ground
coplanaires et Volume de Studio. Ground expose des repères cardinaux
et une topologie avec hauteur. Les essais de construction et de
connexité existent. Ils ne suffisent pas à qualifier la distinction
des niveaux et leurs transitions physiques sous une autorité unique.

### Travail et critères de fin

1. Auditer GroundFrame, la localisation dans le maillage et les
   états du sampler. Sur deux supports superposés, les positions
   de référence, les identités de support et la topologie doivent
   rester distinctes. Aucune projection implicite ne doit sélectionner
   le mauvais étage. Comparer la couche par état, le plus proche
   voisin en 3D et un adaptateur topologique explicite.
2. Exercer les parcours natifs avec des étages qui se recouvrent en
   projection. Un mouvement sans capacité verticale doit refuser le
   transfert. Un mouvement fourni par l'hôte doit pouvoir proposer
   une liaison avec contacts, vitesses et balayage vérifiés, sous
   le même builder et l'autorité observée existante.
3. Vérifier le relief et le franchissement sous limites de profil.
   Qualifier un repère translaté et un axe vertical distinct, avec
   position, vitesse et gravité converties dans le même repère. Les
   limites du modèle et celles du provider doivent être observables
   séparément.
4. Exercer trois à cinq catégories ciblées, incluant les supports
   superposés, le transfert physique, le relief, le repère et les
   refus ou ressources. Vérifier les régressions Ground directes
   et consigner les limites de la qualification. Garder le noyau
   indépendant du Studio et de la physique Minecraft.

### Sources à confronter

[Recast/Detour](https://github.com/recastnavigation/recastnavigation)
pour la génération Ground et les couches de hauteur,
[OMPL State Validity Checking](https://ompl.kavrakilab.org/stateValidation.html)
pour la séparation entre espace d'états et validité du mouvement,
et [LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf) pour la
couverture continue d'une transition. Les preuves locales existantes
sont dans [Ground public](docs/kernel.md#ground-public-t08) et le
[backlog des dimensions](remaining.md).

### Prochaine action

Repérer ce que prouvent déjà les fixtures de maillage sur le
franchissement et la superposition. Construire un premier corpus
reproductible à deux supports ayant la même projection horizontale,
avec ancres distinctes et contrôle physique indépendant du maillage.
