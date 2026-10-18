# Routes fixes, départs finis et alternatives géométriques

Diagnostic du 18 octobre 2026 sur `ff4f9a1c`, après livraison de la
[composition initiale](../ground-initial-reservations-20261018/README.md).
Les nouvelles mesures concernent Linux x64 GCC13 et les entrées retenues de
contre-flux Ground ; elles ne constituent pas une qualification générale de foule.
Aucun code de production, budget, défaut, contrôle de collision ou ABI ne change.
`remaining` reste à 108 cases cochées et 104 ouvertes.

## 1. Composition produit réelle à 64

24 démarrages combinent deux placements (grille tangente, périmètre à coût
minimal), quatre réservations (priorité, CBS exact, borné facteur 1,25,
catalogue borné) et trois variantes (originale, ordre inversé, quart de tour
et translation). Les scènes dérivent des replays conservés du noyau de freinage.
Le choix de réservation, le départ différé et le placement sont explicites ;
les deux permissions de remplacement dynamique restent désactivées.

Les plafonds numériques conservés comprennent 100 ticks de départ à 1/60 s,
65 536 points, 16 384 pas prévisionnels, 64 acteurs, un million de contrôles,
4 096 nœuds et 64 MiB CBS. La préparation de placement reste à 3 MiB et
quatre options ; le catalogue à quatre routes/64 MiB. Rayon, marge de 0,05 m,
profils, terrain, objectifs et maintien final nominal d'une seconde sont conservés.
Le facteur 1,25 est le choix explicite des modes bornés, sans augmentation de quota.

| Résultat initial à 64 | Cas |
| --- | ---: |
| Placement périmétrique refusé géométriquement | 12 |
| Priorité sans créneau | 3 |
| Catalogue sans admission | 3 |
| CBS : horaire de freinage seulement | 6 |
| Trajet collectif admis | 0 |

Les six horaires de freinage sont des réservations valides de corps immobiles,
pas des solutions des trajets. Leur exécution demandée sur 3 600 pas refuse
la reprise avant le premier pas physique : zéro arrivée, zéro terminal observé,
`reservation_recovery_failed`. Les audits indépendants des corps initiaux passent ;
ce résultat à zéro déplacement ne qualifie aucune trajectoire collective.
Les rapports initiaux sans alerte restent `incomplete`, jamais annoncés comme réussis.

Ces appels passent par le vrai rapporteur produit. Ils n'utilisent pas le maintien
privé jusqu'à 275,733 s du diagnostic antérieur. Le contrat CBS conserve ses propres
règles de maintien commun des destinations ; ce diagnostic ne les affaiblit pas.

## 2. Réduire la population ne suffit pas

48 autres démarrages reprennent la même matrice à huit et seize acteurs,
échantillonnés par le helper partagé `crowd_scenarios.configure`. Tous les réglages
de réservation et placement restent identiques ; les acteurs choisis conservent
leurs profils, départs et buts. Le placement géométrique passe dans ces 48 cas.

Les 12 cas priorité refusent le créneau ; les 12 catalogues refusent l'admission ;
les 24 cas exacts/bornés admettent seulement le freinage. Aucun trajet collectif
n'est admis. Le producteur distingue explicitement l'admission d'un horaire de
freinage de celle d'un trajet ; il ne compte pas ces horaires comme arrivées.
Les 24 refus ultérieurs de reprise à 8/16 ne sont pas exécutés ici : seule leur
admission initiale est observée. Les six reprises réellement exécutées sont celles à 64.

## 3. Témoins natifs exhaustifs sur les départs

Un exécutable diagnostique lié au SDK courant capture les mêmes contrôleurs
placés avant admission temporelle, via le démarrage sans réservations. Pour
chacune des douze variantes exactes à 8/16 (deux placements, trois poses), les
routes spatiales, positions initiales et régions sont comparées exactement aux
rapports produit avec réservations. Tous les prévisionnels physiques natifs réussissent.
Le diagnostic ne publie aucun mouvement dans le produit.

Il soumet les horaires physiques aux vraies opérations `reserve`/`check` de
`NavigationReservations`, avec les rayons et la marge du propriétaire. Chaque
paire est observée pour 201 écarts relatifs de départ. Dans chaque variante,
une paire sans écart admissible est ensuite contrôlée pour **toutes les
101 × 101 = 10 201 combinaisons absolues**, avec leurs attentes initiales.
Les douze témoins n'ont aucune combinaison admissible : 122 412 contrôles
absolus. Les 888 paires examinées produisent aussi 178 488 contrôles relatifs.

