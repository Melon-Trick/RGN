# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T107 — Qualifier les gabarits du joueur connecté

### Contexte et exigences

U03, U07, U18–U23 demandent une validation selon les capacités
et l'enveloppe du corps fourni par l'hôte. Les [contrats de
terrain Paper](docs/build.md#minecraft-ground-probe) distinguent
déjà les hauteurs sur une géométrie synthétique. Le
[trajet connecté T106](docs/build.md#minecraft-player-mode-boundaries)
observe le joueur debout et à la réception accroupie avec une
enveloppe préparée.

### P01 — Capturer le gabarit effectif avant l'admission

Configurer des profils de test via l'attribut SCALE de Paper.
Lire la boîte réellement appliquée après synchronisation, puis
utiliser la même capture de géométrie et le même validateur de
mouvement pour chaque profil. Comparer le petit corps et le
corps ordinaire dans le même passage. La valeur de SCALE
configure l'essai. La boîte effective, les attributs du corps
et le contact observé alimentent le modèle et les reçus.

Un navmesh construit séparément pour chaque taille multiplierait
les captures et ne vérifierait pas la trajectoire du corps.
Une boîte calculée seulement à partir d'un facteur d'échelle
ignorerait la pose et son ancrage. Utiliser l'enveloppe observée
et refuser un changement incompatible avec le grant engagé.
Le premier corpus reste sec et borné. Les corps composites et
les autres modèles de physique restent des contrats hôtes.
[Paper, attribut SCALE](https://jd.papermc.io/paper/26.1.2/org/bukkit/attribute/Attribute.html#SCALE) ·
[Recast, rayon et hauteur du corps](https://recastnav.com/structrcConfig.html) ·
[PhysX, changement de volume et ancrage](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html#volume-update).

### P02 — Dalle, plafond et invalidation de la préparation

Le bytecode Paper épinglé appelle `refreshDimensions` pour
`SCALE` et lit `STEP_HEIGHT` séparément. Après configuration,
attendre deux marqueurs client et une boîte effectivement
réduite côté Paper. Le franchissement vanilla confirme que
le client peut aussi passer sous le plafond. Le test garde
le même plafond de pierre à deux blocs et la même dalle
basse pour les deux profils. Le sol de pierre écarte les
variations de l'herbe pendant l'armement. La montée utilise
la capacité mesurée et la fraîcheur de capture reste requise.

Dans le troisième scénario, préparer le trajet pour le
petit corps, puis augmenter son échelle à un gabarit
intermédiaire qui tient encore à l'arrêt. Constater la nouvelle
boîte et l'immobilité, puis fermer le plan sans publier
`BEGIN`. Un délai seul ne prouve pas le gabarit. Reprendre
la boîte observée et refuser la preuve devenue périmée.
Les sources de P01 s'appliquent.

### Critères de fin

1. Observer deux gabarits réels distincts sur la même géométrie
   et démontrer une différence de décision due au dégagement.
2. Exécuter le trajet admis jusqu'au repos sous l'autorité
   existante. Le cas obstrué reste sur l'appui de départ.
3. Vérifier que la preuve cesse d'être utilisable si le
   gabarit observé sort de son enveloppe, avec un résultat
   explicite avant ou après engagement.
4. Rejouer les contrats directement touchés et documenter les
   profils et les limites démontrés.

### Prochaine action

Paper observe le passage du petit profil, le refus du profil
ordinaire et la fermeture avant `BEGIN` après agrandissement.
Après les derniers rejeux, documenter la clôture du banc
Minecraft et préparer le raccord C/Java de la preuve face
à un acteur indépendant.
