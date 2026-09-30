# Kernel technique indépendant

Base `be846b51`, Windows ARM64 Release, 30 septembre 2026.

Module `bts_framework` sans dépendance métier : admission mémoire/allocateurs,
handles et stockage transactionnel de slots, table de stratégies, workers,
snapshots atomiques et primitives de hash. Les namespaces/types restent inchangés.
Trois anciens headers publics réexportent les contrats canoniques ; les headers
privés historiques sont retirés et leurs consommateurs migrés.

**14 implémentations** et **162 consommateurs** ont les mêmes corps après
normalisation des espaces et migration/tri des includes. La classification
CMake sépare maintenant le module technique de la fondation de navigation.
Un include métier est refusé même lorsqu'une dépendance tente de l'autoriser.

Validation conservée dans [validation.zip](validation.zip) :

- 15 contrôles et Java complet/FFM/publication passent : **77,39 s** après formatage.
- Même portée sur le build minimal, Java compris : **93,70 s**.
- Test du kernel lié à son seul objet technique, sans navigation ni Engine :
  rollback d'allocation, charge conservée par un weak owner, workers joints,
  snapshots, handles périmés, saturation et dispatch constant.
- Compilation distincte des trois headers publics historiques.
- 7 tests des frontières CMake et 6 tests du runner de développement passent.
- Clang-tidy avec avertissements en erreurs : trois unités, headers du framework
  inclus dans le filtre ; aucun diagnostic propriétaire. Premier refus des
  includes de test conservé, puis séparation explicite de la compatibilité.
- Formatage des unités modifiées et garde IDE validés.

Studio : six contrôles passent en **106,26 s**, dont corpus, fluidité, lanceur
headless et replays de pas différés. L'éditeur graphique est recompilé avec
succès. [Preuves des consommateurs Studio](studio.zip).

Ce lot ne modifie pas les algorithmes de navigation et ne revendique pas de gain
de performance. La file de priorité, les identifiants et le contrôle d'exécution
restent à examiner avant de considérer la séparation du kernel terminée.
