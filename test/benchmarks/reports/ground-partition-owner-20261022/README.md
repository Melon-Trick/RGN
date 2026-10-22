# Contrat des partitions Ground — 22 octobre 2026

ARCH-001, référence `57599330`, ABI1.138 et réglages inchangés.
L’adaptateur de construction utilise désormais un contrat synchrone emprunté,
un catalogue immuable et trois implémentations séparées sous
`navigation/ground/partition/`. Le backend dérivé de Recast reste partagé.
La validation et l’exécution interrogent le même catalogue ; la seconde lecture
reste à son point original, après les callbacks de géométrie. Les deux anciens
switches sont retirés, sans cache de mode traversant ces callbacks.

| Rôle | Propriétaire et garantie |
| --- | --- |
| Intent | Géométrie, bounds et `GroundBuildSettings` publics, modes0/1/2 conservés |
| Candidate | Champ compact privé, emprunté pendant un seul appel de partition |
| Certificate | Réussite de construction des régions seulement ; aucune certification de mouvement collectif |
| Admission | Le builder conserve ses contrôles, refus typés et publication du provider ; un préfixe privé refusé est jeté |
| ExecutionAuthority | Reste chez les contrôleurs/exécuteurs ; la partition ne possède aucun corps |

Cinq catégories de validation :

- **Producteurs substituables.** Même champ compact pour watershed, monotone et
  layers ; trois réussites et trois refus d’allocation, inscription inconnue
  refusée. Les timers contrôlent l’ordre distance-field/régions de watershed
  et son court-circuit sur refus. Le hook d’allocation est restauré avant la
  destruction des champs ; aucun hook nouveau en production.
- **Corpus et publication.** Deux cartes Recast, trois modes, état initial puis
  modification locale, huit paires et deux directions :192 requêtes par OS.
  Les12 contextes vérifient24 refus typés (mode inconnu/capacité) avec toute la
  géométrie publiée conservée. Chaque mode/phase possède des succès ; les
  refus de connectivité restent explicites. Les reçus sont exactement égaux
  avant/après par OS :984533 octets Windows,984304 Linux. Pas d’identité inter-OS.
- **Consommateurs et ports.**26 contrats Linux passent, plus Java/FFM/publication.
  Windows :25/26, deux contrôles finaux ABI/exports et Java/FFM/publication passent.
  Les deux gardes finaux par OS passent après ajout de quatre mutations :
  inscription, nouveau mode sans producteur, identité C et valeur Java.
  Le contrôle Windows `undulating-links` reste non validé temporellement.
- **Code et mémoire.**3942 tokens d’opérations conservés sur quatre comparaisons :
  arguments/ordre des trois producteurs et reste du builder (callbacks, validation,
  budgets, publication). Douze étapes Clang/clang-tidy passent. Memcheck du vrai
  contrat :104413 allocations/libérations, zéro erreur/fuite/suppression.
- **Coût et limites.** Lookup O(1), trois pointeurs retenus, aucun heap ni callback
  ajouté par le catalogue. Les coûts des algorithmes, oracles et allocations
  restent séparés ; aucun gain CPU revendiqué. L’ancien corpus Windows
  `undulating-links` dépasse600s en campagne puis seul ; le builder original
  vérifié contre Git et relié avant la même archive dépasse aussi600s.
  Aucun délai/seuil n’est augmenté et ces trois timeouts sont conservés.
  Linux passe les contrats d’origine ; les192 requêtes ne remplacent pas le
  contrat long Windows. Limite temporelle suivie sous REG-002/ARCH-001.

Le premier essai Java Windows sans accès au cache Gradle est conservé, ainsi
que son rejeu autorisé passant ; les diagnostics négatifs de préparation des
fixtures sont retenus. Ils ne deviennent pas des passes.

`python verify.py --current` vérifie les reçus/sources sans reconstruire.
Les recettes de `tools/test/development.py`, probes et source de référence sont
retenues dans `evidence.zip`. ARCH-001/PLAN-001 restent ouverts : prochaine tranche
structurelle, propriétaire de fitting et réparation de bordure. Les cinq portes
du protocole sont qualifiées séparément ; ce lot ne clôt ni toute l’architecture,
ni les neuf grands refus Ground, ni les huit optimums exacts hors périmètre CBS accepté.
