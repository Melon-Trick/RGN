# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T21b : agent externe observé dans Studio

### Contexte et exigences

U02, U03, U07, U16, U19 et U22 demandent un moteur multi-agent
composable, un modèle physique fourni par l'hôte et des preuves
observables. Le parcours coordonné T21a qualifie deux corps gérés
ensemble dans une population fermée. L'intégration dans un jeu
doit aussi traiter un corps observé dont le moteur ne possède
pas les commandes, par exemple un mob Minecraft.

Le voisinage D56–D57 représente déjà une population observée et
sa couverture. D58–D59 relient une préférence locale à une
admission continue. T21b doit vérifier la consommation de ces
contrats dans l'hôte de test, jusqu'aux commandes et reçus.
[Studio T21a](docs/studio.md#coordinated-volume-desktop) ·
[Population D57](docs/kernel.md#orca-population) ·
[Admission D58](docs/kernel.md#avoidance-admission) ·
[Raccord D59](docs/kernel.md#following-avoidance)

### Travail et critères de fin

1. Auditer le raccord Studio aux snapshots, la provenance des
   observations, leurs bornes de déplacement, leur horizon et
   les conditions de couverture. Décrire où intervient le refus
   ou l'arrêt lorsqu'un engagement dépasse la preuve disponible.
2. Intégrer un parcours reproductible avec un voisin indépendant.
   Réutiliser le voisinage, l'admission, l'autorité et le rendu
   existants. Le corps hôte doit évoluer par ses propres règles.
   Distinguer un détour admissible, un arrêt vérifié et un refus
   faute de preuve. Préserver les quotas et le temps observé.
3. Qualifier trois à cinq catégories ciblées sous Windows et
   Linux. Inclure un conflit, une observation devenue trop vieille
   ou incomplète, et un passage vérifié. Vérifier le parcours
   retenu dans la fenêtre Studio Windows.

### Sources à confronter

- La garantie ORCA repose sur une part de responsabilité de chaque
  participant. Le statut d'un voisin observé doit être explicite.
  [Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/)
- Le Dynamic Window Approach relie les commandes admissibles aux
  vitesses atteignables et à la capacité d'arrêt.
  [Fox, Burgard et Thrun](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf)
- L'occupation doit être considérée dans l'espace et le temps.
  [LaValle, chapitre 7](https://lavalle.pl/planning/ch7.pdf)

### P01 — Séparation de la trajectoire physique de l'hôte

Le suivi D59 fournit le snapshot à chaque départ de phase et D58
vérifie la trajectoire préparée. Le freinage du simulateur suit
ses propres forces après l'interruption. Sa faisabilité statique
ne prouve donc pas la séparation avec un voisin externe.

Exposer le contrôle continu D58 pour une trajectoire physique de
l'hôte, sans candidature ni permis de groupe. L'observation de
départ doit correspondre exactement au snapshot et à la trace.
Tous les voisins sont évalués par leur enveloppe de déplacement
sur l'intervalle demandé. Une observation trop ancienne, un
horizon insuffisant ou une couverture incomplète refuse la
preuve. Les bornes peuvent être conservatrices et refuser une
trajectoire en pratique réalisable.

ORCA suppose un partage de responsabilité qui n'est pas acquis
pour un corps externe. Fox et al. motivent la validation de la
trajectoire d'arrêt elle-même. LaValle et Fraichard–Asama
motivent le contrôle continu avec un voisin mobile et la
possibilité qu'aucun arrêt séparé ne soit prouvable. Tester les
seules positions aux extrémités perdrait les conflits intérieurs.
Inscrire le voisin comme membre d'un groupe supposerait à tort
que l'hôte tient les commandes des deux corps.
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662)

La [validation D108](docs/kernel.md#external-avoidance-trace)
couvre trois cas et quatorze régressions directes par OS, et
les trois cas sous ASan/UBSan Linux. Le raccord aux effets
Studio et sa qualification dans la fenêtre restent à réaliser.

### P02 — Vérification avant les effets du simulateur

Le voisin de développement suit sa propre trajectoire affine, à
l'horloge physique. Son observation inclut une enveloppe arrondie
vers l'extérieur, une borne de vitesse, une région complète et une
date optionnelle de perte de données. La demande RGN ne modifie
jamais sa loi. Chaque vérification emprunte un snapshot borné.

L'hôte Volume construit le polynôme effectivement intégré. Il
vérifie la phase entière et un maintien de durée configurée à
son point d'arrêt avant l'effet initial. Il vérifie aussi le
freinage entier avant sa première décélération, puis chaque
intervalle réellement publié. Les phases optent pour une fin
au repos et une translation sans impulsions. Le reçu d'arrêt
reste non résolu si l'hôte ne peut pas établir la séparation.

Le maintien en fin de phase matérialise un repli borné. Un freinage
déclenché en cours de phase demande sa propre preuve. Reporter
le contrôle au premier pas laisserait déjà publier un effet
de départ. Les résultats physiques sont lus après publication,
selon les frontières décrites par les sources. La disponibilité
du repli nominal après perte de données sera traitée par le
contrôle de scène en respectant l'horizon précédemment admis.
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662) ·
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html)

La [validation D109](docs/studio.md#external-force-admission)
couvre le détour réellement appliqué, l'arrêt avec reçu, le refus
sur données périmées et les quotas. Trois catégories et neuf
régressions passent par OS. Les trois catégories passent aussi
sous ASan/UBSan Linux.

### P03 — Conserver une preuve quand le capteur se tait

Le fournisseur expose séparément la disponibilité d'un échantillon
et la révision de sa garantie de déplacement. L'hôte garde un
marqueur de la preuve du nominal et du maintien déjà vérifiés. Le
marqueur est lié à la version du corps et à l'origine temporelle
de la phase. Une impulsion ou un freinage commencé retire cette
preuve.

Si un arrêt est demandé après la perte d'observation, l'hôte peut
terminer le polynôme admis jusqu'à son endpoint au repos. Chaque
intervalle garde les vérifications géométriques, le quota et le
contrôle des révisions. La correspondance entre l'horloge et le
polynôme doit être exacte aux deux extrémités. Une révocation,
une perturbation ou une horloge incohérente garde le reçu non
résolu. Ce repli couvre l'horizon du maintien déjà prouvé.

Les approches de contrôle supervisé motivent un repli préparé
avant la perte d'information. L'occupation doit rester vérifiée
dans l'espace et le temps, et la dynamique impose de rejoindre un
arrêt réalisable. Réutiliser le nominal évite de prétendre qu'un
freinage différent est couvert. Calculer une nouvelle enveloppe
à partir d'une observation périmée changerait la preuve.
[Bak et al.](https://www.taylortjohnson.com/research/bak2014rtss.pdf) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf)

La [validation D110](docs/studio.md#external-nominal-fallback)
confirme le repli à 2 s, le refus sur révocation ou perturbation,
et le refus d'un pas temporel inexact. Quatre cas externes et neuf
régressions passent par OS, les quatre cas sous ASan/UBSan Linux.

### P04 — Voisin indépendant dans le parcours Volume et la fenêtre

Le parcours Volume conserve son provider, sa recherche et son
autorité. Trois scènes configurées exercent un passage, un
conflit et une perte d'observation. Le profil prépare des phases
au repos et utilise des pas binaires représentables pour D110.
L'hôte vérifie les trajectoires du provider et décide de leurs
effets. Un trajet refusé reste une proposition visible.

Le voisin garde ses propres hitboxes. La fenêtre montre son
dernier échantillon daté, la validité de la borne et le dernier
reçu du corps piloté. Quand le capteur cesse de publier, son
affichage conserve ce dernier échantillon. Le scénario de test
exige le reçu et l'état terminal correspondant à la scène.

PhysX motive la séparation entre effets et résultats lus,
Dear ImGui l'affichage de données possédées par l'application,
et ROS ExactTime le rapprochement par horodatage. Une fenêtre
ou un solveur dédié dupliquerait ces responsabilités.
L'éditeur reste réservé aux scènes ordinaires et coordonnées
afin que les trois scènes externes gardent leurs garanties
de couverture configurées.
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[Dear ImGui](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md) ·
[ROS message_filters](https://docs.ros.org/en/rolling/p/message_filters/doc/index.html)

### Validation de T21b

La [qualification D111](docs/studio.md#external-volume-desktop)
confirme en fenêtre Windows/D3D11 le passage à 22 s, le conflit
refusé avant effet à 0 s et le repli à 2 s après perte du capteur.
Les trois cas libèrent l'autorité. Les captures du passage et du
repli ont été inspectées. Onze tests ciblés passent par OS,
dont les trois cas externes aussi sous ASan/UBSan Linux. Le
format et le nommage ciblé passent.

### Prochaine action

Archiver cette tranche qualifiée, puis remplacer le contexte
courant par la prochaine tâche du backlog.
