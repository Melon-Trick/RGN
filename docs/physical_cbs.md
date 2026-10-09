# Réservations physiques avec CBS

Le mode `cbs` coordonne des prévisions physiques complètes par agent. Il conserve
leurs positions, accélérations, actions et capacités ; il cherche des attentes
avant le départ pour supprimer les collisions entre les sphères réservées.
Les contrôleurs exécutent ensuite les horaires publiés avec le contrôle continu
des réservations. Le choix entre plusieurs chemins géométriques reste une étape
distincte : ce mode ne constitue pas un CBS exhaustif dans le graphe fin du monde.

## Base de reprise et frontières internes

Reprise architecturale du **9 octobre 2026**, PLAN-001 / ARCH-001. Le contrat
commun natif est `motion/control/cbs/search/contract.h` : occupation, départs,
objectif, admission, conflits, domaine et résultat de recherche. Il peut être
consommé sans inclure les algorithmes. Le moteur conserve l'admission des
nœuds, leur ordre, les partitions et les ressources ; les domaines gardent
leurs contraintes. Les stratégies exactes et bornées restent substituables
derrière ce contrat, avec leurs garanties distinctes.

Java possède un seul transport `internal/coordination/cbs/NativeCbsQuery`.
Il reçoit `ReservationCbsConfig` et des segments de réglages CBS, emprunte un
contrôle commun pour l'appel synchrone, puis rend le résultat du consommateur.
Il ne dépend pas des buffers de récupération. Catalogue, formations, trafic,
playback, récupération et mouvement piloté utilisent cette même frontière.
Les API publiques et l'ABI restent inchangés ; aucun solveur n'est copié en Java.

La composition des domaines est maintenant dans
`motion/control/cbs/domain_composition.h`, sous contrat statique commun.
Le scheduler injecte la recherche configurée et les services physiques ; le
module sélectionne les représentations et libère leurs ressources avant une
reprise explicite. Géométrie, budgets, diagnostics et publication restent séparés.
[Quatre catégories et limites](../test/benchmarks/reports/cbs-domain-composition-20261009/README.md).

Une référence minimale de composition est retenue uniquement dans les tests.
Elle injecte le domaine fini d'options dans le moteur partagé. Un oracle
exhaustif indépendant vérifie les objectifs et collisions : 3 456 paires passent,
avec modes exact/borné, ordre, transformations, gabarit et horloge variés.
Le relatif paie davantage de mémoire sur tous ces petits cas, et davantage de
contrôles sur 3 320 ; aucune sélection universelle n'en découle.
[Mesures, quatre catégories et limites](../test/benchmarks/reports/cbs-minimal-composition-20261009/README.md).

La propagation des départs est composée sous
`ReservationDifferenceDeparturePropagation` : la matrice max-plus doit être
fermée, les départs finis, et chaque admission unaire doit installer le premier
départ autorisé au moins égal à la demande. Une passe complète atteint l'enveloppe
minimale si les augmentations sont exactes, car la fermeture est idempotente.
Un saut au-delà de la demande introduit une nouvelle graine et impose une autre
passe ; les créneaux interdits restent donc pris en compte. Toutes les arêtes
inspectées gardent leur charge et leur annulation. Aucun pool ni queue ajouté.
[Régression, oracles et limites](../test/benchmarks/reports/cbs-closed-departure-20261009/README.md).

La suite du chantier se traite dans cet ordre :

1. Évaluer un signal de progression des partitions séparé du comptage exact
   des conflits, sous contrat de guidage injecté. Le [profil actuel](../test/benchmarks/reports/cbs-ees-phase-profile-20261009/README.md)
   conserve50 métriques :FOCAL seul sur les retours EES observés ;les états
   sans enfant ne pèsent qu’environ1% sur les trois refus. Aucun nouveau
   solve ni gain garanti par cette observation. La [priorité retenue](../test/benchmarks/reports/cbs-retained-conflict-priority-rejected-20261009/README.md)
   est rejetée :nouvelle régression sur gabarits. Le retrait des appels
   de sélection sans amélioration possible est également [refusé](../test/benchmarks/reports/cbs-dominated-selection-rejected-20261009/README.md) :
   28 hausses de travail ;production restaurée, variations de classement
   gardées. Les [effets des caches sont attribués](../test/benchmarks/reports/cbs-cache-effects-20261009/README.md) :
   mêmes partitions, mais misses déplacés vers les bornes ; −32 contrôles de
   sélection puis +34 en bornes sur le premier refus. Les préparations
   d’enrichissement sans sonde accessible sont [corrigées](../test/benchmarks/reports/cbs-contact-band-guard-20261009/README.md) :
   kernel partagé, résultats conservés, quatre catégories vérifiées ; vingt
   grands replays donnent encore borné10/10 et EES7/10. Conserver le comptage
   complet EES et l’échauffement certifié utile.
   Réemployer les primitives communes sous contrat, garder les quotas/refus.