| Population / placement | Paires bloquées, originale / inversée / transformée |
| --- | --- |
| 8 / grille | 3 / 3 / 2 sur 28 |
| 8 / périmètre | 1 / 1 / 1 sur 28 |
| 16 / grille | 8 / 8 / 11 sur 120 |
| 16 / périmètre | 7 / 7 / 7 sur 120 |

![Routes natives et départs incompatibles](departure-witness.png)

Rond : départ capturé ; étoile : place attribuée ; traits : routes spatiales
capturées, sans exécution revendiquée. À droite, chaque combinaison de départ
autorisée est en conflit natif pour la paire représentée. Même échelle métrique
sur les axes spatiaux. La matrice uniforme découle des 10 201 refus observés.

La preuve exhaustive utilise le maintien terminal nominal d'une seconde,
sans prolongation artificielle. Ajouter le maintien commun exigé par CBS ne peut
supprimer ces collisions. Elle démontre l'impossibilité dans **ces routes et cette
fenêtre de départ**, pas celle d'autres routes, d'arrêts intermédiaires ou d'un autre
contrat de planification. Aucun besoin de relever le budget de recherche n'est
établi pour ces témoins : une paire incompatible suffit à refuser le groupe.
La preuve ne couvre pas exhaustivement les paires de la cohorte à 64.

## 4. Pourquoi le catalogue n'apporte pas de détours ici

Les quinze catalogues à 8/16/64 conservent exactement une route par acteur :
leur base. Un overlay privé ajoute seulement des traces de refus dans le
consommateur du catalogue ; les sources et archives produit restent intactes.
Les exécutions tracées à 8, 16 et 64 acteurs conservent tous les faits natifs
des rapports non instrumentés, hors les familles CPU déclarées et
`reservations.recovery_ms`.

Les **264 alternatives** tracées (24 + 48 + 192) sont toutes refusées dans
`planLeg`, avec `PathStatus::noPath`, `route_unavailable` et
`custom policy rejected reconstructed path`. Le rejet précède le confinement
de la région d'arrivée et la prévision physique du candidat. Le problème observé
porte donc sur la production des routes spatiales alternatives ; la recherche CBS
ne reçoit pas ces détours. Le code de politique valide sa sortie et refuse
correctement le chemin reconstruit qui la viole.

Cette trace ne prouve pas encore quelle modification de recherche ou de
reconstruction doit produire un détour admissible. La prochaine correction
doit traiter cette cause dans les services natifs partagés et sous un contrat
explicite, en conservant les refus, les régions attribuées et les plafonds.
Ne pas desserrer la politique ni déplacer le travail dans Java ou Studio.

## Preuves, reproduction et limites

`validation.tar.xz` conserve les 72 scènes et rapports initiaux, six exécutions
de reprise, douze preuves de paires, trois traces du catalogue, scripts de
reproduction, logs de compilation, identités et image inspectée. Son manifeste
vérifie tailles et SHA-256 ; `qualification.json` distingue chaque périmètre.
Les binaires ne sont pas embarqués ; les producteurs exigent les arbres/SDK
et entrées de référence indiqués dans leurs recettes. Les rapports actifs WSL
sont écrits sous `/tmp` puis copiés après la terminaison de chaque processus.

Les recettes sont `run_initial.py`, `run_execution.py`, `run_scale.py`,
`build_pair.py`/`run_pair_matrix.py`, puis `build_trace.py`/`run_trace.py` dans
le dossier de diagnostic conservé. Le renderer réutilise le lecteur partagé de
`tools/visualization`. Les modes observés et leurs plafonds sont dans chaque scène.

Aucune nouvelle qualification Windows, macOS, ARM64, GUI interactive, physique
hôte, ASan/UBSan, parité Java ou mesure comparative de performance n'est ajoutée
par ce diagnostic sans modification de production. Les contrats positifs et
régressions Windows/Linux du commit `ff4f9a1c` restent datés dans leur rapport.
Les nouveaux résultats négatifs ne les remplacent pas. Ground, PLAN-001 et
ARCH-001 restent partiels ; les grands optimums exacts CBS demeurent hors des
critères de clôture du mode borné accepté.
