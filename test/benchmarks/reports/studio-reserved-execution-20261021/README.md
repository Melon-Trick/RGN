# Exécution réservée native dans les acteurs Studio

Qualification du 21 octobre 2026, parent `9bde7428`, PLAN-001 / KIN-001 / ARCH-001.
Le Runner exécute maintenant des routes indépendantes **déjà réservées** avec
`ReservedMovementContinuation`. L'adaptateur Studio transmet les observations
complètes et les propositions natives, puis la publication corporelle partagée
applique toute la frame avant acquittement. Le contrôleur source reste une
source de préparation/support ; il n'est pas exécuté une deuxième fois.

Cette livraison ne construit pas l'ordre, les dépendances ou les occupations
futures nécessaires aux neuf grands refus Ground. Aucune case supplémentaire de
`remaining.md` n'est close. Le périmètre CBS borné accepté reste inchangé ; les
huit optimums exacts ne sont pas déclarés résolus.

## Contrat et architecture

- [Contrat utilisateur et limites](../../../../docs/studio_reserved_execution.md).
- `IReservedActorContinuation` : capture, avance, emprunt des frames, acquittement,
  audit et révocation ; implémentation dans `coordination/reservations`.
- Cible autonome `rgn_editor_actor_continuation`, sans Runner, document ou Jolt.
  Les contrats d'état acteur gardent leurs dépendances de valeur existantes.
  Le garde suit les includes transitifs et refuse orchestrateurs et backends
  concrets ; ses nouvelles fixtures comprennent les dépendances indirectes.
- Le Runner compose admission, capture, certification, publication et terminaison.
  Le noyau natif, le contrôle cumulatif et l'intégrateur ne sont pas recopiés.
- `MovementContinuationAccess::progress` est un port privé de diagnostic par valeur,
  sans transfert de contrôleur, route ou curseur. ABI publique 1.136 inchangée.
- `observeActorPose` partage l'autorité entre support, publication et contrôle
  corporel : modèle, état complet proposé, position d'action, physique ordinaire,
  commande réservée. Une observation absente ne devient pas une vitesse nulle.

Pour N emplacements d'acteur et M membres capturés, le staging hôte parcourt
O(N+M) éléments ; indices/bindings/buffers de renouvellement retiennent O(M).
Les frames natives sont empruntées, les routes ne sont pas recopiées à chaque pas.
Les coûts natifs, oracles, transactions de table, physique, allocation et
réclamation restent distincts. Ce découpage ne revendique aucun gain CPU global.
Les commentaires propriétaires précisent les coûts des opérations concernées.

## Cinq catégories de validation

| Catégorie | Périmètre vérifié | Preuve retenue dans `evidence.zip` |
| --- | --- | --- |
| États, attentes et ownership | 12 variantes : trois échelles, deux sens, linéaire/Hermite ; comparaison complète à un propriétaire natif indépendant à chaque frame, progression, repos, membre fixe avec zéros signés, acteur désactivé, crédits rendus | `validation/*/tests.xml`, `sanitizer/`, sources des deux contrats |
| Refus et publication | Cinq axes annulation/révision/support/révocation/horloge ; capture à un octet, programme répétitif, avance réentrante, exception non standard, synchronisation physique refusée ; quatre catégories de refus du vrai Runner | `red/`, `validation/windows-final/`, `runtime/`, `memcheck/` |
| Consommateurs et historique | Six replays Ground transformés par échelle/sens/ordre, corps capsule/boîte ; Volume avec membre fixe et désactivé ; ancien codec, trois plafonds, durées invalides, douze variantes contre une paroi ; suites actions/formations/intents et Recast édité aller/retour | `validation/`, `historical/`, `visual-inputs/`, figure |
| Configuration et frontières | Permission explicite, ledger/délai choisis, constantes générées C++/C/Java ; snapshot, codec schéma9 conservant8, panneau et rapport ; GCC Windows/Linux, dix unités Clang/tidy, format sur 35 C++, gardes ABI/Java et FFM/publication locale | `review/`, `format.json`, `boundaries.json`, `validation/*/java.log`, sources gelées |
| Ressources et coût | ASan/UBSan partiels, deux exécutables configurés sous Memcheck, 21 clients reliés au SDK courant identiques aux références qualifiées, profil du vrai consommateur et égalité de ses faits hors CPU | `sanitizer/`, `memcheck/`, `benchmarks/`, `profile/` |

### Exécution des suites

Linux GCC13 Release : **35/35 CTests**, puis toute la suite Java FFM, Javadoc,
Spotless et publication Maven locale dans le même graphe Gradle.
Windows MinGW : **34/35** dans la campagne finale élargie ; seul le garde lit une
version intermédiaire trop restrictive pendant sa modification. Après réparation,
**9/9** contrôles ciblés, incluant ce garde et ses fixtures, puis Java FFM/publication
passent. Les 35 contrats sont donc couverts par la campagne et la reprise ciblée ;
ce n'est pas un passage unique 35/35 Windows. Le desktop Windows est reconstruit,
sans session GUI interactive qualifiée. La recette Linux headless remplace cette
cible par le rapporteur et conserve les 35 tests.

Le garde Python Windows exécute 31 fixtures et en ignore deux propres aux symlinks
POSIX ; elles ne sont pas annoncées passantes sur Windows. La campagne Linux
exécute les fixtures POSIX. Les journaux et XML conservent les résultats exacts.

