# Grands flux historiques : sûreté conservée, progression encore refusée

19 octobre 2026. Comparaison Linux GCC13 Release entre le parent `bc783ac5`
et le lot coopératif livré `d74fbc0f`. **18/27 navigations réussies par rôle ;
les neuf refus historiques restent ouverts.** Aucun changement de production.

## Quatre catégories vérifiées

1. **Entrées et identités.** Les 27 scènes archivées dans
   [matrix.zip](../ground-congestion-diagnosis-20261014/matrix.zip) sont rejouées
   sans régénération, aux trois ordres originaux. Les fichiers effectivement
   exécutés restent identiques octet par octet. SHA-256 de l’archive source :
   `34f852c42675f1485bf83f16e6eee36b27deaf8ccc3eab99fe374d45ef111d57`.
   Deux rapporteurs gelés, parent `4f4e95c8…`, candidat `8346527e…` ; identités
   complètes dans les rapports. Limites conservées : 1800 pas, 120 s par processus,
   arrêt au premier échec natif. Aucun changement de scène ou de watchdog.
2. **Consommateurs historiques.** 54 exécutions, 54 audits sûrs, les 18 succès
   du parent et les 18 succès historiques conservés. Six familles réussissent
   dans les trois ordres : ellipse128, flight64, mixed128, ring64, translated96
   et two-goals128. Les flux opposés, passages et îlots à 64 restent refusés
   dans les trois ordres. Ce résultat couvre ce corpus Linux ; aucune nouvelle
   campagne Windows, C/Java, GUI ou performance n’est revendiquée. Les preuves
   de [l’intégration native précédente](../ground-cooperative-transaction-20261019/README.md)
   gardent leurs identités et leur périmètre fini, sans être réannoncées comme
   exécutées ici.
3. **Comparaisons individuelles et contre-exemple.** Les sorties originales
   s’arrêtent parfois à des pas différents : les comparaisons de progression
   à durée égale correspondantes sont explicitement non qualifiées, jamais
   transformées en passages. Pour le passage inversé, un diagnostic distinct
   utilise `--observe-stalls` sur les mêmes entrées, à 1800 pas dans chaque rôle.
   Le premier échec, le verdict `failed`, le code de sortie 1 et tous les contrôles
   corporels restent présents. Le parent compte 24 événements d’arrivée et
   26 états terminaux observés ; le candidat 27/27. Malgré ce gain total, le
   comparateur permanent **refuse** : arrivées perdues des indices 16,30,31,40 ;
   fins observées perdues des indices 16,30,31,40,49. Les deux audits sont sûrs.
   Les indices identifient uniquement les acteurs du contre-exemple conservé ;
   ils ne sont pas des conditions de production. Ce diagnostic n’est ni une
   réussite de navigation ni une autorisation de relâcher le garde individuel.
4. **Attribution et images.** Dans chacun des neuf refus, la cause native
   terminale est `stalled`, les réservations sont désactivées et le compteur
   local d’épuisement de quota est nul. Les prévisions sûres admises ne prouvent
   donc pas la progression. Les trois images de sorties natives ont des échelles
   communes et affichent les temps réellement observés ; elles ont été inspectées.
   Pointillés : région finale ; vert : arrivé sans alerte ; rouge : alerte conservée ;
   orange : non terminé. Les horloges différentes des images ne remplacent pas
   le diagnostic séparé à 1800 pas.

| Passage64, ordre | Parent : arrivées / arrêt | Candidat : arrivées / arrêt |
| --- | --- | --- |
| Original | 19 / 701 | 23 / 703 |
| Inversé | 22 / 708 | 18 / 660 |
| Mélangé19 | 23 / 705 | 23 / 687 |

Ces nombres sont des observations aux sorties natives, pas trois passages d’un
garde à temps égal. Le contre-exemple à temps égal est conservé séparément.

## Conséquence et prochaine action

La qualification du lot coopératif sur ses 24/36/48 cas reste finie ; elle ne
résout pas la progression des grands flux. Préserver les projections immédiates
des deux participants ne suffit pas à préserver les issues futures de chacun
dans une foule dense : c’est une limite démontrée de la qualification, sans
conclure ici quelle décision interne cause chaque perte.

Prochaine correction : isoler la décision coopérative responsable de ces pertes
par ablation sous le même contrat, puis traiter la coordination et l’accès aux
routes avec les services partagés. Conserver le contre-exemple à durée égale et
les succès antérieurs ; aucune branche de production sur scène, ordre ou indice.
Ne pas augmenter le budget CBS : il n’est pas exécuté dans ces neuf flux.

La séparation entre évitement réactif et MAPF local de sous-groupes est une piste
de conception documentée par [Dergachev et Yakovlev](https://arxiv.org/abs/2107.00246)
et leur [implémentation de référence](https://github.com/PathPlanning/ORCA-algorithm/blob/master/readme.md),
consultées le 19 octobre. Cela ne démontre pas que leurs hypothèses s’appliquent
à nos corps/dynamiques ni qu’une recherche temporelle sur un catalogue spatial
incomplet suffira. Aucune bibliothèque externe n’a été intégrée.

PLAN-001/ARCH-001/KIN-001 restent ouverts. Aucun point large de `remaining.md`
n’est coché. Les huit grands optimums exacts CBS restent hors critères de clôture
acceptés ; ils ne sont pas les neuf blocages locaux de ce rapport.

## Rejeu et preuves

`qualification.json` marque explicitement `equal_horizon_progress_passed: false`.
`evidence.tar.xz` conserve les deux rôles, les 27 entrées, sorties/commandes,
analyses, observations à temps égal, recettes et images ; chaque membre est
relu et vérifié par taille et SHA-256, avec manifeste de rétention séparé.
Exécutables exclus, identités conservées. Rapports Linux écrits dans `/tmp` puis
copiés. Recettes : `replay.py`, `analyze.py`, `observe_order.py`, `package.py`
sous `build/ground-historical-cooperation-20261019` et dans l’archive.
