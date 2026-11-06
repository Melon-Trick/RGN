# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24k — Montrer le steering local dans la fenêtre Studio

### Contexte et exigences

U02, U06, U09, U16–U17 et U19 demandent des parcours Studio qui
exercent le moteur natif et montrent le mouvement observé.
Le [banc de forces](docs/studio.md#local-force-steering) qualifie
la translation locale au sol et en volume, sous la même autorité,
avec un voisin indépendant. La fenêtre Studio possède déjà des
scénarios de passage et de [perte d'observation](docs/studio.md#external-volume-desktop).
Ce nouveau parcours doit être visible, reproductible et séparé
des consommateurs de production. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend toujours
l'acceptation de l'EULA.

### P01 — Utiliser les observations de l'hôte de forces dans le parcours

Auditer les points d'entrée des scénarios et du rendu existants.
Faire apparaître une cible modifiée et un voisin indépendant sur
les parcours de translation qualifiés. L'état affiché vient des
reçus et observations physiques. La perte d'échantillon conserve
le repli tant que sa preuve reste valide. Le statut de révocation
et celui d'un arrêt observé restent distincts. Les réglages du
parcours et les sorties de développement restent explicites et bornés.

Une animation construite depuis les positions de préférence
masquerait les refus ou les écarts de locomotion. Un second
contrôleur dans la vue pourrait concurrencer le propriétaire
physique. Réutiliser le chemin de commande validé et garder
la visualisation comme consommateur de l'observation.
[Fox, Burgard et Thrun, commande réalisable et arrêt](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Mayne et al., réobservation à horizon glissant](https://experts.illinois.edu/en/publications/constrained-model-predictive-control-stability-and-optimality/) ·
[LaValle, modèles et contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Lancer depuis Studio les parcours locaux au sol et en volume
   avec une cible qui change et un voisin indépendant.
2. Observer la même autorité entre les phases et le rendu du corps
   dans son état réellement intégré.
3. Reproduire la perte d'observation et le freinage, avec un
   diagnostic distinct lorsque la preuve est révoquée.
4. Vérifier les scénarios graphiques et leurs régressions
   directes sur les builds Studio disponibles.
5. Documenter la reproduction, les résultats et les limites
   dans la documentation Studio.

### Prochaine action

Repérer le chemin de commande et de publication des scénarios
Volume existants. Déterminer où raccorder le banc de forces
local sans dupliquer la boucle d'exécution.