L'échec initial Windows 34/35 sur l'état complet fixe reste sous
`rejected/windows`. Le composant rouge relie le publieur de `9bde7428` au contrat
actuel, avec seulement le renommage de champ `actionState` → `proposedMotion` :
il échoue sur l'identité des observations publiées. Il s'agit d'un témoin de
composant, pas d'une reconstruction de l'ancien produit complet. Les deux revues
intermédiaires refusées sont également conservées, sans suppression de diagnostic.

### Ressources et profil

L'instrumentation partielle compile les cinq unités Native/adaptateur/publication/
support/contrat avec Clang 22 ASan/UBSan, puis les relie au SDK de référence non
instrumenté. L'unité Native modifiée est fournie directement ; les dépendances
non instrumentées ne sont pas déclarées couvertes par les sanitaires.
Memcheck utilise Valgrind 3.27.1 sur les deux exécutables configurés courants ;
ses erreurs et tous les types de fuite restent activés, sans suppression.
Le composant libère 23 402 allocations et le Runner 3 573 848, zéro erreur/fuite.
Ces nombres cumulent les fixtures/préparations/frames/rapports ; ils ne mesurent
ni un pic retenu, ni le coût d'une seule frame.

Les 21 clients de benchmark sont reliés au SDK final et identiques aux références
et candidats ayant passé les contrats absolus originaux. Ces preuves datées sont
héritées par identité binaire, sans nouveau gain temporel revendiqué. L'archive
native entière a changé avec le diagnostic privé : aucune identité globale du
SDK avec le parent n'est revendiquée.

Le profil couvre le vrai contrat Runner configuré : préparation, réservations,
exécution, certification physique et rapports inclus. Les runs ordinaire/profilé
utilisent le même exécutable et comparent tous les JSON hors champs CPU suffixés
`_ms`/`_ns`. FlameGraph est épinglé à
`d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`. Les compteurs et l'attribution sont
dans `profile/qualification.json`, sans promesse de latence ou de gain CPU.
La première capture DWARF 16 Kio tronquait des piles au-dessus de `main` ;
10,596 % du poids traversait un cadre inconnu, sans perte d'événement. Elle reste
sous `rejected/profile-stack`. La capture finale utilise 65 528 octets de pile,
la limite alignée acceptée par perf ; aucune modification des options du produit.
Le profil final compte 148 échantillons, sans perte ni cadre inconnu. L'avance
réservée représente environ 69,6 % inclusifs ; `PositionSampling::sample` apparaît
en feuille à 16,2 %. Les postes inclusifs se recouvrent. Ce profil court localise
du travail pour une enquête ultérieure ; il n'établit ni une distribution robuste,
ni une régression, ni le coût de tous les usages du SDK.

Les deux croisements ordinaires historiques gardent 420 frames et deux arrivées
chacun, tous faits hors CPU identiques après retrait explicite des métadonnées
ajoutées pour la permission désactivée et migration du schéma8 vers9.

## Visualisation

![Trois exécutions issues du Runner natif](studio-reserved-execution.png)

Axes communs ; gris : terrain, vert : corridor, bleu : route, orange : trace
exécutée. La trace superpose la route sur ces fixtures. Les compteurs montrent les
frames réellement appliquées et les octets admis du ledger de continuation,
pas la mémoire totale. Le verdict global `unverified` des rapports est conservé :
les audits de ces fixtures ne certifient pas toute physique hôte.

## Limites conservées

La permission est désactivée par défaut. Elle exige les réservations et des
programmes simples once/idle, sans actions, modèles, formation mobile, trafic,
récupération automatique ou correction coopérative d'intentions. Une combinaison
incompatible est refusée ; aucun fallback ou nouveau grant implicite.

La table et les observations sont sérialisées. Les renouvellements d'occupations
garées peuvent rester publiés après refus, sans déplacer/libérer un corps.
`authorized_frames` et `applied_frames` restent distincts : une frame autorisée
mais refusée par l'hôte n'est pas acquittée. La synchronisation du solveur peut
être partielle et exige reset. Terminaison et physique externe gardent leurs
frontières ; aucune transaction universelle ni rollback étranger promis.

Le ledger couvre le propriétaire/adaptateur et leurs workspaces, pas les tables,
leurs transactions, les traces, les captures de terrain ou le RSS. Le délai est
coopératif et cumulatif, sans garantie temps réel sur l'hôte. Reconstruction à
chaud et récupération demandent des contrats distincts ; les neuf grands refus
Ground, l'ordonnanceur générique et les audits globaux ARCH-001/PUB-001 restent
ouverts. Aucun défaut, budget ou garde collision/qualité n'est relevé.

## Vérification et rejeu

```powershell
python tools/test/development.py --scope reserved-execution --build build/Windows/editor --publication
python test/benchmarks/reports/studio-reserved-execution-20261021/verify.py
python test/benchmarks/reports/studio-reserved-execution-20261021/verify.py --current
```

Le vérificateur contrôle empreintes, sources gelées, XML et reprise Windows,
Java/publication, refus, ressources, benchmarks et profil. `--current` exige aussi
les sources et binaires configurés correspondants. Les recettes ponctuelles WSL
sont sous `recipes/` dans l'archive ; elles écrivent dans `/tmp`, puis copient les
résultats complets. Les tests permanents et le scope de développement restent
versionnés dans leurs propriétaires. Le fichier personnel de steering est exclu.
