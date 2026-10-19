# Préserver l'entrée d'un rollout d'intentions

19 octobre 2026 — PLAN-001 / KIN-001 / ARCH-001.
Référence native livrée : `d74fbc0f`, suivi `b10e4f2c` ; sources du correctif
et identités des binaires dans les preuves. Ce lot qualifie une invariance privée,
pas la résolution des neuf grands flux locaux.

## Défaut et contrat

`forecastIntentActor` exécutait le rollout sur une capture mutable, puis la
réutilisait comme entrée d'autres propositions. Le mode de freinage, les curseurs
et le moniteur de progression pouvaient rester dans l'état atteint par la
simulation. Le test maintenu échoue sur l'archive livrée et passe sur le candidat.

`ControllerProposalScope`, sous `motion/control/schedule`, compose la transaction
de suivi existante avec le mode d'entrée. Le destructeur restaure le freinage
avant le moniteur et les curseurs, puisque changer de mode remet la progression
à zéro. L'emprunt exige une route et un propriétaire stables. La portée restaure
l'entrée du seul rollout ; baseline et détours gardent leurs contrats propres.
Les buffers partiels et les charges de travail restent au consommateur sur refus.
La restauration totale des propositions reste exclue après ses contre-exemples
[retenus séparément](../ground-cooperation-merit-20261019/README.md).

Sauvegarde/restauration : O(1) temps et mémoire de pile, sans allocation, copie
de route/identifiants ou libération de dernier propriétaire. Le rollout, les
callbacks géométriques, les allocations et la réclamation des sorties gardent
leurs coûts propres. Aucune mémoire retenue supplémentaire, aucun réglage,
mode public, défaut, ABI ou algorithme transporté en Java.

## Cinq catégories de validation

| Catégorie | Preuves et périmètre |
| --- | --- |
| Entrées et transactions | 88 scénarios antérieurs conservés, 16 nouveaux : mode/freinage/annulation, commande suivante et huit pannes d'allocation pendant le rollout ; test rouge sur référence, vert sur candidat. Les 32 frontières de quota local/partagé sont exactement identiques. |
| Consommateurs et frontières | 113 contrats Windows et 113 Linux, puis Java/FFM/publication locale par plateforme via Gradle. Corpus Recast, mondes édités et sens de route figurent dans les sélections conservées. Quatre contrôles stricts actuels Clang22/clang-tidy22 pour source et fixture ; six contrats Windows finaux après extension des tests. |
| Replays physiques | Par plateforme : 108 scènes/768 arrivées, faits natifs hors CPU conservés ; Ground : 18 scènes/27 rapports inchangés hors CPU, 96 arrivées et 82 296 contrôles de tubes. Huit catalogues CBS bornés/192 arrivées par plateforme, paramètres et pic admis vérifiés. Les neuf grands flux locaux Linux gardent tous leurs faits hors CPU et leur verdict `failed`. |
| Mémoire et portabilité | GCC13 et Clang22 passent. ASan/UBSan instrumentent la fixture et l'unité de rollout ; dépendances natives figées restantes non instrumentées. Memcheck vérifie le processus entier : zéro erreur, tous les blocs libérés. Le validateur de tubes a été reconstruit après perte de son ancien `/tmp` : même ELF contre les deux archives, puis tous les contrôles repassés. |
| Performance et attribution | 21 contrats et comparatifs contrôlés passent sur clients fraîchement compilés, candidats relinkés contre l'archive réellement construite ; 20 ELF identiques, avoidance modifié. Quatre profils distincts sans perte/inconnu, faits natifs conservés, images inspectées. |

Windows réutilise les 108 rapports déjà retenus dans le diagnostic : le SHA-256
du rapporteur est inchangé. Linux rejoue les 108 scènes et les neuf grands flux
avec son véritable binaire configuré, différent de la substitution privée.
Les manifestes distinguent ces identités et les sources compilées.

## Mesures et vues

Avoidance, médianes de la campagne contrôlée : référence **61,035865 ms**,
candidat **61,842543 ms**, contrôle de référence **61,841636 ms** ; plafond
inchangé **67,139452 ms**. Les trois distributions et tous les autres benchmarks
sont conservés ; aucun gain CPU global n'est revendiqué.

Les quatre profils attribuent inclusivement 74,66–83,94 % à la prévision d'arrêt
et 48,46–52,70 % au contrôleur. Ces pourcentages se recouvrent : ils ne s'additionnent
pas et ne prouvent ni un gain ni une complexité asymptotique.

[Comparaison native](large-preserved.png) : mêmes axes XY et durée, gris pour les
trajectoires, rouge pour un acteur perdant une réussite, rond pour une fin observée,
croix pour un état non terminal. Les audits physiques 3D sont distincts de cette vue.

Flammes interactives et images : [lent 0,8](flame-slower-0.8.svg),
[lent 1,2](flame-slower-1.2.svg), [rotation](flame-quarter-turn.svg),
[rapide](flame-faster.svg). Largeur : part du temps CPU échantillonné ; hauteur :
pile d'appels. Les SVG conservent zoom/recherche et les paramètres réels du run.

## Limites et prochaine action

La progression future des foules n'est pas démontrée par une amélioration locale
de vitesse ou de checkpoint. Les neuf grands refus locaux restent ouverts ;
les huit grands optimums CBS exacts gardent leur périmètre exclu de clôture.
La parité dédiée des scénarios coopératifs publics, les corps mixtes/inclinés,
la physique hôte, l'admission mémoire transversale et la revue globale ARCH-001
restent partielles. Aucune nouvelle session GUI interactive n'est qualifiée.

La recherche récente distingue guidance globale et réaction locale :
[Dergachev/Yakovlev, 2021](https://arxiv.org/abs/2107.00246) combine évitement et
MAPF local ; [Wu et al., 2026](https://arxiv.org/html/2606.22757v1) exploite chemins
et dépendances spatiales. Ce dernier travaille sur des disques 2D à vitesse bornée
et permet le déplacement d'agents arrivés. **Inférence pour RGN** : étudier les
contrats existants de guidance/accès spatial, en préservant les corps garés, la
dynamique et les certificats natifs ; ces résultats ne se transfèrent pas tels quels.

[Qualification](qualification.json), [manifest vérifié](manifest.json),
[rapports, traces, profils, sources et recettes](evidence.tar.xz).
Les archives et exécutables de référence restent identifiés par hash ; les
binaires non portables ne sont pas inclus. Les anciens chemins de build peuvent
nécessiter une reconstruction depuis les références et commandes conservées.
