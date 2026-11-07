# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T28d — Recalculer l'itinéraire après un arrêt régional

### Contexte et exigences

Le [raccord régional T28c](docs/kernel.md#regional-frontier-recovery)
conserve l'autorité si le premier mouvement du guide suivant peut être
repréparé depuis une frontière déviée et couvert par un permis renouvelé.
En cas de refus, l'hôte peut confirmer un arrêt en dehors de l'ancre
canonique. La [reprise locale T28b](docs/kernel.md#stop-replanning)
sait repartir d'un tel état dans une vue résidente. La
[réparation d'itinéraire D94](docs/kernel.md#regional-route-repair)
sait changer de port après un refus de raffinement depuis une ancre
confirmée. Relier ces contrats pour reprendre jusqu'à la destination
distante, tout en conservant le préfixe observé comme preuve de progression.

### P01 — Confirmer le nouveau départ avant d'adopter le suffixe

Réutiliser la preuve d'arrêt et l'admission physique existantes.
À partir du corps observé et libéré, confirmer l'ancre abstraite
dans la topologie courante. Si l'état est hors ancre, valider un
raccord fourni par l'hôte avec le gabarit, le modèle autorisé et
la couverture du monde. Rechercher vers la destination existante,
puis raffiner localement. La nouvelle admission vérifie encore la
fraîcheur du départ et engage une identité distincte sous quota explicite.

Écarter la projection géométrique seule, qui ne démontre ni l'appui
ni le passage du corps. Le détail du préfixe doit pouvoir être évincé
après l'arrêt. Réutiliser les résumés et la sélection régionale sous
leurs révisions propres. La réutilisation incrémentale suppose une
identité de graphe stable et un départ canonique. La couverture
manquante reste distincte d'un trajet impossible ou d'une arrivée.
[Botea, Müller et Schaeffer, abstraction et raffinement](https://webdocs.cs.ualberta.ca/~games/pathfind/) ·
[Koenig et Likhachev, replanification depuis un nouveau départ](https://publications.ri.cmu.edu/d-lite) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

### P02 — Préfixer le premier guide physique

Le raffinement accepte un départ arrêté uniquement au premier pas
du suffixe sélectionné. La topologie résout l'ancre et le monde
valide un seul mouvement fourni par l'hôte vers son état canonique.
La préparation commune préfixe ce raccord au guide physique et
vérifie les coûts du suffixe indépendamment. L'admission garde
l'observation et interdit l'identité de l'exécution interrompue.
Les fenêtres suivantes reprennent le protocole existant.

Ajouter un sommet temporaire au graphe abstrait mêlerait un coût
physique local à la sélection régionale et imposerait des mutations
ou une seconde vue. Un préfixe physique évite cette duplication. Sa
jonction reste exacte. La combinaison avec un suivi ou un lissage
qui modifierait cette jonction demande une protection explicite.
[Botea, Müller et Schaeffer, raffinement local](https://webdocs.cs.ualberta.ca/~jonathan/publications/ai_publications/jogd.pdf) ·
[Koenig et Likhachev, identité du départ dans le graphe](https://publications.ri.cmu.edu/d-lite) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html)

### Critères de fin

1. Après un freinage hors ancre, rejoindre la destination initiale
   en Ground et Volume. Exercer un changement de port à la reprise.
2. Refuser une observation périmée, un arrêt inconnu ou une
   réutilisation d'identité. La préparation n'engage aucun mouvement.
3. Distinguer couverture absente, raccord physique refusé et
   trajet impossible. Conserver le préfixe confirmé sans publier d'arrivée.
4. Mesurer les crédits et la mémoire sur des trajets de plusieurs
   longueurs. Garder la résidence du détail bornée pendant le recalcul.

### Prochaine action

Repérer où composer la preuve d'arrêt et le premier raccord avec le
raffinement régional. Exercer un départ hors ancre dans le banc natif
avant de brancher la sélection d'un autre port.
