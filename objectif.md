# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T96 — Qualifier le freinage groupé sur Paper

### Contexte et exigences

U02 demande une coordination qui respecte les corps, leurs mouvements et
les voisins. Le [banc T95](docs/build.md#minecraft-coordinated-ground)
fait déjà avancer deux corps sur Paper avec des reçus individuels. Le
[contrat T92](docs/build.md#group-stop-binding) prouve la séparation d'un
freinage avant que l'hôte ne publie ses commandes, sur un banc simulé.
Relier les deux sous le même propriétaire natif par corps.

### P01 — Prouver le freinage depuis le dernier tick réglé

Conserver la dernière clé appliquée et l'état physique observé de chaque
membre. Décrire une décélération horizontale bornée sur support, puis
un maintien jusqu'à la même échéance. Dériver les positions cibles et
les bornes d'intervalle d'une seule trace hôte. Vérifier les balayages
contre le terrain avec les hitboxes Paper et soumettre les traces à
`GroupStop.verify` avant toute demande d'interruption. Comparer à nouveau
l'inventaire, le terrain et les observations après la preuve.

L'arrêt indépendant déjà exercé sur Paper demande une vitesse nulle en
un tick. Le réutiliser comme modèle groupé masquerait la distance de
freinage. Déléguer le ralentissement au seul frottement Paper laisserait
son horizon et sa trajectoire hors du contrat. La tranche choisie
contrôle le mouvement horizontal dans l'arène Ground isolée de T95.
Elle exerce la physique observée de cet hôte et garde une couverture
explicite. Le vol, les plugins concurrents et les voisinages non bornés
restent hors de cette qualification.
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

### P02 — Régler une interruption par corps après repos observé

Vérifier que chaque interruption porte la clé suivante et part de la
frontière prouvée. Réutiliser la préparation avant effet et le contrôle
de séparation sur chaque tick. Garder la même commande d'interruption
en attente pendant le freinage. Rendre l'autorité à partir du reçu final
et des observations au repos. Un résultat inconnu conserve l'autorité
et se règle par la même clé. Un reçu par tick pendant le freinage
confondrait la progression de la trace hôte et le règlement de la
commande native. Les sources de P01 motivent la séparation des états
physiques intermédiaires et de la publication du résultat.

### P03 — Une trace discrète commune à la preuve et à l'effet

La vitesse d'entrée est le dernier déplacement physique par tick,
car la vitesse Paper relue après application contient aussi l'effet
du frottement. Les huit pas de la rampe abaissent cette vitesse par
incréments égaux avant deux ticks de maintien. Le déplacement est
monotone par axe et les bornes aux extrémités suffisent donc pour
tout intervalle demandé. Le terrain valide l'enveloppe complète
avant l'interruption puis le balayage réel de chaque tick. Le reçu
différé est réglé un tick plus tard depuis l'observation d'arrêt
vérifiée à nouveau. La tranche reste dans les hypothèses de P01.

### Critères de fin

1. Freiner deux corps en mouvement sur le même intervalle, observer
   une progression de freinage, la séparation et les deux arrêts.
2. Qualifier un corps au repos qui maintient sa pose pendant que son
   pair freine, et vérifier les deux autorités à l'échéance.
3. Refuser une frontière périmée, un quota insuffisant et une trace
   obstruée avant d'engager le freinage. Vérifier les effets et les clés.
4. Retarder un reçu de freinage, conserver l'autorité sans répéter
   l'effet et régler l'arrêt depuis le repos observé.
5. Rejouer le plugin, les cas Paper groupés et les parcours Ground
   directement touchés sous Windows et Linux x64.

### Prochaine action

Les trois parcours groupés de freinage passent sur le premier banc
Windows. Vérifier sur les deux plateformes la dernière version, qui
contrôle aussi l'écart de déplacement à chaque tick et la limite de
décélération. Rejouer les six parcours Ground, puis consigner les
mesures et les limites avant de passer à la tranche suivante.