2. Étendre la comparaison aux grands catalogues historiques avant sélection ou
   retrait en production ; mesurer travail, mémoire et temps contrôlé. Ne pas
   activer les prototypes privés simplement parce qu'une scène devient verte.

Les cinq [ablations relatif/EES](../test/benchmarks/reports/cbs-relative-ablations-20261009/README.md)
ne débloquent pas les trois retours24 EES ; le repli du modèle n'est pas observé
sur le retour transformé refusé. Le retrait du matching échoue à une garde de
conservation des ressources. Les helpers restent donc composés et les anciens
contre-exemples du différé restent exigés pour tout nouvel essai.
Le [profil des bornes EES](../test/benchmarks/reports/cbs-ees-bound-profile-20261009/README.md)
mesure seulement0,97/2,16/1,66% du quota sur les états en file des trois refus.
La différence de parcours et les charges hors préparation restent à attribuer ;
aucune nouvelle préparation différée intégrée.

La frontière du problème reste explicite : `noPath` signifie épuisement du
domaine admis, pas impossibilité dans le monde. Une interruption ou un quota
épuisé est un refus, pas une preuve d'impossibilité. Des routes absentes ou des
attentes intermédiaires demandent un contrat de génération/prévision physique.
Les huit grands cas exacts historiquement refusés restent ouverts ; ce
regroupement ne revendique aucun gain de travail, de temps ou de mémoire.

