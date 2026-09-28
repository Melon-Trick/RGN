# Réservations physiques avec CBS

Le mode `cbs` coordonne des prévisions physiques complètes par agent. Il conserve
leurs positions, accélérations, actions et capacités ; il cherche des attentes
avant le départ pour supprimer les collisions entre les sphères réservées.
Les contrôleurs exécutent ensuite les horaires publiés avec le contrôle continu
des réservations. Le choix entre plusieurs chemins géométriques reste une étape
distincte : ce mode ne constitue pas un CBS exhaustif dans le graphe fin du monde.

## Utilisation C++

Les appels collectifs Engine utilisent les mêmes paramètres de récupération que
le mode à priorités. Ils construisent les prévisions à partir des profils et des
observations réelles, puis passent par l'admission native commune :

```cpp
NavigationReservationRecoverySettings recovery;
recovery.delay().cbs(NavigationReservationCbsSettings{}
                        .nodes(4096)
                        .expansions(1000000)
                        .bytes(64 * 1024 * 1024));
auto result = engine.recoverReservations(table, observations, recovery);
```

Une application possédant déjà des prévisions utilise
`previewCbsMotionReservations(table, prepared, recovery, limits, control)` pour
consulter les horaires sans modifier la table, puis
`publishCbsMotionReservations(...)` pour les publier atomiquement. Ces fonctions
sont déclarées dans `motion/control/navigation_cbs_reservations.h`.
`publishMotionReservations(..., recovery.cbs(limits))` sélectionne le même
algorithme par le répartiteur commun. `recovery.priority()` conserve l'admission
historique à priorités.

Une prévision préparée commence à l'horloge de la table et à la position observée
du centre de la sphère. Elle finit au repos, avec une durée d'occupation de
l'objectif au moins égale à `goalHoldSeconds`. Une attente exige `canWait`, une
vitesse et une accélération observées nulles, et `delayDeparture`. Les trajectoires
des autres propriétaires restent des obstacles. Les objectifs du groupe restent
occupés jusqu'à la fin de l'horizon commun, y compris pendant les attentes des
autres agents.

## Utilisation Java et C

Java transporte les paramètres et les prévisions ; aucun algorithme CBS n'y est
réimplémenté :

```java
var recovery = ReservationRecoveryConfig.configure(c -> c
        .delay(true)
        .cbs(s -> s.nodes(4096).expansions(1_000_000).bytes(64L * 1024 * 1024)));
var preview = table.previewCbs(prepared, recovery);
var published = table.publishPrepared(prepared, recovery);
```

Le même `ReservationRecoveryConfig` se transmet aux opérations collectives de
l'Engine et aux récupérations avec modèle dynamique. Un
`RetainedMemoryBudget` optionnel se configure avec `s.memory(budget)` ; le
transport conserve son emprunt pendant l'appel natif.

En C, initialiser `BtsReservationCbsSettings` avec
`BTS_RESERVATION_CBS_SETTINGS_INIT`, puis renseigner
`BtsReservationRecoverySettings.algorithm = BTS_RESERVATION_ALGORITHM_CBS` et
`cbs_settings`. `bts_reservations_preview_cbs` ne publie rien ;
`bts_reservations_publish_prepared` publie selon l'algorithme configuré. Les
capacités des buffers de sortie sont vérifiées avant la publication. Les anciens
préfixes de la structure de récupération conservent le mode à priorités.

## Studio

Le panneau des réservations propose `Priorites` et `CBS - departs physiques`, puis les quotas de
nœuds, d'expansions et de mémoire du CBS. La scène enregistre `algorithm` et
l'objet `cbs` ; le rapport de simulation enregistre les valeurs effectivement
utilisées. Le mode CBS prépare le groupe complet dès l'initialisation, même si
le nombre de permutations de priorités vaut un. Les agents exécutent les mêmes
prévisions et les mêmes contrôles de réservation que l'Engine.

## Quotas et refus

`maximumNodes` borne les états admis dans l'arbre ; `maximumExpansions` borne le
travail de recherche et les comparaisons de segments. `maximumBytes` admet le
stockage de recherche, la validation, les prévisions de sortie et les requêtes
de publication. Le ledger partagé s'ajoute au quota local. Les dépassements
retournent `budgetExceeded`, sans horaires partiels ni publication du groupe.
Un refus budgétaire ne prouve pas l'absence de solution.

Le quota CBS n'est pas une mesure de la mémoire totale du processus : les entrées
empruntées, les conversions de transport, les métadonnées de l'allocateur et la
copie transactionnelle historique de la table en sont exclues. La table conserve
ses propres bornes d'agents et de points. Les sorties deviennent la propriété de
l'appelant après le retour. Le plafond mémoire global de toute la chaîne reste
à étendre à ces propriétaires.

Les captures de terrain, les prédictions d'action et les observations doivent
rester actuelles jusqu'à la publication. Engine revalide les générations et les
interruptions avant de remplacer le groupe. L'application qui emploie les
fonctions autonomes sérialise ces changements et certifie la géométrie de ses
prévisions ; la table certifie la séparation spatio-temporelle des sphères.

## Validation conservée

`cbs-reservations` couvre les conflits physiques, les départs simultanés que
l'admission à priorités ne résout pas, les deux sens, les limites de vitesse
propres aux agents exécutés par Engine, les réservations tierces, les quotas,
les interruptions et les échecs d'allocation. Il produit les traces natives
`cbs-reservations.csv`. Le renderer commun
`tools/visualization/render_reservation_execution.py` affiche les trajectoires
exécutées et les vitesses mesurées avec leurs limites.

`editor-cbs-reservations` vérifie l'exécution au sol et en volume dans les deux
sens, la persistance et les rapports. Les tests C et Java de prévisions préparées
vérifient aussi la prévision sans mutation, la publication et les quotas.
Ces cas synthétiques ne remplacent pas les replays du corpus Recast Dungeon et
Undulating, notamment après édition du monde ; leur extension au CBS physique
reste nécessaire avant la clôture de ce périmètre.
