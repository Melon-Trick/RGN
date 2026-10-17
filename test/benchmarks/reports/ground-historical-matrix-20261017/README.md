# Rejeu de la matrice locale historique

17 octobre 2026, SDK candidat gelé du commit `f760ad9a`.
**18/27 navigations réussies sur chaque rôle ; les neuf refus restent ouverts.**
Aucune modification de production dans ce lot de validation. Le SDK qualifié
est celui de `f760ad9a` ; ce rapport ne couvre pas les modifications ultérieures.

## Périmètre réel

Les neuf scènes et leurs trois ordres proviennent de l'archive versionnée
[`matrix.zip` du 14 octobre](../ground-congestion-diagnosis-20261014/matrix.zip).
Les 27 fichiers `scene.json` effectivement exécutés sont **identiques par SHA256**
aux originaux. Les ordres inversé et mélangé étaient déjà sérialisés : aucun
second réordonnancement, aucune régénération de fixture ou transformation ajoutée.

Deux exécutables immuables Linux GCC13 Release : référence `f683c24f…`, candidat
`1013b49a…` (noyau `42fc5c98…`). Le candidat porte le raffinement différé au
repos exact, ainsi que les acquis antérieurs. Chaque scène garde **1 800 pas,
timeout120s et arrêt au premier échec**, trafic/réservations désactivés. Aucun
mode, horizon, tolérance ou budget n'est relevé pour faire passer la matrice.
Ce résultat n'est pas une qualification actuelle Windows/C/Java ou GUI globale.

| Famille originale | Initial, réf. = candidat | Inverse, réf. = candidat | Mélange19, réf. = candidat |
| --- | ---: | ---: | ---: |
| Flux opposés64 | 0/64 | 0/64 | 0/64 |
| Passage64 | 20/64 | 21/64 | 21/64 |
| Trou64 | 0/64 | 0/64 | 0/64 |
| Ellipse128 | 128/128 | 128/128 | 128/128 |
| Vol64 | 64/64 | 64/64 | 64/64 |
| Mixte128 | 128/128 | 128/128 | 128/128 |
| Cercle64 | 64/64 | 64/64 | 64/64 |
| Translation96 | 96/96 | 96/96 | 96/96 |
| Deux buts128 | 128/128 | 128/128 | 128/128 |

Zéro événement avant l'arrêt ne signifie pas zéro déplacement. Les 64 acteurs
des trois familles négatives ne sont pas tous arrivés ; leurs alertes et verdicts
`failed` restent conservés. Les six autres familles réussissent dans les trois
ordres. Les succès historiques et ceux de la référence actuelle sont conservés.

## Contrôles

- **Provenance** : archive originale, 27 scènes byte-identiques, paramètres et
  identités des deux runners vérifiés avant l'exécution ; 54 rapports frais.
- **Navigation historique** :18/27 par rôle, mêmes participants arrivés et mêmes
  dates d'arrêt ; aucun succès antérieur perdu.
- **Sécurité** :54/54 audits indépendants des corps balayés passent. La physique
  externe d'un hôte reste `not_simulated` ; l'audit n'est pas son remplacement.
- **Progression individuelle** :27/27 gardes partagés passent à horizons réellement
  identiques. Un gain de total ne peut pas masquer la perte d'un participant.

Le rejeu est séquentiel. Ses durées sont de la télémétrie fonctionnelle, pas un
comparatif CPU contrôlé. Les 21 anciens contrats/comparatifs, FFM/publication et
profils du [lot natif livré](../ground-deferred-detours-20261017/README.md) gardent
leurs propres identités et limites ; ils ne sont pas réannoncés comme réexécutés ici.

## Conséquence et suite

Le raffinement local conserve ces anciens consommateurs, mais ne résout pas
leurs blocages. Le diagnostic natif a déjà montré une autre limite : le
[routage intra-polygone](../ground-route-access-20261017/README.md) peut refuser
un segment occupé sans générer les états spatiaux permettant de le contourner.
Augmenter le catalogue de vitesses n'ajoute pas cette topologie.

Les travaux primaires de Dergachev/Yakovlev combinent évitement réactif et MAPF
local pour coordonner un sous-groupe bloqué. Cela appuie la séparation entre
guidage et évitement, sans établir une garantie pour notre dynamique.
[Publication 2021](https://arxiv.org/abs/2107.00246).
C-ORCA* ajoute un guidage global et des dépendances spatiales avant l'exécution,
dans un modèle 2D de disques ; ses résultats ne qualifient pas nos corps mixtes,
accélérations et jerk. [Publication 2026](https://arxiv.org/html/2606.22757v1).

Prochaine unité : candidats spatiaux natifs sous contrat, géométrie/support et
stamps capturés, mémoire/travail/annulation partagés ; admission physique séparée
et coordination des accès/parking. Le certificat de collision garde le dernier
mot. Pas de méthode par scène, algorithme dans Java/Studio, hausse de défaut ou
reprise d'un prototype géométrique sans admission. PLAN-001/ARCH-001 restent partiels.

## Preuves conservées

[Qualification structurée](qualification.json), [archive](evidence.tar.xz) et
[index SHA256 vérifié membre par membre](evidence-index.json). La commande de
rejeu et les évaluateurs utilisés sont dans `producers/` et `evaluators/`.

![Traces natives, ordre initial](matrix.png)

Vert : arrivée ; orange : attente ; rouge : échec détecté ; pointillés : région
d’arrivée. Axes en mètres, échelles cohérentes. Le vol est projeté en XY ici.

![Vol natif, vue 3D](matrix-flight.png)
