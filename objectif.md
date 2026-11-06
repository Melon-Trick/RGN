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

### Prochaine action

Raccorder la preuve à l'hôte physique et au suivi Studio. Le
voisin possède sa propre évolution et ne reçoit aucune commande
RGN. L'admission vérifie une trajectoire et son horizon de repli
avant le premier effet. Une branche d'arrêt doit être vérifiée
avec la même source d'observation ou une source fraîche. Un refus
faute de preuve doit rester distinct d'un arrêt physique confirmé.
