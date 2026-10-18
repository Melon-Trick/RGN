# Guidance stationnaire composée dans Studio

Lot PLAN-001 / ARCH-001 du 18 octobre 2026. Les membres bloqués hors de leur
région ne pouvaient pas utiliser le proposant natif public depuis Studio.
Une permission distincte compose désormais ce proposant avec la transaction
de freinage/publication et les contrôleurs natifs existants. Le terrain retenu
et les observations garées sont indépendants des anciens plans. Les buts,
précisions, occupations terminées et alertes natives restent conservés.

Ce lot livre une capacité supplémentaire dans le périmètre décrit ci-dessous.
Il ne clôt pas la congestion Ground ni PLAN-001/ARCH-001 et ne change pas le CBS.

## Contrat et architecture

- `allow_stationary_guidance` est persisté, distinct de la fin de cohorte,
  désactivé par défaut. `guidance_pair_checks` est un quota de préparation
  explicite par plan, issu du schéma partagé ; aucun ancien défaut n'est relevé.
- `IArrivalRecoveryPolicy` choisit éligibilité, capacités, cible et tentatives.
  `IArrivalPlanPreparation` prépare sans publier. Les deux stratégies ont leurs
  fichiers ; le coordinateur conserve freinage, read-set, stamps et swaps.
- Le proposant public C++/C/Java reste natif. Le support de trajectoire compose
  terrain et corps immuables via `stationary_sphere_chord.h`, aussi utilisé par
  le proposant. L'ancien calcul local concurrent est retiré ; pas de solveur copié.
- Un snapshot admis O(B) des B corps garés est partagé entre p plans, au lieu
  d'O(pB) copies. Chaque plan retient son support, ses contrôles et son payload.
  Préparation du graphe dense O(V²B), V≤4B+2, plus callbacks et recherche ; une
  requête de support parcourt O(B) corps, O(1) scratch, plus polls et contention.
  Le fingerprint est construit en O(B), retenu en O(1), puis lu en O(1) local.
  Les commentaires détaillent hypothèses, garanties et coûts exclus.
- Le terrain doit autoriser les requêtes concurrentes pour annoncer la capacité
  worker. Les crédits atomiques sont partagés, sans verrou autour des callbacks.
  La préparation cumule proposition, fitting et validation du contrôleur. Après
  préparation, chaque requête de support est sans recherche, bornée par les corps
  retenus ; les diagnostics cumulatifs n'expirent pas le plan. Les quotas natifs
  de prévision, de pas et de paires restent actifs indépendamment.
- Tous les remplacements sont préparés avant la publication de groupe. Aucun
  callback ne suit le dernier garde avant les swaps ; anciens contrôleurs et
  previews sont détruits après tous les swaps. Le rendu/timeline reçoit le preview
  du véritable plan natif, pas l'ancien chemin de requête.

Le [contrat produit](../../../../docs/studio_stationary_guidance.md) décrit les
capacités, budgets, ownership et refus. La revue détaillée est conservée dans
`evidence/architecture-review.json` de l'archive. ABI1.130, 560 exports C ; les
deux nouveaux défauts de configuration sont générés en C++/C/Java, sans nouvel ABI.

## Campagnes Studio Windows

La première matrice utilise le binaire Windows gelé SHA-256
`d6ad2e04d337d824f75c3dbb5e111cab79c4d417c10b621bad2f5abd2657b869`.
Après les gardes de révocation et de capacités, les **84 replays courants**
utilisent le binaire SHA-256
`ba3cfc9a4ce282f3b88ba9bf0d3b45b984f18d31444ced04b8f627e715939038` :
tous les faits natifs sont identiques aux rapports retenus, hors les six
chemins CPU explicités par la recette. Les audits de sécurité sont réutilisés
uniquement après cette égalité intégrale, sans exclure positions, mémoire,
compteurs de travail, arrivées, alertes ou verdicts. Commandes, empreintes
des scènes/rapports bruts et faits normalisés restent conservées ; les copies
courantes redondantes des gros rapports ne sont pas dupliquées dans l’archive.
Tous les essais utilisent les contrôleurs et trajectoires natifs. Les comparaisons
gardent chaque arrivée et chaque fin observée individuelle de leur contrôle.

