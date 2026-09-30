# PLAN-001 — responsabilité face à un participant immobile

30 septembre 2026, Windows ARM64 Release, base `eb0d2566`.

ORCA et le freinage réciproque attribuaient la moitié de leur correction à un
participant dont la vitesse maximale était nulle. Le mobile pouvait donc
recevoir une contrainte insuffisante et l'immobile une demande impossible.
La responsabilité est maintenant entière côté mobile et nulle côté immobile.
Deux participants mobiles conservent leur partage historique. Le contrat privé
de paire transporte cette responsabilité aux deux stratégies ; aucun nouvel
algorithme ni changement ABI, C ou Java n'est nécessaire.

La régression native échoue avant le correctif, puis passe : deux stratégies,
240 pas chacune, séparation corporelle, position de l'immobile et limites strictes
de vitesse/accélération/jerk à chaque pas. Elle utilise le plan Ground ; Java
rejoue les deux stratégies en 3D via FFM avec la configuration chaînée existante.
Le mobile progresse ; ce test ne promet pas qu'une préférence visant directement
l'obstacle permette de le traverser ou d'atteindre une destination située dedans.

## Validation retenue

- `coordination` : 32/32 contrats natifs, toute la suite Java, Spotless et Javadoc ;
  24,47 s compilation comprise. La portée inclut désormais les contrats physiques
  et les domaines de projection étroits.
- `editor-intents` : 6/6, 62,24 s ; `session-actions` : 7/7, 46,82 s, dont le corpus
  Recast de déformation, deux directions et mondes édités.
- Quatre unités clang-tidy, avertissements propriétaires traités en erreurs.
- Six tests Python du sélecteur de développement ; un premier essai sans accès
  aux fichiers temporaires est conservé séparément, puis le rejeu autorisé passe.
- `avoidance`, huit alternances avec contrôles de référence : médiane candidate
  62,759 ms, référence historique `209a4af3` 60,342 ms, plafond inchangé 66,377 ms.
  Métriques fonctionnelles et ressources conformes ; aucun gain annoncé.

Rejeu : `python tools/test/development.py --scope coordination`, puis
`--scope editor-intents` et `--scope session-actions`.
Les logs, commandes, rapports et empreintes sont dans `validation.zip` ; le refus
initial et le premier succès natif sont dans `red-green.zip`.

## Limites

Le refus des 128 mobiles à 2,5167 s reste ouvert. Ce correctif traite un corps
effectivement immobile, pas la répartition d'effort de deux mobiles aux capacités
différentes. Les prototypes de solveur collectif explorés ne sont pas livrés :
ils repoussaient certains refus sans résoudre le scénario entier.
