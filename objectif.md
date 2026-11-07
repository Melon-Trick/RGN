# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T62 — Rechercher et exécuter un trajet avec des poses orientées

### Contexte et exigences

U18, U19 et U21 demandent que la recherche tienne compte du corps,
des mouvements déclarés et du monde physique. Le
[raccord T61](docs/studio.md#studio-yaw-execution) exécute une
phase orientée sur support ou en espace libre. Il reste à qualifier
la sélection de plusieurs phases par les sources Ground et Volume
et leur raccord à l'autorité existante.

### P01 — Réutiliser les états physiques des sources existantes

Auditer les offres du `GroundStateSampler`, les variantes
`VolumeMovementVariant` et l'identité des ancres sous révision.
L'hôte déclare les poses admissibles et ses modèles de mouvement.
La recherche distingue les poses à une même position lorsque
leur orientation change les transitions possibles. La préparation
et ForceHost conservent le contrat de balayage et de réception de T61.

Fusionner les poses par position peut perdre le seul chemin
exécutable. Une grille uniforme dans tous les degrés de liberté
augmenterait le nombre d'états et imposerait une résolution
étrangère à l'hôte. La première unité examine des offres finies
sous les quotas existants. Une preuve sur ces offres couvre
leur graphe discret et leurs modèles, avec une seule carte de lacet.
Elle ne donne ni complétude continue, ni pose 3D générale.
[Pivtoraiko, Knepper et Kelly](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Likhachev et Ferguson](https://www.cs.cmu.edu/afs/cs/Web/People/maxim/files/planlongdynfeasmotions_ijrr09.pdf) ·
[LaValle](https://lavalle.pl/planning/ch14.pdf)

L'audit du builder confirme que Ground reçoit deux ancres complètes et
que Volume reçoit les états et les variantes sans projection de
l'orientation. Dans Studio, le sampler Ground émet un état hôte nul
et la configuration Volume refuse les variantes non nulles. Ces
frontières sont les premiers points à traiter.

### P02 — Composer le profil orienté dans le parcours de Studio

Le profil de développement sélectionne un modèle externe dans le
catalogue existant. Il porte une carte de lacet, ses limites et les
poses d'ancrage de l'hôte. Ground offre les variantes du profil à
ses positions déjà échantillonnées. Volume conserve sa liste de
variantes existante. Une nouvelle scène ne peut publier l'état
observé qu'avec la même interprétation de la carte et après avoir
validé l'emprise orientée au repos. Le corps conserve son état opaque.

Un second parcours spécial dupliquerait la recherche et le cycle
d'autorité. Une projection des angles lors d'une édition pourrait
changer la pose physique observée. On réutilise les mêmes propriétaires
et on refuse les compositions dont l'actuateur ne couvre pas encore le
lacet. Le rendu utilise le style existant d'une phase ordinaire et
conserve la clé réelle du modèle dans son inspection.
[Pivtoraiko, Knepper et Kelly](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Shuster](https://malcolmdshuster.com/Pub_1993h_J_Repsurv_scan.pdf) ·
[Redon et al.](https://diglib.eg.org/items/13aac165-e652-4c78-a0a6-0b42305f0753)

### Critères de fin

1. Vérifier sur Ground et en Volume que deux poses de même position
   restent distinctes et que le corps orienté modifie le choix du trajet.
2. Exécuter les phases retenues avec leurs jonctions, sous la même
   autorité physique et avec des poses et reçus observés.
3. Exercer l'absence d'une variante admissible, l'expiration d'une
   révision et les plafonds de travail et de mémoire sans perdre de pose.
4. Rejouer ces cas et leurs régressions directes sous Windows/Linux,
   dont les cas instrumentés ASan/UBSan.

### Validation et prochaine action

Le [banc des variantes de lacet](docs/studio.md#studio-yaw-planned-journeys)
passe par les providers Ground et Volume, le builder commun et
ForceHost. Deux états sont proposés au même point. La géométrie
écarte le cap fixe et le chemin conserve le cap retenu jusque
dans le reçu de la jonction. Le banc couvre aussi la variante
absente, les limites de ressources et l'expiration avant engagement.

Le parcours `SceneJourney` confirme l'aller et le retour avec le
profil hôte, le cap de rendu issu de l'observation, le refus d'une
impulsion, la publication compatible et les refus par obstacle ou
changement de carte. Le bureau compile. Les 35 contrôles ciblés
passent sur Windows et Linux, cinq cas sous ASan/UBSan. Les neuf
fichiers C++ sont couverts par le contrôle de nommage et le format
épinglé passe.

Consigner T62 dans le lot de livraison, puis traiter les seuils
de performance du backlog avec les corpus existants.