Les six configurations à 64 sphères sélectionnent explicitement le graphe grossier,
la préparation3Mio, le placement en grille et l'observation après alerte jusqu'à
3600pas ; l'ordre inversé et la rotation sont des variations d'entrée. Les réglages
sont identiques entre les rôles, sauf la nouvelle permission. Aucun délai de
stall, budget de recherche ou seuil de collision n'est relevé.

| Lissage / entrée | Événements d'arrivée off→on | Fins observées off→on | Pas effectifs off→on | Publication |
| --- | --- | --- | --- | --- |
| 1 / original | 36→36 | 40→64 | 3600→1914 | 26 plans |
| 1 / ordre inversé | 31→31 | 33→44 | 3600→3600 | 31 plans |
| 1 / rotation | 18→18 | 25→44 | 3600→3600 | 39 plans |
| 9 / original | 38→38 | 64→64 | 2044→1731 | 24 plans |
| 9 / ordre inversé | 33→33 | 64→64 | 3222→1917 | 12 plans |
| 9 / rotation | 16→16 | 26→26 | 3600→3600 | refus `noPath`, aucun préfixe |

Les douze exécutions sont sûres selon l'oracle balayé conservé. **Tous leurs
verdicts restent `failed`** : des alertes de stall précèdent les fins tardives.
Le rapporteur s'arrête plus tôt lorsque tout le groupe est garé ; aucun faux
prolongement de trace ne transforme les nombres de pas en horizon identique.
Les chronos de ces campagnes concurrentes de compilation ne sont pas des preuves
de performance. Le maximum échantillonné de préparation de la transaction atteint
252068octets dans cette matrice ; les transitoires entre checkpoints peuvent
être plus hauts tout en restant admis au ledger. Ce n'est ni le pic complet ni le RSS.

Douze configurations historiques de porte, flux opposés et îlot à4/8 membres
passent dans les deux rôles, soit24 replays sûrs sans perte. Douze variantes de
capsules à8 membres (deux hauteurs, trois dynamiques, deux poses/ordres) passent
également dans les deux rôles avec observation et routage grossier explicites ;
aucune tentative de guidance n'y est nécessaire. Cela ne résout pas les deux
refus lents dans leur configuration historique.

Le rejeu **exact des douze anciens fichiers de capsules** conserve au contraire
leurs réglages d'origine, leur routage fin et leur arrêt sur alerte à1800pas.
Le contrôle est copié byte pour byte ; seul le grant est ajouté à l'autre rôle.
Tous les faits natifs hors six chemins de chronométrage et les seuls nouveaux
champs déclarés sont égaux :10 succès et les deux refus lents restent identiques
dans les deux rôles. Les anciennes scènes ne sont pas réinterprétées comme les
variantes grossières.

![Continuation originale](original.png)

![Ordre inversé, limite conservée](reverse.png)

Bleu : trajet natif ; rouge : position finale avec alerte historique ; gris
pointillé : région demandée ; vert : sous-région exécutée. Échelles communes par
comparaison. Le titre distingue fins au repos et événements d'arrivée.

## Cinq catégories de qualification

1. Contrats et refus :48 variantes de propriétaire (trois échelles, deux poses,
   deux ordres, deux lissages, capsules/boîtes), neuf refus généraux, douze refus de coûts/direction et quatre révocations finales, cibles/précisions
   conservées, terrain/stamp et ancienne route libérée. Tests du quota cumulatif
   de préparation, du fitting un check sous sa consommation mesurée, des contrôles
   possédés, de800 requêtes concurrentes et de la vraie capture worker native.
