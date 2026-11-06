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

### Prochaine action

Repérer le premier scénario Studio qui consomme les observations
externes sous le même contrat que D58–D59. Auditer en particulier
le statut non réciproque et la durée de validité du freinage avant
de choisir le raccord.
