# Dépendances inutiles du transport C — 24 octobre 2026

Sur `f2928dcf`, 18 adaptateurs C produisent chacun un diagnostic
`misc-include-cleaner`. Retrait de 15 inclusions `cstddef` et trois `memory`,
sans autre changement dans ces sources. Les usages et branches conditionnelles
ont été examinés ; les déclarations réellement consommées restent incluses.
Les 18 revues Clang-tidy 22 passent avec les mêmes recettes et règles strictes,
sans suppression. Ce résultat est ciblé, distinct du relevé global sur `8fea4def`.

Quatre catégories de qualification :

- Reproduction des 18 diagnostics puis zéro, avec configuration et logs retenus.
- Différence exacte d'une inclusion par source ; corps et propriétaires conservés.
- Sous Windows/Linux, 36 objets et deux archives natives identiques ; bibliothèque
  d'import Windows et bibliothèque partagée Linux également identiques. La DLL
  Windows diffère après relink : son identité complète n'est pas revendiquée.
- 22 contrôles existants avant/après par OS, soit 88 exécutions, puis un graphe
  Gradle `check`/`nativeTest`/`verifyPublication` par OS. Transport, anciens préfixes
  et signatures C, exceptions, réservations, Engine piloté, observateur, steering,
  avoidance, calcul et routage incrémental restent couverts dans ce périmètre.

Les cinq contrats s'appuient toujours sur les propriétaires natifs existants :
ce lot retire des dépendances inutilisées dans leurs adaptateurs C ; il ne crée
ni implémentation de navigation, ni autorité, ni bus d'événements. Aucun état,
callback, refus, budget, API ou ABI modifié. ABI 1.139 et baseline numérique 164
conservées. Il ne s'agit pas d'une optimisation mesurée ; aucune nouvelle campagne
Recast, performance ou GUI n'est déduite de ces passages. Le code natif identique
conserve la [qualification récente](../ground-zero-sampling-20261024/README.md).

Deux incidents de validation sont retenus : le premier contrôle Windows omettait
de construire les exécutables existants des signatures et du consommateur C v1 ;
les deux cibles ont été ajoutées et les 22 contrôles rejoués. Ensuite, le wrapper
Gradle a été arrêté avant le graphe par l'accès à son cache hors workspace.
Seule cette étape exacte a été relancée avec accès au cache existant ; les
contrôles natifs déjà passés n'ont pas été répétés. Le reçu composé référence
le rapport initial et ce rejeu, sans réécrire un échec en succès.

LINT-002 reste ouvert. Prochaine action : revoir les conversions d'`optional`
et les diagnostics de mémoire du transport et de ses fixtures sous leurs
préconditions exactes, sans changement de comportement implicite. Les neuf grands
refus Ground et ARCH-001/PLAN-001 restent ouverts ; 120 cases cochées/102 ouvertes,
11 tickets actifs. Aucun fichier ou dossier ne devient vide par ce retrait.

[Qualification](qualification.json) · [Preuves et commandes](evidence.zip) ·
[Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/ffi-include-dependencies-20261024/verify.py --check-source
```
