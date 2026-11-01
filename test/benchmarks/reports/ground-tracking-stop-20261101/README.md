# Admettre le suivi avec sa continuation d'arrêt

1er novembre 2026, ARCH-001/KIN-001 ; parent `81b3abb6f`.

La matrice privée Ground termine désormais **15/15 allers-retours par OS**,
contre14/15. Le cas masse3/sans amortissement, auparavant refusé au pas390,
termine en**1551 updates physiques** et3553707 opérations. Les96 anciens
parcours terminent aussi. Les limites natives,2048 pas par jambe,81 920 000
crédits et8+64 pas de continuation sont conservés. Aucun réglage SDK n'est relevé.

## Cause et composition

Un pas immédiatement admissible pouvait quitter un état où un arrêt respectant
le jerk réel restait possible. Le consommateur prépare maintenant une séquence
composée : première commande de suivi immuable, puis proposition d'arrêt. Le
noyau commun certifie la dynamique réelle, le support balayé et le repos sur
la séquence entière, depuis la même capture. Le contrôleur conserve son
checkpoint jusqu'à l'application ; les candidats ne déplacent pas le World.

La continuation n'est retenue qu'après égalité exacte entre la première
observation prédite et l'acquittement physique. Un nouveau candidat refusé
sélectionne explicitement cette continuation possédée. Son suffixe entier est
revalidé avant chaque unique application World, avec la source réelle actuelle.
L'initialisation d'une exécution d'arrêt possède aussi son propre contrôle.
Un refus fatal n'est pas transformé en retry. Après repos réellement observé,
le même Intent de fixture autorise la poursuite, dans les crédits et l'échéance
initiaux ; aucun nouveau chemin, grant, reset de vitesse ou arrêt instantané.
Le repos reste distinct d'une arrivée au but.

`GroundStoppingFamily` et `GroundContinuationJourney` sont des contrats
statiques explicites. La composition de fixture choisit la fabrique du profil
raccordé existant ; l'orchestrateur ne connaît aucune identité de scène, masse
ou mode. La substitution de fabrique/les valeurs possédées sont vérifiées ;
aucune qualification physique générale d'une autre famille n'est déduite.
Le sélecteur d'intention inchangé appartient maintenant à cette composition.
Le diagnostic de refus est déplacé vers son reporter existant, sans autre
recherche ni changement de sa grille. La fixture reste sous600 lignes.

## Crédits et frontières d'application

`PhysicsBranchWork::withReserved` réduit temporairement le plafond visible par
tous les emprunteurs du même ledger. Portées synchrones/LIFO, exceptions
originales, aucun callback retenu ; restaurer le plafond ne rembourse jamais
les opérations consommées. Les scopes imbriqués ne peuvent pas augmenter le
plafond courant. Le travail de l'arrivée est protégé lui aussi.

Pour N commandes d'arrêt, la réserve est `N*(N+1)/2 + 7*N + 1` opérations :
rejeux des suffixes, captures/worker, applications/validations de source et
certification initiale indépendante. Les calculs refusent les débordements.
Pour72 commandes,3133 opérations sont protégées ; deux opérations d'application
du suivi sont réservées en plus avant sa préparation. Ce sont des comptes
structurels des API, pas des réglages de comportement ou une borne de temps CPU.
Les coûts du solveur, des callbacks, allocations et récupérations restent séparés.

Les nouveaux contrats réels commencent par un suivi effectivement mobile,
puis ne laissent disponible que la réserve dérivée. La nouvelle préparation
refusée pour quota laisse encore72 applications d'arrêt possibles, avec
**3133 crédits exactement consommés**, sur six variantes par OS.432 pas réels
d'arrêt par OS, aucun état réinjecté, aucune arrivée fictive loin du but.
La même origine/validation World et la frontière hôte/acquittement restent en
place ; une exception n'autorise aucune hypothèse de rollback de la physique.

## Validation et coût assumé

Huit seuls CTests Lab par OS couvrent quinze variantes : sphère, capsule fine,
capsule large, masse/amortissement, gravité oblique, trois échelles et les vrais
modes linear/Hermite/naturel11. Les trois seuls contrats directs sont repris
après le test réel de quota et la vérification explicite du reçu. GCC avait
signalé un pointeur potentiellement nul dans l'accès à ce reçu : le type du
variant est désormais vérifié avant accès, sans suppression de warning.
Les échecs de compilation/revue initiaux restent dans la preuve.

Les48 anciens parcours par OS ont été exécutés avant cette dernière clarification
du reçu et l'ajout des seuls contrats de quota ; leurs images et sources propres
sont hashées. Aucun calcul de suivi/physique n'est modifié ensuite. Tous terminent
sous leurs échéances, maximum3939 updates par épisode et8610142 opérations.
Les96 CSV changent au moins par les crédits de prévision ; plusieurs trajectoires
et nombres de pas changent réellement. Les arrêts conservateurs peuvent coûter
plus de pas et de travail. `comparison.json` détaille les valeurs avant/après ;
aucun seuil assoupli, aucun gain CPU annoncé. Les octets déclarés capture/worker
restent identiques ; états d'orchestration fixes en valeurs, sans worker/World
supplémentaire ou historique de trajectoire alloué. Premier certificat chaud
O(N), sinon recherche bornée O(E*N), exécution conservatrice O(N²) ; coûts externes
exclus comme documenté dans l'implémentation.

![Observations physiques du cas corrigé](tracking-stop.png)

Bleu : parcours corrigé ; orange :360 applications réelles d'arrêt ; gris :
ancienne observation arrêtée au refus.1552 frames jointes sans interpolation,
deux arrivées. Certains diagnostics d'arrêt ont six chiffres significatifs :
leur provenance et les doublons vérifiés sont conservés ; aucune borne de jerk
n'est calculée à partir de ces valeurs arrondies. Les tests vérifient les valeurs
natives exactes. La figure a été inspectée.

Qualification limitée au World fixe/sérialisé et à cette famille de propositions.
Contacts inconnus, perturbations en vol, dense, actions et ports publics restent
ouverts. Aucun mode physique public, passage Java/Studio ou garantie universelle
de progression. ARCH-001/KIN-001 restent ouverts ; compteur128/222 inchangé.

Sources, commandes, négatifs, comparaisons et image sont indexés SHA-256 dans
l'archive. Les builds sont réutilisés, sans copie de SDK/binaire/worktree.
Le scratch a dépassé transitoirement son plafond16MiB de1 276389 octets lors
de la collecte finale ; l'écart est conservé, sans relever le plafond. Les sorties
closes sont compressées/vérifiées et les duplicatas non exécutés retirés après
comparaison. `storage.json` décrit le retrait exact et les limites de `/tmp`.
`python -B verify.py` vérifie les preuves retenues sans compilation.
