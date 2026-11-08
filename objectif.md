# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T101 — Rechercher un détour avec des transitions échantillonnées

### Contexte et exigences

U03, U07, U18 et U19–U22 demandent une recherche commune sur
des mouvements réellement exécutables, sous limites. Le
[vol Créatif T100](docs/build.md#minecraft-connected-native-flight)
admet et exécute une trace déclarée jusqu'au repos. Il ne
cherche pas l'ordre de plusieurs entrées autour d'un obstacle.
Le noyau expose déjà `MovementSource`, `MovementSearchSpace`
et le builder de séquence.

### P01 — Composer le problème de recherche dans le propriétaire existant

Vérifier le chemin complet dans le noyau avec un petit problème
3D dont l'hôte propose des transitions échantillonnées. La source
déclare les états canoniques, y compris vitesse et support, et
décrit de nouveau les actions retenues sous la même révision.
Le noyau vérifie le balayage avant d'offrir l'arête au solveur
existant, puis prépare la séquence retenue avant admission.
Conserver l'heuristique nulle tant qu'aucune borne de coût par
distance n'est garantie par les mouvements déclarés. Borner
l'énumération et les octets sous les quotas existants, sans matrice
ni copie des traces déjà immuables.

Une recherche purement géométrique suivie d'une conversion directe
pourrait choisir une arête irréalisable avec les touches ou la
dérive. Une recherche sur un espace de contrôle continu dépasse
le besoin de cette première tranche et change les garanties
de coût et de mémoire. Le résultat porte sur l'ensemble fini
des états et actions fournis par l'hôte. Le banc Paper garde
sa physique et ses données dans le module d'intégration.
[LaValle, trajectoires d'actions](https://lavalle.pl/planning/ch14.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Hart, Nilsson et Raphael, recherche sur graphe](https://doi.org/10.1109/TSSC.1968.300136)

### Critères de fin

1. Faire choisir par la recherche commune un détour en plusieurs
   mouvements échantillonnés quand l'arête directe est obstruée.
2. Repréparer les actions retenues sous la révision déclarée
   et vérifier les jonctions et l'admission dans une séquence.
3. Distinguer épuisement du graphe couvert, données manquantes,
   incohérence d'état et quotas, sans publier de commande.
4. Exécuter le contrat ciblé sous Windows et Linux x64 et
   identifier précisément la frontière de raccord Paper.

### Prochaine action

Lire les tests `MovementSearchSpace`, les propriétaires de
préparation et les limites du binding. Vérifier si la composition
native accepte déjà les modèles échantillonnés sans adaptation.
Ajouter le contrat de détour dans la famille de tests existante,
puis corriger uniquement les écarts révélés entre la recherche,
la revalidation et l'admission.
