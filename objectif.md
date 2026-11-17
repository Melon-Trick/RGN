# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **21/22**, objectif actif.

## Tâche courante — T176 — Qualification de la coordination multi-agent

### Contexte et critères de fin

U02, U07, U09, U16, U19 et U21. Exercer les agents coopératifs et les
acteurs indépendants, le croisement, le contre-flux, le refuge et les
refus sous plafond. Vérifier séparément la séparation sur la phase, la
progression et l'arrivée observée. Chaque corps a sa propre autorité.
Le partage des observations, du calendrier et du détail reste borné
et la livraison des commandes et reçus garde les garanties de l'hôte.

Les plafonds et le corpus sont ceux de l'[enveloppe mesurée](docs/kernel.md#measured-navigation-envelope).
Le goulet, un groupe Ground et Volume en rotation régionale et un
acteur indépendant isolent les causes de contention, de refus et de
reprise. Une campagne de débit seule ne montrerait ni l'absence
d'effet au refus ni le règlement d'un reçu inconnu. Une seule
préférence ORCA ne permet pas de conclure à l'arrivée. On vérifie le
calendrier borné, l'admission physique et le rejeu avec leurs
propriétaires existants. La qualification reste liée au corpus, aux
modèles hôtes et à la couverture déclarée.

[Stern et al., hypothèses et conventions MAPF](https://arxiv.org/abs/1906.08291) ·
[Van den Berg et al., faisabilité de l'évitement local](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[LaValle, coordination le long de chemins](https://lavalle.pl/planning/node318.html).

### P01–P02 — Goulet, acteurs indépendants et résidence régionale

Cinq contrats natifs et huit scénarios Studio passent sous Windows et
Linux x64. Les cinq créneaux du goulet sont retrouvés avec refuge et
l'échange est refusé sans dégagement. Studio vérifie l'ordre d'attente,
la séparation avec maintien du sous-groupe, le conflit avant publication
et la couverture d'un voisin mobile. Seize corps terminent les deux
passages Ground avec 10 752 octets de fenêtres. Huit corps terminent
32 passages Ground et Volume avec la même résidence de fenêtres
et de détail qu'à huit passages. Le plafond réduit Ground arrête
au repos à 22 passages confirmés.
[Mesures et périmètre](docs/studio.md#multi-agent-qualification-baseline).

### P03 — Politique du paquet Java installé

Les cinq contrats Windows passent sur le paquet installé. Vérifier
aussi sous Linux les refus de voisinage, le démarrage cohérent, l'arrêt
groupé, le rejeu des reçus et les plafonds. Ces entrées appellent les
mêmes propriétaires et vérifient le raccord depuis le JAR isolé.
Un contrôle d'exports seul ne vérifierait pas la remise des reçus.

### P04 — Croisement sur un plan 2D contraint

Les cinq contrôles natifs ciblés sur le trajet 2D, la largeur du corps,
la sortie du plan et la projection d'évitement passent sur les deux
plateformes. Ils exercent un seul corps contrôlé à la fois. La prochaine
preuve raccorde deux corps contraints au même plan au calendrier et à
l'admission communs. Vérifier le refus d'une phase simultanée en conflit,
l'arrivée avec une attente explicite et les observations finales, puis
exercer un refus de ressource. Reprendre les empreintes et les requêtes
physiques de l'hôte planaire. Comparer la séparation dans le temps et
sur la trajectoire complète au lieu d'inférer la sûreté des seules
positions finales. Le solveur 3D sur un sol de hauteur constante peut
utiliser toutes les formes autorisées par l'hôte. Le témoin planaire
doit interdire une sortie du plan sur la trajectoire entière.

Le [périmètre de test](tools/test/DEVELOPMENT.md) cible les terminaux
utilisés et les arbres existants. Après P04, rapprocher les preuves du
critère multi-agent de [remaining.md](remaining.md) et documenter la
limite de densité, de couverture et de ressources du corpus.