Les références de la reprise sont le [CBS original](https://ojs.aaai.org/index.php/AAAI/article/view/8140),
[CBSH2-RTC](https://github.com/Jiaoyang-Li/CBSH2-RTC) et
[EECBS](https://github.com/Jiaoyang-Li/EECBS), consultés le 9 octobre. Elles
distinguent la recherche de haut niveau des services de résolution sous
contraintes et des heuristiques. Leurs hypothèses de MAPF ne certifient pas
les corps, accélérations et actions physiques de RGN.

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

## Catalogues physiques et recalcul

Un catalogue préparé associe à chaque agent plusieurs
`NavigationPreparedReservation` dans un `NavigationPreparedReservationCatalog`.
Leurs propriétaire, révision, corps et observation doivent être identiques.
Sans destination explicite, les positions terminales doivent être identiques.
Une `NavigationReservationDestination` permet de capturer la région d'arrivée
réellement acceptée par le contrôleur : chaque position terminale doit alors
appartenir à cette région. Cela ne change aucun point de prévision ni aucun
contrôle de support ou de séparation.

`previewCbsReservationCatalog` calcule sans mutation et
`publishCbsReservationCatalog` publie atomiquement. Passer explicitement les
limites CBS, comme pour les fonctions autonomes à une seule route. Le résultat
contient les indices des routes retenues et le travail mesuré : admissions,
expansions, témoins de conflit, mémoire admise et somme des temps d'arrivée.

Engine produit lui-même les routes avec les profils, domaines, capacités et
contraintes de chaque agent, puis calcule leurs prévisions physiques complètes :

```cpp
NavigationReservationRouteCatalogSettings routes;
routes.routes(4).radius(1).bytes(64 * 1024 * 1024);
auto started = engine.navigateReservationCatalog(
    table, observations, destinations, routes, recovery);
auto rebuilt = engine.replanReservationCatalog(
    table, observations, routes, recovery);
```

La stratégie native `spatialExclusion` ajoute des requêtes fines qui évitent
une petite région et, si disponible, une cellule intérieure du corridor capturé
d'une feuille continue du chemin initial. L'identité retenue est celle du
provider, y compris lorsqu'une contrainte physique enveloppe son résultat.
Elle réutilise le
routeur, les politiques et les contrôleurs existants. Un candidat impossible
est ignoré ; un dépassement de quota ou une observation invalide refuse la
transaction. Les générations sont revérifiées avant la publication et seuls
les contrôleurs sélectionnés sont installés. Une action déjà engagée qui ne
permet pas ce remplacement reste un refus explicite.

Cette famille de génération est séparée du CBS : un adaptateur peut fournir
son propre catalogue préparé, et d'autres générateurs natifs peuvent être
ajoutés sans copier l'arbre de recherche. La stratégie actuelle n'énumère pas
toutes les classes de chemins possibles, notamment dans les espaces étroits.

Le CBS exact minimise la somme des arrivées sur ce catalogue fini et les départs
autorisés. Les attentes finales d'occupation ne constituent pas un coût de trajet.
La recherche partage ses oracles, objectifs et quotas entre ses domaines internes.
Quand les dates permettent des opérations temporelles exactes, elle partitionne
les choix de chemins puis les différences de départ. Un minorant de coût entre
paires disjointes accélère la recherche sans changer l'objectif. Des prévisions
strictement identiques peuvent partager un représentant ; son indice et ses
contrats hôtes restent ceux du catalogue fourni. Les cas hors des préconditions
de cette optimisation conservent la recherche générale, sans supprimer de chemin
ni réinitialiser les budgets.
[Contrats, oracles et replays conservés](../test/benchmarks/reports/physical-cbs-relative-domains-20260929/catalogs/README.md).

La famille `boundedArrival` est sélectionnable séparément de la génération des
routes. Elle réutilise le même moteur, les minorants admissibles, les conflits,
les partitions et la publication. Elle considère les nœuds dont le minorant
ne dépasse pas le facteur configuré multiplié par le minimum courant ; parmi
eux, elle privilégie le coût d'arrivée le plus élevé, puis le minorant le plus
faible et l'ordre d'admission. Cette préférence guide la recherche ; elle ne
certifie pas la faisabilité. Le plafond conservateur possède son facteur par valeur.

Pour un catalogue fini complet, une recherche réussie garantit une somme des
arrivées préparées au plus égale à `maximumObjectiveFactor` fois l'optimum de ce
catalogue. Elle ne borne pas le temps d'exécution observé, ni l'optimum de tous
les chemins du monde. Annulation, délai, nœuds, travail et octets peuvent toujours
refuser une recherche ; augmenter le facteur ne garantit pas sa terminaison sous
un quota. Les trajectoires restent soumises à la même certification physique.
Le facteur doit être fini et au moins un ; la famille exacte exige un.
Le mode borné exige IEEE binary64, un arrondi au plus proche et des subnormales
graduelles pendant la requête. Son admission refuse un environnement incompatible
avec `invalidRequest`, sans modifier le mode d'arrondi de l'appelant ; les callbacks
hôtes doivent conserver cet environnement pendant leur exécution.
Le schéma commun fournit les defaults exact/un. Au facteur un, la famille bornée
reprend l'ordre exact et son objectif ; les quotas restent identiques, tandis que
la disposition PMR de la file peut différer. Son retrait parcourt la file en
O(nombre de nœuds ouverts), sans nouveau contrôle géométrique non facturé.

```cpp
recovery.cbs(NavigationReservationCbsSettings{}
                 .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
                 .factor(1.25));
```

## Utilisation Java et C

Depuis ABI 1.123, `estimatedArrival` ajoute un guidage EES natif indépendant,
inspiré du [papier EECBS](https://doi.org/10.1609/aaai.v35i14.17466).
Il conserve le catalogue fini, le bas niveau exact, les partitions et le moteur
RGN. Il ne constitue pas le solver EECBS complet et n'utilise aucune bibliothèque
EECBS. Une seule collection PMR possède les nœuds ouverts : CLEANUP sélectionne
le plancher admissible, OPEN l'estimation apprise et FOCAL le nombre de conflits
dans le plafond estimé. FOCAL puis OPEN ne sont choisis que si leur coût réel
respecte le facteur multiplié par le plancher global ; sinon CLEANUP est choisi.

L'observation compte toutes les paires conflictuelles, en utilisant l'oracle et
le budget communs avant l'insertion. Elle n'ajoute aucune collision gratuite.
Les erreurs moyennes de coût/distance sont propres à la requête et mises à jour
après une expansion terminée, depuis le meilleur enfant effectivement inséré.
Les scores déjà insérés restent figés. Sans observation informative, le guidage
reprend le plancher ; un débordement d'estimation sature. Un sélecteur privé sans
capacité d'évaluation complète refuse ce mode avec `invalidRequest`.

Les garanties et limites du catalogue borné ci-dessus s'appliquent également.
Au facteur un, EES conserve l'objectif exact mais peut choisir un autre ordre
et consommer davantage de travail. Il ne remplace pas le réglage exact par défaut.
Son retrait coûte O(nœuds ouverts) et son stockage O(nœuds ouverts). Aucune
amélioration systématique de mémoire, de travail ou de temps n'est promise.
Les identités sont `estimatedArrival` en C++, `ESTIMATED_ARRIVAL` en Java,
`RGN_RESERVATION_CBS_SEARCH_ESTIMATED_ARRIVAL` en C et `estimated_arrival` dans
les documents/rapports Studio. Taille de structure et anciens préfixes restent
inchangés ; Java exige désormais le runtime ABI 1.123.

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

```java
var recovery = ReservationRecoveryConfig.configure(c -> c.cbs(s -> s
        .search(ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL).factor(1.25)));
```

Les constructeurs Java historiques à quatre/cinq champs conservent exact/un.
Le calcul reste natif.

En C, initialiser `RgnReservationCbsSettings` avec
`RGN_RESERVATION_CBS_SETTINGS_INIT`, puis renseigner
`RgnReservationRecoverySettings.algorithm = RGN_RESERVATION_ALGORITHM_CBS` et
`cbs_settings`. `rgn_reservations_preview_cbs` ne publie rien ;
`rgn_reservations_publish_prepared` publie selon l'algorithme configuré. Les
capacités des buffers de sortie sont vérifiées avant la publication. Les anciens
préfixes de la structure de récupération conservent le mode à priorités.
Depuis ABI 1.122, les réglages CBS ajoutent `search_algorithm`, `reserved` nul
et `maximum_objective_factor`. Utiliser `RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL`
et un facteur fini au moins un pour choisir cette famille. Les anciens préfixes
CBS 40/48 octets conservent exact/un ; celui de 48 conserve son contrôle d'exécution.
Une queue partielle entre les préfixes est refusée avant lecture.

## Studio

Le sélecteur de recherche et le facteur consomment le catalogue natif de capacités.
La scène, son snapshot et le rapport conservent `reservations.cbs.search_algorithm`
(`exact`, `bounded_arrival` ou `estimated_arrival`) et `maximum_objective_factor`. Les anciens documents
sans ces champs reprennent exact/un ; une famille inconnue ou un facteur invalide
est refusé. Le facteur de la famille exacte est fixé à un dans le panneau.

Le panneau des réservations propose `Priorites` et `CBS - departs physiques`, puis les quotas de
nœuds, d'expansions et de mémoire du CBS. La scène enregistre `algorithm` et
l'objet `cbs` ; le rapport de simulation enregistre les valeurs effectivement
utilisées. Le mode CBS prépare le groupe complet dès l'initialisation, même si
le nombre de permutations de priorités vaut un. Les agents exécutent les mêmes
prévisions et les mêmes contrôles de réservation que l'Engine.

## Annulation et délai

`NavigationReservationCbsSettings::control(QueryControl)` propage le contrôle
aux requêtes fines, aux prévisions, à la recherche CBS et au dernier contrôle
avant publication. En Java, `.cbs(c -> c.control(execution))` utilise
`ExecutionControl` et `CancellationToken` natifs ; `timeout(seconds)` borne
l'appel complet. Le transport C reçoit un `RgnExecutionControl` optionnel dans
`RgnReservationCbsSettings.execution` (ABI 1.117). L'ancien préfixe de 40 octets
reste accepté, sans lire ce nouveau pointeur.

Un contrôle annulé ou expiré refuse la publication avec `cancelled` ou
`timedOut`. Si l'ancien champ mémoire et le nouveau contrôle désignent deux
ledgers différents, la configuration est refusée ; aucun ledger n'est ignoré.
Ces contrôles ne donnent pas une garantie de préemption à l'intérieur d'un
callback hôte : ils sont revérifiés à son retour.

## Quotas et refus

`maximumNodes` borne les états admis dans l'arbre ; `maximumExpansions` borne le
travail de recherche et les comparaisons de segments. `maximumBytes` admet le
stockage de recherche, la validation, les prévisions de sortie et les requêtes
de publication. Le ledger partagé s'ajoute au quota local. Les dépassements
retournent `budgetExceeded`, sans horaires partiels ni publication du groupe.
Un refus budgétaire ne prouve pas l'absence de solution.

Pour le catalogue Engine, le quota de préparation couvre le stockage retenu
admis des candidats et des prévisions. La recherche reçoit le solde de ce quota
et son propre plafond CBS. Le ledger partagé peut contraindre les deux phases.
Les requêtes fines conservent aussi les budgets de l'Engine. Les allocations
transitoires des résultats du routeur, des contrôleurs et des captures ne sont
pas toutes imputées au quota de préparation ; les compteurs exposent la mémoire
admise, pas un pic global de toute la chaîne.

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

Les extensions `cbs-catalog` et `cbs-catalog-engine` ajoutent les alternatives
physiques, les groupes de 2/16/64 agents, les deux sens, les destinations
explicites et le remplacement des contrôleurs. `cbs-physical-corpus` prépare
les replays Dungeon/Undulating avec profils distincts, occupant tiers, suppression
de support, contraintes des déplacements exécutés et CSV natif. Leur dernier
checkpoint et leurs limites doivent être consultés dans le suivi PLAN-001 ;
leur présence dans l'arbre ne constitue pas à elle seule une validation.