2. Consommateurs :57 contrats Windows initiaux avec Recast édité aller/retour,
   C11 et Java FFM/publication ; neuf contrats Studio finaux et desktop compilé
   après les corrections de préflight et de portée du quota. Les72 lignes
   géométriques publiques sont byte-identiques à la référence avant extraction.
3. Matrices réelles : campagnes et anciens refus détaillés ci-dessus, oracle de
   sécurité et garde de progression pour chaque membre ; les succès finis
   n'établissent aucune garantie universelle de progression.
4. Portabilité, concurrence et revue : six unités de production strictes passent
   dans le filtre déclaré. Maximum cognitif mesuré des nouvelles implémentations20,
   support19 ; coordinateur existant23. Les mesures ne constituent pas un audit
   statique global. Qualification Linux et sanitaires complémentaires ci-dessous.
5. Non-régression et profils : contrôles fonctionnels et ressources, références
   gelées, protocole commun de timing et captures CPU détaillés ci-dessous.

## Portabilité et consommateurs finaux

Le build Linux complet initial passe, mais sa campagne reste en échec **56/57** :
le garde de frontières dépassait30s. Ce résultat n’est pas réécrit. Le correctif
indépendant du cache de chemins (`fe231674`) réexécute ce garde sous le même délai.
Le [rapport propriétaire](../studio-boundary-resolution-20261018/README.md)
conserve le timeout et ses contrôles rouges/verts.

La campagne Linux finale passe9/9 sur le code courant. La campagne intermédiaire
de révocation passe également9/9 avec Gradle `nativeTest`, FFM et publication
locale ; les changements ultérieurs touchent seulement Editor et la description
du budget. Les constantes générées C++/C/Java restent byte-identiques. Le C11
courant rejoue72 cas/288 points ; résultats, travail et bits float32 concordent
avec les observations Java Linux retenues. Aucun second compilateur Java isolé.
Windows passe9/9 après le dernier garde de capacités et compile le desktop.

GCC, Clang et ASan/UBSan ciblés ont chacun14 reçus passants : six unités de
production, deux fixtures, deux archives copiées, deux liens et deux exécutions.
Les autres objets du SDK/Jolt restent non instrumentés ; ce n’est pas une
qualification sanitaire de l’ensemble du processus. Six unités strictes et la
mesure cognitive du périmètre passent. Les références utilisent les archives
du même build final Linux, sans mélanger les versions du layout d’ActorState.

Les douze rôles Linux à64 sphères conservent les pas et résultats individuels
Windows. Dix rapports sont égaux hors CPU. Mode1/inversé présente, dans les deux
rôles, les mêmes écarts sur la distance et la trace du membre47 ; écart maximal
de coordonnées **1,9073486328125µm**. Aucun seuil n’est modifié ; aucune égalité
bit à bit générale des simulateurs n’est revendiquée.

## Non-régression et attribution CPU

Les21 contrats absolus historiques passent sous leurs seuils inchangés, streaming
inclus pour cette reconstruction. Cela ne transforme pas les refus des anciennes
campagnes en passages. Le parent direct `fe231674` est reconstruit aux mêmes
options : même archive SDK courante, remplacement du seul objet natif modifié
par sa source parent, mêmes objets de workload, baseline et arguments. Les21
exécutables sont **byte-identiques** au candidat. L’ancienne comparaison avec
un SDK à historique de compilation différent est conservée mais non qualifiée
pour attribuer du temps à ce lot. Aucun accélérateur natif n’en est déduit.

Douze configurations désactivées sont rejouées avant/après sur le même filesystem
Linux, contre le rapporteur pré-feature retenu. Tous les faits natifs concordent,
hors CPU et les seuls nouveaux champs explicitement vérifiés désactivés. Le
comparatif isolé utilise la policy commune inchangée : un échauffement, huit
rondes, contrôle de référence, affinité CPU et mêmes faits à chaque exécution.
Le résultat précis reste dans `qualification.json` et `evidence/timing/regression.json`.

