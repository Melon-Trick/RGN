# Coordination locale : déclenchement et continuité de récupération

Diagnostic Linux du 19 octobre 2026 sur `5b8b3025`. Aucun nouvel algorithme produit
n'est intégré par ce lot. Les sources natives livrées restent identiques à la
[transaction qualifiée](../intent-subgroup-transaction-20261019/README.md).

Le prototype de recherche de dépendances peut sortir le mélange de sa congestion,
mais son déclenchement change les autres flux. La meilleure ablation conserve une
phase après le premier blocage collectif : trois replays avec finalisation ont
64 états terminaux chacun, sans arrivée historique perdue. Cette preuve concerne
un seul monde par processus. Son état statique expérimental est **exclu de la
production** : ownership, invalidation, annulation et admission doivent être
contractualisés par propriétaire avant intégration. Les neuf refus locaux et
PLAN-001/ARCH-001 restent ouverts.

## Cinq catégories examinées

1. **Entrées et branchement.** Deux premiers essais sont inertes : zéro recherche,
   mêmes faits hors CPU. Le freinage modifie le moniteur privé ; les pointeurs
   `sources` aliasent aussi les captures du cache. Le checkpoint doit être figé
   avant le baseline, puis lu comme une entrée immuable. Les deux variantes et
   leurs rapports sont conservés. L'include manquant au premier build privé et
   l'import Python manquant au premier comparateur restent documentés ; ce dernier
   a été réparé en analysant le rapport sauvegardé, sans relancer la simulation.
2. **Sélection et contre-exemples.** Racine stalled avec partenaires libres :
   mélange46→64 terminaux au pas2776, mais aller avec fin64→45 à3600 ; événement
   historique de l'acteur11 perdu et19 terminaux historiques perdus. Variante
   exclue. Restreindre chaque partenaire à son checkpoint stalled résout le
   mélange au pas2088, mais perd aussi l'événement11 et19 terminaux de l'aller :
   exclu également. Les trajectoires restent sûres dans ces observations ; la
   certification physique ne prouve pas la préservation des arrivées futures.
3. **Déclenchement collectif et continuité.** Exiger un groupe actif intégralement
   stalled à chaque préparation conserve exactement aller/retour hors durées,
   mais laisse le mélange à46 terminaux après3600pas. L'ablation limitée aux
   paires reste aussi à46. Une phase ouverte au premier blocage collectif et
   conservée ensuite donne le tableau ci-dessous. Le catalogue physique,
   les critères locaux de projection, ledgers et plafonds sont identiques.
   Cela soutient la nécessité de tester un contexte de récupération durable ;
   ce n'est pas une preuve de progression universelle ni de nécessité générale
   des groupes de taille supérieure à deux.
4. **Observations physiques et refus conservés.** Les trois replays de la phase
   persistante passent l'audit indépendant de trajectoires et dynamiques, sans
   perte d'arrivée ni terminal historique. Toutes les premières alertes restent
   identiques par acteur ; les verdicts sont `failed`. Un second replay avec
   observateur natif passif reproduit tous les faits hors CPU et lit64 états
   réellement garés/arrivés, vitesse et accélération exactement nulles, dans les
   régions d'origine. Le reporter non instrumenté reproduit son ELF figé avant
   le remplacement du client par l'observateur. Aucun corps garé n'est choisi
   par la recherche ; les participants non remplacés restent dans le certificat.
5. **Ressources, profil et visualisation.** Aucun défaut, mode public, ABI, schéma
   ou plafond n'est modifié. Le pic d'intents observé est437584octets sous2Mio
   dans chacun des trois replays. Le mélange de la phase persistante génère
   106875 essais sur551 recherches,19 transactions admises et profondeur21.
   Profil49Hz/DWARF49152/1024pages : aucune perte ni symbole inconnu, faits hors
   CPU identiques ;29,143sCPU échantillonnées. Recherche de dépendances9,24%,
   arrêt68,49%, contrôleur37,11%, rollout28,29%, certification par paire14,01%
   inclusifs, zones imbriquées. Aucun gain CPU contrôlé revendiqué : les durées
   simulées diffèrent et le prototype journalise ses essais. PNG inspectés.

