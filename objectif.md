# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T125 — Partager le voisinage observé du suivi orienté en C et Java

### Contexte et exigences

Le [suivi orienté T124](docs/build.md#java-oriented-following) admet
la pose et le balayage hôtes. Le [noyau T24c](docs/kernel.md#oriented-following-avoidance)
peut projeter les préférences et vérifier une phase orientée contre
une population observée. Le binding [vérifie déjà une trace externe](docs/build.md#java-external-avoidance)
en construisant une population temporaire. Raccorder le même service
au suivi pour U03, U04, U06, U07 et U19 avec un snapshot partageable
entre corps. Commencer par les voisins indépendants, notamment un
mob géré par l'hôte dont RGN ne connaît que les observations et
les bornes garanties. La réciprocité sur permis reste un lot distinct.

### P01 — Construire un snapshot commun sous quota

Réutiliser la conversion des observations de groupe et les
propriétaires natifs `NeighborSource` et `AvoidancePopulation`.
Le binding possède l'index, les observations et leur allocateur
jusqu'à la fermeture du snapshot. Les limites de population, le
repère, l'horizon, la couverture et la fenêtre de validité restent
explicites. Vérifier avant conversion puis rapporter le travail
et le pic de mémoire. Les valeurs de projection nécessaires au
suivi sont fournies par l'hôte dans des réglages typés.

Rebâtir l'index pour chaque proposition dupliquerait les acteurs
et le travail de préparation. Garder une population globale mutable
lierait la durée de vie et les révisions de plusieurs mondes. Le
snapshot immuable permet plusieurs propositions sous quotas
individuels et une publication explicite d'une nouvelle observation.
[Fiorini et Shiller, vitesses admissibles avec obstacles mobiles](https://www.ariel.ac.il/sites/shiller/papers/fiorini98motion.pdf) ·
[Van den Berg et al., observations et projection ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Redon et al., vérification du mouvement continu](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, binding et durées de vie](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Emprunter la population pendant la proposition

Ajouter un chemin de proposition qui emprunte le snapshot, désigne
le corps dedans et porte l'attestation d'enveloppe couvrant toute
la phase. Le profil du suivi fixe les bornes propres au corps.
L'autorité existante valide l'égalité de l'observation, les
révisions, la couverture et la faisabilité du mouvement avant
toute commande. Les références et les reçus gardent le même
protocole. Un voisin indépendant reste borné par le modèle
d'observation de l'hôte. La projection du noyau ne constitue
qu'une préférence soumise à la preuve du mouvement complet.

Une correction de vitesse calculée en Java contournerait la
préparation de la phase. Supposer que l'autre corps partage la
correction appliquerait les garanties ORCA hors de leur hypothèse.
L'emprunt synchronisé évite une copie par proposition et la
conservation de l'index dans chaque exécution. Voir P01 pour les
sources. Le périmètre couvre le voisinage local et les bornes
fournies par l'hôte. La congestion et l'admission réciproque avec
permis restent à traiter par leurs propriétaires.

### P03 — Exposer les capacités avec des entrées additives

Les ouvertures orientées avec évitement résolvent les bornes de
suivi dans le profil dès l'ouverture. La proposition peut porter
un plan de vitesse terminale donné par l'hôte. Ground peut ainsi
fixer la composante verticale sans déduire le support de la
gravité ou du nom du provider. Volume peut proposer en trois
dimensions. Le noyau vérifie la contrainte avec le mouvement
réalisable et la preuve du corps. Les ouvertures et propositions
existantes gardent leurs signatures.

La preuve porte sur la phase préparée au départ ou à la
transition. Les pas suivants consomment le mouvement déjà
admis sous les garanties de cette phase. En cas d'invalidation
des garanties entre deux observations, l'hôte peut demander
l'arrêt sous l'autorité existante. Une proposition d'évitement
présentée à une exécution sans politique est refusée.
Faire une projection côté binding contournerait les essais
physiques natifs. Déduire une contrainte plane pour tout Ground
interdirait des supports et mouvements valides.
[Fiorini et Shiller, intersection des vitesses admissibles](https://www.ariel.ac.il/sites/shiller/papers/fiorini98motion.pdf) ·
[Van den Berg et al., projection sur les contraintes](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Redon et al., preuve continue pendant le mouvement](https://gamma-web.iacs.umd.edu/ARTICULATE/).

### Critères de fin

1. Construire et partager un snapshot en C et Java sous les quotas
   de travail et de mémoire. Exercer le refus et la fermeture.
2. Utiliser un même snapshot pour des propositions sous autorités
   distinctes. Exercer un voisin indépendant sur Ground et Volume,
   avec cap indépendant, validation de la phase et reçu observé.
3. Vérifier la source ou l'observation périmée, l'absence de
   couverture, l'enveloppe de rotation insuffisante et l'arrêt
   avec reçu lorsque l'autorité était déjà engagée.
4. Rejouer les contrats C et Java directs et les régressions
   ciblées de suivi et de voisinage sous Windows et Linux.
   Rejouer le paquet Windows et documenter le périmètre.

### Prochaine action

Les cinq contrats C, le banc Java et les 76 régressions natives
ciblées passent sous Windows et Linux. Le paquet Windows rejoue
le banc. Publier le [lot qualifié](docs/build.md#java-shared-avoidance)
puis ouvrir la tâche des permis liés aux reçus.