Deux profils intégrés sont capturés au CPU-clock249Hz avec piles DWARF, sur les
scènes Linux mode1 originale et inversée, grant explicite,3Mio et100000checks
de préparation par plan. Chaque rapport est égal hors CPU à sa matrice : les
verdicts failed, compteurs et fins observées restent conservés. Les captures
n’indiquent aucune perte d’échantillons et aucune pile inconnue. Les périodes
CPU et fractions inclusives sont retenues ; les frames peuvent se recouvrir et
une fonction absente peut être inlinée. Les perf.data restent hors Git, avec
chemin et empreinte. Ces captures attribuent le coût, sans comparaison de vitesse
avant/après ni affirmation d’optimisation exhaustive.

[Flamme originale](original-flamegraph.svg), [flamme ordre inversé](reverse-flamegraph.svg).

## Essais refusés conservés

Le premier essai Windows ne trouvait pas le runtime MinGW ; aucune exécution
native valide n'en est tirée. Une compilation initiale manquait un import de
`MemoryBudgetExceeded` ; les diagnostics stricts initiaux et les gardes rouges
restent retenus. Le test worker initial donnait à une occupation garée une
préférence non nulle tout en omettant son contrôleur : le natif le refusait
correctement ; la fixture reproduit désormais l'occupation nulle réelle.

Une première intégration découvrait l'incompatibilité du graphe fin **après**
freinage, réinitialisait le progrès et perdait des fins historiques. Le préflight
de capacité/ledger est maintenant exécuté avant tout freinage ; garde conservé.
L'essai suivant utilisait le quota de préparation comme budget de durée de vie :
à100000 checks, un support installé refusait ses propres contrôles d'exécution.
Cet essai régressif est rejeté, et son rapport conservé. La portée du quota est
celle explicitée plus haut ; aucune limite de sécurité n'est retirée.

Les quatre révocations au dernier callback de stamp exposaient un grant lu trop
tôt ; le coordinateur retient maintenant l’identité du champ et relit sa valeur
après tous les callbacks. La fixture isolée échoue avant le correctif. Les douze
refus de coûts/direction échouaient aussi avant le préflight ajouté. Ces preuves
rouges, leurs sources parent et les versions vertes sont conservées.

Une recette shell initiale comportait des CRLF ; un premier lanceur de replay
supposait seulement les codes0/1, alors que le rapporteur utilise3 pour une
navigation réussie avec physique hôte non certifiée. Ces erreurs de recette sont
conservées et corrigées, sans qualifier de physique externe ni relancer un job
encore vivant. Les essais d’import/fixture et d’instrumentation intermédiaires
restent distincts des campagnes finales.

La première tentative WSL de métadonnées Git relisait le checkout partagé via
Git Linux et a été interrompue avant compilation. La campagne courante utilise
un pont de lecture vers Git Windows pour les métadonnées de ce même checkout,
sans changement de format/index/configuration Git ni contournement de garde.

## Limites et suite

Une tentative par propriétaire préparé. Le graphe géométrique ne représente pas les coûts
pondérés d’une requête source, ses états cinématiques ou une direction finale
imposée : ces exigences refusent avant freinage. Leur prise en charge reste ouverte. La guidance attend que tous les membres
encore actifs soient `stalled`, avec une occupation terminée et un membre hors
région. Elle ne déplace pas de voisin garé. Le graphe fini de coins n'est pas
complet, et `noPath` n'est pas une preuve d'impossibilité géométrique. Le graphe
fin, les modes matériels indisponibles, ledgers distincts et observateurs sont
refusés explicitement ; aucune substitution CPU ou configuration cachée.

