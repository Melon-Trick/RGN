# Service privé : préfixe de suivi puis arrêt retenu

ARCH-001/KIN-001 — 2 novembre 2026 ; parent `bbd4a3867`.

`GroundCapturedTrackingSource` possède la composition du préparateur capturé
déjà utilisée dans le témoin d’arrêt. Son consommateur dépend du contrat de
préparation seul : aucun World, Engine, application ou faux port d’arrivée.
La même vue remplace l’adaptateur local du test précédent. Le noyau physique,
la sélection terminale et le ledger restent leurs propriétaires existants.

`GroundTrackingServicePreparation` invoque cette préparation et la certification
du suffixe depuis le contrôleur effectif du Service. Ses dynamiques sont celles
de cet appel ; grille, source observée, dérivée et sept composantes du contrôle
doivent correspondre à la capture et au reçu précédent. L’origine vient du
préparateur natif ; aucun compte de travail ne permet de l’inférer. Les choix
différé/arrêt/refus restent typés, sans seconde tentative dans ce producteur.

`GroundStoppingServicePreparation` prépare le même arrêt déjà retenu, dans la
lease non déplaçable fournie par la frame. L’orchestration choisit explicitement
cette étape ; aucune publication refusée ne la déclenche implicitement. Même
contrôle initial, même replay complet du suffixe, finalisation native partagée,
puis application et acquittement historiques chez leur unique propriétaire.

## Validation ciblée

Les arbres Windows/Linux existants sont réutilisés par
`tools/test/development.py` : scopes explicites `lab-physics-branch` et
`lab-terminal-profile`, trois seuls CTests avant/après. Après les réparations
d’includes et de passage de vue relevées en revue, seule la branche physique est
reconstruite et rejouée. Les diagnostics initiaux de revue restent dans
l’archive ; les dix décisions finales strictes/
cognitives passent sur les empreintes des sources effectivement reconstruites.

Par OS :54 cas/cinq catégories, trois échelles et deux orientations. Six
parcours appliquent chacun un préfixe de suivi puis72 pas d’arrêt ;24 cas
refusent après un vrai préfixe mobile,24 avant tout mouvement. Au total462
applications réelles :30 de suivi et432 d’arrêt. Les catégories de refus sont
réservation conflictuelle/périmée, source vivante modifiée, gate hôte et quota.
Chaque application admise correspond exactement au corps publié ; les refus
préservent l’observation, l’élan et l’absence d’acquittement.

Le tube entier du préfixe et de l’arrêt est prévu et réservé avant publication,
avec le même backend/ledger et un contrôleur de référence sous rollback. Il
n’est jamais remplacé ou élargi par frame. Le contrôle de source dans la fixture
de mutation est une vérification supplémentaire explicitement payée, sans
application ni renouvellement de la source ; le chemin historique de suivi
conserve son exception d’application non acquittée, l’arrêt son refus typé brut.

Les anciennes sorties des trois CTests et les deux CSV par OS sont identiques :
11623 lignes Windows et11845 Linux. `qualification.json` archivé donne leurs
empreintes. La
sortie de branche finale est exactement celle du candidat. Le corps du helper
de réservation entier reste identique : seule sa signature est généralisée aux
séquences et règles déjà contractuelles, pour éviter une copie du forecast.

## Limites et ressources

Ce témoin choisit explicitement l’arrêt après son préfixe. Il ne qualifie pas
encore la sélection et les alternatives arrêt/arrivée dans un unique callback,
ni un trajet complet vers le but. Les six arrêts finissent réellement au repos
hors du but ; le Service reste followingPath/model/advanced, sans inventer une
arrivée logique ou un parking physique indéfini. Les segments sphériques des
réservations ne certifient pas une enveloppe Jolt continue entre observations.
Dense, perturbations de trajet et ports publics restent ouverts.

Aucune nouvelle API/ABI C++/C/Java/Studio ou optimisation. O(1) propre aux vues/
dispatch, coûts existants de fit/continuation/replay inchangés et séparés des
callbacks, backend, allocations/libérations. Aucun gain CPU annoncé, aucun
défaut ou budget relevé. `remaining` reste128/222 et11 tickets actifs.

Scratch dédié plafonné à16MiB, sorties terminées compressées et vérifiées,
archive relue avant retrait du seul scratch. Arbres configurés conservés,
aucun SDK/source dupliqué. `storage.json` indique les mesures et la portée du
contrôle Linux final. Exécuter `python -B -X utf8 verify.py` dans ce dossier
pour vérifier les preuves retenues.
