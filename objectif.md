# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16h : enchaînement du steering orienté

### Contexte et exigences

U06 demande des axes combinables et réutilisables. [D66 et D67](docs/kernel.md#steering-multi-axis)
qualifient distance, tangente et cap, puis la réalisation physique
sur une phase locale. Le suivi d'un guide admet déjà une nouvelle
phase depuis l'observation réelle sous la même autorité, mais ses
jonctions verrouillent l'identité d'état hôte. Une suite orientée
doit conserver cette protection aux événements obligatoires tout
en autorisant les changements de pose que le modèle peut réaliser.

Le premier scénario est un déplacement circulaire autour d'une
cible, avec distance et visée régulées pendant plusieurs phases.
Il réutilise les stratégies existantes. L'état durable est isolé
par corps, avec des crédits et une mémoire bornés. Une composition
refusée ne change ni le plan ni l'autorité physique.

### Travail et critères de fin

1. Auditer les jonctions et permissions dans `MovementPhasePolicy`,
   la préparation commune et `PathFollowingBuilder`. Comparer une
   extension bornée d'admission, un raccord aux extrémités déclarées
   par l'hôte et l'enchaînement de commandes locales. Mesurer l'effet
   sur les états de recherche et les durées de vie. S'appuyer sur
   Reynolds (séparation steering/locomotion), Shoemake (continuité
   des rotations) et LaValle (couverture continue de chaque phase)
   dans le [catalogue de sources](docs/research/refoundation_sources.md).
   Vérifier les sources primaires pour le suivi circulaire discret
   et la stabilité avant de fixer la loi de composition.
2. Définir les jonctions où l'orientation peut changer, la continuité
   des vitesses, la fraîcheur des observations et la sortie en cas
   d'impossibilité. Les contacts et événements verrouillés conservent
   leur sens. Réutiliser la validation orientée avant chaque
   commande et la même autorité jusqu'à l'arrêt observé.
3. Qualifier trois à cinq catégories ciblées, dont la continuité
   de l'autorité sur plusieurs phases, la distance et la visée
   réellement observées au sol et en volume, les refus de collision
   ou de jonction, les observations périmées et les quotas.
   Consigner l'erreur mesurée et les hypothèses. Mettre le
   [catalogue](docs/steering_coverage.csv) à jour pour la seule
   recette démontrée, et livrer par lots.

### Prochaine action

**D69 — Parcours circulaire avec suivi orienté.** Le
[raccord D68](docs/kernel.md#steering-guide-junctions) conserve la même
autorité et la pose finale sur trois phases orientées. Il valide chaque
balayage depuis la pose observée. Les essais D68 gardent le centre fixe.

Construire la politique C++ de suivi qui transforme des observations
fraîches en cibles D68 avec le registre et les limites du profil.
Réutiliser les autorisations de modèles et les jonctions fixes du
builder existant. Comparer une cible fournie par phase à une requête
hôte dans le contexte de phase. Éviter de retenir des observations
empruntées ou de recalculer une préférence à partir d'un reçu ancien.
Le modèle reste responsable du raccord à la position du guide et
la validation orientée porte sur le candidat complet.

Comparer la correction radiale et la tangente d'un
[champ de guidage](https://arxiv.org/abs/1610.04391) avec le
[suivi par anticipation](https://www.ri.cmu.edu/publication_view.html?pub_id=278).
Le [résultat sur les courbes fermées](https://arxiv.org/abs/2012.01826)
délimite les promesses de convergence. Étudier l'effet du pas et de la
saturation avec [Nešić et Laila](https://eprints.soton.ac.uk/203207/)
avant de choisir une correction supplémentaire. Utiliser une recette
sur les primitives existantes lorsqu'elles suffisent.

Vérifier un arc au sol et en volume avec déplacement observé, contrôle
du rayon et du cap entre les jonctions et continuité des vitesses sous
une seule autorité. Ajouter un refus pendant une phase ultérieure, des
clôtures et des observations périmées. Mesurer les erreurs avec leurs
hypothèses et ne qualifier la recette dans le catalogue qu'après preuve.
