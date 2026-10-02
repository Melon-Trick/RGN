# Contrôle des valeurs numériques et refus conservés — 2 octobre 2026

Le contrôle fondé sur les lignes physiques refusait les en-têtes après
clang-format, alors que les valeurs publiques étaient inchangées. Le refus
initial est dans `audit-before.log`, les 91 anciennes lignes dans
`baseline-before.json`.

Le contrôle compare désormais les déclarations complètes, après raccordement
des continuations du préprocesseur et des initialiseurs/énumérations multiligne.
Il ignore espaces et commentaires, mais conserve opérateurs, littéraux et
suffixes. Les chiffres d'un identifiant ne deviennent plus une valeur numérique.
Les valeurs générées restent couvertes par leur générateur.

La migration ne reprend pas aveuglément les sources courantes : les 181
en-têtes publics sont comparés à la copie non formatée ayant passé l'ancien
contrôle au commit `8e9ead9128cc053096ff070f4951f1efd18d1e51`.
Leurs séquences de tokens sont identiques. Les 168 nouvelles déclarations
complètes sont identiques dans les deux copies ; la baseline provient de la
copie non formatée. L'augmentation de couverture inclut les macros et enums
autrefois enregistrés partiellement, sans changement de valeur.
Voir `token-equivalence.json` et `migration.json`.

## Validation limitée

- Windows : 16 régressions du contrôle passent, baseline à 168 conforme.
- Linux Clang 22 : scope `tools`, 135 tests exécutés, trois ignorés ; succès.
- Linux : scope ciblé via `development.py`, contrôles
  `rgn.numeric-default-baseline` et `rgn.configuration-contract` : 2/2.
- Windows : scope `tools` refusé, 11 échecs d'infrastructure parce que Ninja
  est absent du PATH et du chemin local historique. Ce refus ne valide pas
  l'outillage Windows complet.

Les régressions vérifient les continuations, enums, membres multiligne,
commentaires/littéraux, ajouts/suppressions et refus des changements de valeur,
suffixe ou opérateur. Une déclaration incomplète est refusée.

Rejeu : `python tools/config/audit_numeric_defaults.py` et
`python tools/test/development.py --scope tools`.
`evidence.zip` conserve commandes, sorties et entrées testées.

## Qualification native encore refusée

Le comparatif contrôlé de la prévision physique reste négatif : configuration,
sources protégées et catalogues conformes (394 tests référence, 395 candidat,
un ajout, aucune suppression), mais la référence `8e9ead91` passe **369/373**.
Ses quatre refus sont l'ancien contrôle numérique sensible au formatage,
les deux replays de la même arrivée Recast et l'escalier original en sens retour.
Le framework s'arrête avant les étapes fonctionnelles du candidat, benchmarks
comparés, mesures temporelles et streaming ; elles ne sont pas qualifiées.
La référence conservée n'est pas modifiée pour contourner ce refus.

L'exécution séparée des 21 contrats de benchmark sur le candidat passe **20/21**.
`rgn.benchmark-contract.ground-streaming` refuse `query_total_ms=363.485`,
au-dessus du plafond historique de 320 ms. Aucun seuil ni workload n'est modifié.
Ce passage distinct ne démontre ni un gain ni une régression attribuable à la
prévision physique. Les rapports complets négatifs sont dans l'archive.

Ces résultats ne ferment pas REG-002, KIN-001 ni la qualification globale.