| Cas, permissions guidance et fin explicites | Référence : terminaux / pas | Phase privée : terminaux / pas | Événements d'arrivée conservés |
| --- | --- | --- | --- |
| Aller |64 /1677 |64 /1677 |26 |
| Retour |64 /1840 |64 /1840 |15 |
| Mélange |46 /3600 |64 /1849 |21 |

Le mélange termine à30,8167s simulées, sous le même plafond de3600pas. La
comparaison de progression maintenue exige un horizon effectif commun : elle
n'est pas déclarée passante pour des rapports arrêtés à des temps différents.
Les ensembles individuels d'arrivées/terminaux, leurs horloges et les alertes
sont examinés explicitement. Ce tableau ne remplace pas les neuf refus
historiques, le corpus externe, les contrats C/Java ou une qualification Windows.

## Recherche et coût

Le prototype étend une proposition physique à ses acteurs bloquants puis revient
en arrière si elle ne convient pas. Il reprend les six tangentes existantes,
la préférence ordinaire, les rollouts et la transaction commune ; aucun sampler,
timer, poids, direction ou allowance supplémentaire. Chaque projection sur sa
préférence est conservée et celle de la racine doit strictement augmenter.
Cela ne certifie pas la progression d'un trajet futur, comme le contre-exemple
de l'aller le montre.

Pour N acteurs, K sélectionnés, D propositions existantes et P points/states
retenus, la recherche a au pire O(D^N) nœuds, bornés en pratique par les quotas
cumulés. Par nœud : O(NK²) bookkeeping avec l'appartenance linéaire actuelle,
O(KN) appels à l'oracle, plus rollout, capture, géométrie et callbacks. Mémoire
PMR O(N+P+I), I identifiants des captures ; croissance, recouvrement ancien/nouveau
et destruction conservent leurs coûts réels. La phase expérimentale ajoute un
booléen statique seulement pour ce montage mono-monde sérialisé ; elle ne satisfait
pas le mandat d'ownership du produit. Aucun optimiseur polynomial PIBT n'est livré.

Les [auteurs de PIBT](https://www.ijcai.org/proceedings/2019/0076.pdf) donnent
l'héritage de priorité et le retour arrière, avec garanties sous des hypothèses
de graphe et déplacements discrets qui ne sont pas établies ici.
[Code des auteurs](https://github.com/Kei18/pibt2).
Le [travail ORCA avec MAPF local](https://arxiv.org/abs/2107.00246) motive l'étude
de sous-groupes bloqués ; aucune garantie n'est transposée à nos corps continus.

## Suite et preuves

Prochaine action : définir un contexte de récupération par propriétaire, transmis
comme valeur immuable au worker et publié seulement avec l'admission valide.
Vérifier cohortes/révisions, mutations, annulation, refus, mondes indépendants et
mémoire cumulée avec les caches ; remplacer le statique expérimental. Ensuite
qualifier l'implémentation sous contrat partagé et rejouer anciens consommateurs,
autres cartes/transforms, profils, C/Java/Studio et performances protégées.

[Qualification](qualification.json), [manifeste](manifest.json),
[données et recettes](evidence.tar.xz). Les deux replays aller de la variante
libre sont complets ; son retour a été arrêté volontairement après la régression,
sans verdict natif déduit. La tentative d'arrêt de la variante par membres est
arrivée après sa complétion : ses trois rapports complets sont conservés.

![États observés, avec les horloges effectives et les alertes conservées](observations.png)

[Ablations](ablations.png), [flamegraph interactif](flamegraph.svg).
Largeur du profil proportionnelle au CPU échantillonné ; piles imbriquées.

![Profil du prototype privé](flamegraph.png)
