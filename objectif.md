# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18d : transitions physiques entre Ground et Volume

### Contexte et exigences

U18–U21 demandent un pipeline commun et des transitions de domaine
explicites. [T18c](docs/kernel.md#ground-physical-relief) qualifie les
paliers, la rampe et la marche dans la représentation Ground. Les
sources natives Ground et Volume génèrent déjà leurs propositions.
Ground expose des positions monde et un support. Volume utilise ses
positions locales et des ancres en espace libre. Le builder peut
consommer une source avancée. Il faut maintenant démontrer comment
relier ces représentations sous une seule recherche et une seule
autorité de mouvement.

### Travail et critères de fin

1. Auditer les états, repères, actions et révisions des deux sources
   natives et de MovementSource. Comparer la composition de propositions,
   deux plans indépendants et un changement de domaine implicite.
   Définir les conditions de raccord et les coûts de stockage avant
   de choisir le mécanisme. L'identité d'une action doit rester stable
   sous sa révision, et les quotas doivent rester cumulatifs.
2. Construire un parcours support → espace libre → support avec les
   sources natives et des transitions fournies par l'hôte. La recherche
   doit réellement retenir ces mouvements dans le même plan. Vérifier
   les contacts, le balayage, les vitesses et l'arrivée observée sous
   la même autorité. Un changement de représentation doit préserver
   l'identité du corps et l'état physique canonique.
3. Exercer un repère translaté et la conversion cohérente des positions,
   vitesses et contraintes. Une position commune ne constitue pas un
   raccord. Vérifier l'absence de lien, le refus physique du lien, les
   révisions et les limites de ressources. Une donnée manquante doit
   conserver son statut dans le résultat de recherche.
4. Qualifier trois à cinq catégories ciblées, avec les régressions
   Ground/Volume et d'admission directement concernées. Documenter
   les capacités et hypothèses de l'hôte d'essai. Garder le noyau
   indépendant de Studio et de Minecraft.

### Sources à confronter

Les modes de locomotion et les états continus associés motivent
des transitions explicites. Les liens topologiques et la validation
physique ont des responsabilités distinctes. [LaValle, §7.3](https://lavalle.pl/planning/ch7.pdf),
[Detour, connexions hors maillage](https://recastnav.com/structdtOffMeshConnection.html),
[OMPL, validation d'état et de mouvement](https://ompl.kavrakilab.org/stateValidation.html).

### P01 — Composer les propositions avant la recherche

La composition statique de deux `MovementSource` conserve les recherches et
le validateur de mouvements existants. Ground fournit l'état physique du sampler
dans le monde. Volume expose le centre local, le vecteur de vitesse et l'état
hôte, sans support. L'adaptateur reçoit la translation de chaque source vers
le repère physique commun. Les axes, unités, vitesses et identifiants hôtes ont
la même sémantique dans les deux vues. La conversion utilise les doubles du
contrat et refuse les résultats non finis. L'hôte doit choisir un repère de
précision suffisante. Les rotations de repère exigent un contrat supplémentaire
pour les états et les modèles hôtes.

Un lien dirigé relie deux états canoniques par identifiant. Il fournit un
modèle et une durée. Le même corps est exigé pour les trois familles de
propositions. L'identité de la source occupe deux bits des IDs composés.
Les IDs enfants de plus de 62 bits échouent explicitement. Les liens ont un
tag d'action distinct et un ordinal stable dans une vue immuable. L'hôte
fournit et possède la table triée par état de départ. Sa validation structurale
coûte O(L) pour L liens, et le raccord consulte O(log L + K) entrées pour K
liens sortants. La composition retient O(1) données hors table hôte, sans
copier les graphes. Le `WorkContext` reste partagé, y compris pour la recherche
de liens et la résolution des extrémités. Un changement de révision enfant
invalide la composition. La première version expose l'adjacence sortante
pour A*/Dijkstra. Le parcours entrant et les changements incrémentaux de la
composition nécessitent leur qualification propre.

Deux recherches successives imposeraient des points de bascule avant de
comparer leurs coûts et leurs états physiques. Fusionner les coordonnées
supposerait des contacts et une transition de mode implicites. On conserve
les états distincts et le lien explicite de type Detour, dont la topologie
seule ne prouve pas le mouvement. Les transitions explicites entre états de
modes suivent LaValle §7.3. La séparation topologie/validation suit OMPL et
permet de réutiliser le contrôle du corps entier par l'hôte. Les trois sources
sont liées ci-dessus. Le corpus natif suit deux supports disjoints, avec un
départ et une réception verticaux déclarés et une portion Volume entre les deux.

### Prochaine action

Le parcours et les cinq catégories passent avec neuf régressions directes
sur Windows et Linux, ainsi que sous ASan/UBSan pour les cinq catégories.
Les deux consommateurs des SDK installés utilisent le nouveau header.
Le résultat et ses limites sont documentés dans
[D79](docs/kernel.md#ground-volume-transitions). Après ce commit, ouvrir la
qualification du plan 2D dans le même pipeline.
