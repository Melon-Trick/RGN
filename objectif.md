# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T21a : raccorder un parcours multi-agent à Studio

### Contexte et exigences

U02, U03, U07, U19 et U22 demandent une composition multi-agent
observable, avec mouvements hôtes et configuration explicite.
[D97](docs/kernel.md#coordination-slot-search) sélectionne des
créneaux, [D98](docs/kernel.md#coordination-slot-replay) les lie aux
effets et [D103](docs/kernel.md#coordination-simultaneous-permits)
compose des dépendances actives. Ces preuves sont disponibles dans
les bancs natifs. Il reste à les exercer dans une scène Studio
avec le même moteur, les mêmes corps observés et la même autorité.

### Travail et critères de fin

1. Auditer les services du Studio interactif et les bancs natifs.
   Choisir un parcours éditable et la façon d'exposer ses agents,
   phases, permis et observations avec le rendu et l'inspecteur
   existants. Identifier les propriétaires et les quotas.
2. Raccorder au moins un parcours coordonné de la scène à la
   publication physique. Utiliser les providers et les profils
   existants, les preuves de séparation et les reçus. Montrer la
   distinction entre route proposée, effet observé, refus et arrêt.
3. Qualifier trois à cinq catégories ciblées avec des variantes
   de scène. Vérifier séparation, arrivée, refus et ressources
   dans le modèle Studio sous Windows et Linux, puis contrôler le
   scénario dans la fenêtre Studio Windows.

### Sources à confronter

- Les variantes MAPF doivent expliciter les conflits, le temps et
  leurs hypothèses de benchmark. [Stern et al.](https://arxiv.org/abs/1906.08291).
- Les événements de suivi imposent des contraintes temporelles
  jusqu'à l'exécution physique. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- Les contraintes d'occupation se formulent dans l'espace et le
  temps. [LaValle, chapitre 7](https://lavalle.pl/planning/ch7.pdf).

### P01 — Parcours Volume à deux corps

Le modèle du Studio emprunte la scène Volume et réutilise le profil
et le monde de `SceneJourney`. Chaque route provient du builder
commun. La première composition utilise des phases de même durée
avec départ et arrivée au repos. Les destinations sont fournies
par la scène et son scénario, avec des plafonds distincts pour
les routes, le calendrier et les commandes.

Le calendrier D97 choisit le membre qui avance et celui qui
maintient sa pose. Le contrôle continu examine les deux trajectoires
sur tout le créneau. À l'exécution, le groupe D64 vérifie à nouveau
les courbes physiques intégrées avant le premier effet et publie
les pas et les reçus ensemble. Un arrêt demandé en cours de
créneau utilise la fin physique commune de D65. La prédiction et
les observations restent distinctes.

La scène interactive doit ensuite emprunter ces observations et
exposer les commandes par le contrôle de fenêtre existant.
L'édition doit traiter les deux corps à une frontière libérée.
Un moteur par agent répliquerait la géométrie et les protections.
Une animation de routes ne testerait ni les reçus, ni les refus.
Les sources ci-dessus motivent les conflits explicites, les
frontières temporelles et les preuves d'occupation.

### Validation de P01

Le [modèle D104](docs/studio.md#coordinated-volume-model) prépare les
deux routes, contrôle leur calendrier et publie les commandes groupées.
Quatre catégories et six régressions passent par OS sous Windows et
Linux. Les quatre catégories passent aussi sous ASan/UBSan Linux.
Le formateur épinglé et le nommage des trois unités C++ passent.

### P02 — Recherche pilotée par la boucle de fenêtre

Chaque pas prépare ou avance une seule requête à la fois, dans l'ordre
des deux routes puis du calendrier. Il utilise le plafond d'expansions
déjà configurable et le même crédit cumulatif. Les rapports restent
lisibles entre les pas. La révision est vérifiée avant chaque pas et
l'interruption abandonne la requête sans effet physique.

Les requêtes par tranches de
[Detour](https://recastnav.com/classdtNavMeshQuery.html) séparent
initialisation, progression et résultat. La
[boucle Win32](https://learn.microsoft.com/en-us/windows/win32/winmsg/using-messages-and-message-queues)
doit continuer de traiter les entrées. Le
[travail coopératif de Qt](https://doc.qt.io/qt-6/qtimer.html)
illustre le retour à la boucle entre unités courtes. Studio réutilise
son ordonnanceur de frames, avec une seule frontière de recherche
résidente. Le parcours synchrone monopolisait la fenêtre. Un worker
imposerait de posséder et synchroniser la scène empruntée. Le plafond
d'expansions ne borne pas la durée d'un callback ni l'assemblage final.

La [validation D105](docs/studio.md#coordinated-volume-planning) couvre
cinq catégories coordonnées et six régressions par OS, les cinq cas
sous ASan/UBSan Linux, le formatage et le nommage ciblé.

### P03 — Deux hôtes persistants et édition commune

Les deux hôtes et leurs mondes gardent des adresses stables. Une
demande explicite retire le précédent plan libéré, ouvre ses propres
crédits et prépare les routes depuis les positions observées et leur
horloge commune. Les identités d'exécution progressent même entre
deux plans. Les reçus exposés viennent du groupe physique.

Une édition candidate change la scène et le profil ensemble après
libération des deux hôtes. Le monde candidat vérifie les deux poses
observées et leurs parties au repos. Une collision, une couverture
indécidable ou un quota épuisé conserve la scène précédente. Après
admission, la publication retire les emprunts périmés et avance les
deux versions d'observation en conservant corps, position et heure.

[Box2D](https://box2d.org/documentation/md_simulation.html) sépare
l'identité du corps et les événements du pas de simulation.
[MoveIt](https://moveit.picknik.ai/main/doc/examples/planning_scene/planning_scene_tutorial.html)
permet d'évaluer l'état contre une scène de collision. La
[simulation PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html)
distingue avancement et récupération des résultats. Studio adapte
ces frontières à son fil propriétaire. Recréer les hôtes effacerait
l'horloge et l'identité des reçus. Modifier la scène en place avant
validation exposerait les deux corps à une géométrie non admise. Le
contrôle d'édition couvre des boîtes d'orientation fixe au repos.

La [validation D106](docs/studio.md#coordinated-volume-edits) ajoute
l'aller-retour, l'édition admise ou refusée et la reprise depuis
la frontière observée. Cinq catégories coordonnées et six
régressions passent par OS, les cinq cas sous ASan/UBSan Linux.

### P04 — Raccord à l'inspecteur et au rendu

Le contrôle coordonné compose le même `Workspace` et la même horloge
de frame que les parcours solo. L'option explicite sélectionne la
scène Volume coordonnée et son profil de démonstration configuré. Le
contrôle accepte un seul intent en attente et avance la recherche ou
la physique depuis la boucle de fenêtre. Une édition attend l'arrêt
dans le monde précédent, puis appelle l'admission D106.

La fenêtre dessine deux corps observés et deux guides préparés de
couleurs distinctes. L'inspecteur affiche les créneaux confirmés, le
membre actif et les reçus lus. Le rendu emprunte les guides bornés
par un plafond commun. Le scénario automatique utilise ces mêmes
commandes et doit atteindre l'état terminal demandé.

Sokol confie le rendu à la callback de frame, Dear ImGui
laisse l'application posséder ses données et PhysX sépare cadence
de simulation et collecte des résultats. Studio conserve ces
frontières dans son fil propriétaire. Un second écran dupliquerait
la vue, les contrôles et l'édition. Une animation d'après le calendrier
masquerait un refus physique. Les guides sont des segments entre
extrémités préparées. Les reçus et poses restent issus du simulateur.
[Sokol](https://raw.githubusercontent.com/floooh/sokol/master/sokol_app.h) ·
[Dear ImGui](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md) ·
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html)

### Validation de T21a

Le [raccord D107](docs/studio.md#coordinated-volume-desktop) passe
les 13 tests ciblés par OS et les six cas coordonnés sous ASan/UBSan
Linux. L'aller-retour, l'édition, l'arrêt et la régression Volume
solo sont observés dans la fenêtre Windows. Les résultats et
limites sont documentés avant l'ouverture de la prochaine tâche.