Restent notamment les membres non terminés des variantes inversées/tournées,
les deux refus lents historiques des capsules, les neuf contre-exemples locaux,
grandes réservations, orchestrations physiques C/Java à huit, corps mixtes/inclinés,
autres domaines et physique hôte. Réservations, formations, programmes répétés,
actions/modèles et politiques hôtes ne sont pas couverts par ce propriétaire.
Toute occupation activée doit appartenir au groupe gardé ; un corps étranger
ne peut pas être silencieusement omis. Desktop compilé, aucune session GUI
interactive qualifiée. Aucun gain CPU global revendiqué.

Le quota mémoire s’applique au ledger de chaque propriétaire de préparation.
Les payloads préexistants admis ailleurs ne sont pas refacturés et peuvent se
superposer pendant un remplacement ; ce n’est pas un plafond global de scène.
La clarification du schéma ne change aucune valeur ni aucun octet des constantes
générées C++/C/Java (identité conservée).

Résultat du protocole temporel commun :

```json
{
  "passed": true,
  "reference_median_ms": 6427.033742500498,
  "candidate_median_ms": 6584.154408497852,
  "maximum_allowed_median_ms": 7069.737116750549,
  "maximum_median_regression_percent": 10,
  "jitter_allowance_ms": 5,
  "candidate_within_limit": true,
  "distributions": {
    "reference": {
      "count": 8,
      "min_ms": 6308.237425997504,
      "median_ms": 6427.033742500498,
      "max_ms": 8178.247488001944,
      "median_absolute_deviation_ms": 99.91633350000484
    },
    "candidate": {
      "count": 8,
      "min_ms": 6254.302399996959,
      "median_ms": 6584.154408497852,
      "max_ms": 9147.981743997661,
      "median_absolute_deviation_ms": 287.93094599677715
    },
    "reference_control": {
      "count": 8,
      "min_ms": 6322.500959999161,
      "median_ms": 6524.831835497025,
      "max_ms": 8458.51397899969,
      "median_absolute_deviation_ms": 169.75724149597227
    }
  },
  "reference_control": {
    "passed": true,
    "forward": {
      "passed": true,
      "reference_median_ms": 6427.033742500498,
      "candidate_median_ms": 6524.831835497025,
      "maximum_allowed_median_ms": 7069.737116750549,
      "maximum_median_regression_percent": 10,
      "jitter_allowance_ms": 5
    },
    "reverse": {
      "passed": true,
      "reference_median_ms": 6524.831835497025,
      "candidate_median_ms": 6427.033742500498,
      "maximum_allowed_median_ms": 7177.315019046729,
      "maximum_median_regression_percent": 10,
      "jitter_allowance_ms": 5
    }
  },
  "verdict": "passed"
}
```

Attribution inclusive des deux profils (pourcentages recouvrants) :

| Frame | Original | Inversé |
| --- | ---: | ---: |
| `StationaryGuidanceSupport` | 17.493% | 19.407% |
| `StationaryPreparation` | 0.256% | 0.121% |
| `NativeRestedArrivalRetarget` | 0.278% | 0.135% |
| `proposeNavigationStationaryGroundRoute` | 0.256% | 0.121% |
| `buildArcs` | 0.000% | 0.000% |
| `forecastIntentActor` | 31.952% | 28.078% |
| `certifyIntentPair` | 1.581% | 1.902% |
| `rolloutMotion` | 0.000% | 0.000% |
| `improveStops` | 42.290% | 45.327% |
| `prepareActorCommands` | 7.668% | 5.381% |
| `auditFrame` | 3.396% | 3.088% |
| `saveRunReport` | 0.384% | 0.378% |

Archive vérifiée : [validation.tar.xz](validation.tar.xz), 52079832 octets ; SHA-256 `66a30d25f12081b59d32fdf592ef0b7ada27219b5aa16b62b1bd7b745e613337`. 2643 entrées relues contre le manifeste. Aucun exécutable, objet ou perf.data brut ajouté à Git.
