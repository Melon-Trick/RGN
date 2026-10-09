# Travail des bornes dans le guidage EES actuel

9 octobre 2026, main `0ad229ab`, natif inchangé depuis `db4bf9ad`.
Windows x86_64, GCC 13 Release strict. Diagnostic isolé ; **aucun changement
d'algorithme intégré**. Les cinq replays conservent leurs dix métriques du
catalogue, leurs configurations et les audits, y compris les trois refus EES.

Sur les trois retours refusés, les bornes des états encore en file représentent
seulement **0,97 % / 2,16 % / 1,66 %** du million de contrôles. Cette mesure
n'étaye pas une nouvelle suppression globale ou préparation différée comme
remède principal. Elle remplace l'hypothèse par des comptes sur le guidage
actuel ; les profils exacts d'octobre4 restent historiques.

| Retour24 et mode1,25 | Résultat | États retirés | États en file | Travail des bornes en file | Part du travail total |
| --- | --- | ---: | ---: | ---: | ---: |
| Standard EES | Quota1M | 223 | 16 | 9736 | 0,97 % |
| Standard borné | 24 arrivés /824671 | 99 | 48 | 59960 | 7,27 % |
| Mixte EES | 24 arrivés /458120 | 39 | 27 | 58810 | 12,84 % |
| Ordre EES | Quota1M | 209 | 15 | 21558 | 2,16 % |
| Repère EES | Quota1M | 213 | 16 | 16551 | 1,66 % |

Le standard EES dépense574282 contrôles dans267 préparations, contre567902
dans149 pour le borné : leurs coûts totaux de bornes sont proches, malgré
223 retraits contre99. Le travail hors préparation vaut425718 contre256769.
Cela localise un écart dans le parcours et les autres services ; ce relevé ne
le décompose pas encore en conflits, partitions et départs. Ce n'est pas une
preuve qu'un seul service cause l'échec. Le pic PMR EES de5,15 Mo reste sous
64 Mio : son refus est celui du travail. [Mesures complètes](measurements.json).

Une borne d'état non retiré peut contribuer à la borne globale et donc au
certificat de résultat. « En file » ne signifie pas inutile, et ces charges
ne constituent pas un gain évitable garanti. Les essais différés rejetés pour
[quotas/mémoire](../cbs-lazy-bound-rejected-20261004/README.md) et
[absence de grandes arrivées](../cbs-deferred-preparation-refused-20261008/README.md)
restent obligatoires ; aucun prototype ancien réactivé.

## Contrat de mesure et trois catégories

1. Cinq contrôles de replays exacts :50 valeurs catalogue comparées par
   `regression.core.compare_metrics`, aucune tolérance ajoutée. Même entrée,
   paramètres, statut, arrivée, routes, admissions, requêtes, travail et pics
   natifs ; deux arrivées et trois refus d'arrivée. Les reçus EES conservent
   `all_passed: false` ; `profiling_controls_passed` désigne seulement la mesure.
2. Six cas indépendants de ledger :trois échelles et deux ordres d'adresses,
   réutilisation après rejet et dans un autre domaine, doublon, exception avant
   borne complète et admission canonique suivie d'un refus avant enqueue.
   Totaux attendus indépendants ; GCC13 strict et Clang22 ASan/UBSan passent.
   [Oracle](ledger-receipt.json), [sanitizers](ledger-sanitizers.log).
3. Intégrité :un seul objet natif substitué dans une archive privée ; comparaison
   fraîche de384 payloads, seul le contrôleur CBS diffère. Sources, archive et
   runner principaux inchangés ; helper testé identique au helper instrumenté,
   inputs et commandes retenus. [Isolation](archive-isolation.json), [reçu](receipt.json).

Le compteur diagnostique est incrémenté **après** la même admission native.
Le scope de chaque préparation survit aux exceptions. Les adresses empruntées
ne sont jamais déréférencées ; les slots de tentatives persistent et les domaines
ont des générations distinctes. Le profil distingue admission canonique et
enqueue terminé : sur le standard EES, un état est admis puis le quota coupe
son évaluation avant enqueue. Ses667 contrôles de préparation sont classés
dans le groupe non retenu, jamais comme une borne en file.

Chaque arête payée appartient à une seule catégorie :bornes retirées, bornes
en file, préparations non retenues/interrompues, ou travail hors préparation.
Les identités et événements restent diagnostiques, sans recalcul d'oracle,
mutation d'options, changement d'ordre ou nouvelle charge du budget.

![Quatre replays EES, compteur couvert exactement](charges.png)

Bleu :bornes des états retirés ; orange :états restés en file ; violet :bornes
non retenues/interrompues ; gris :autres contrôles. Échelle commune, valeurs
natives, configuration réelle. La figure couvre les quatre scènes EES ; le
contrôle borné supplémentaire figure dans la table et les mesures.

## Suite et limites

La prochaine action cible l'écart de parcours entre EES et borné :attribuer
les autres contrôles et les états sans enfant admissible, observer les familles
de sélection et leurs scores déjà calculés avant tout changement de politique.
Garder un port de lecture diagnostique sans repasser les oracles et vérifier
les mêmes métriques, quotas et optima. Les [cinq ablations précédentes](../cbs-relative-ablations-20261009/README.md)
restent rejetées ; elles ne justifient aucun retrait de helper.

L'observateur a ses maps/vectors thread-local hors PMR. Ses allocations et son
coût d'instrumentation ne sont pas une mesure de mémoire processus ou de vitesse.
Réentrance et parallélisme ne sont pas qualifiés par ce runner isolé. Aucune
nouvelle validation C/Java/Recast, GUI ou globale après cette instrumentation :
ces garanties restent dans [le lot de propagation](../cbs-closed-departure-20261009/README.md).
Le borné reste10/10 grands arrivés, EES7/10 et exact large historiquement refusé.

`build_probe.py --variant bound-profile`, `validate_bound_profile.py`,
`replay_probe.py` et `retain_bound_profile.py` utilisent les arbres sous `build/`
depuis la racine. Les sources privées sont retenues en `.txt`, exclues de la
compilation du produit ; reconstruire ces entrées de validation depuis les
copies retenues pour un clone neuf. `render.py` emploie le renderer partagé
`tools/visualization` sur ces seules mesures, sans simulation.
