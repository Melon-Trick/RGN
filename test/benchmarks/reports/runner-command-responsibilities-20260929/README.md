# Préparation des commandes Runner — responsabilités privées

Découpage depuis les phases Runner déjà intégrées, sans nouveau mode public.

- `prepareActorCommands` garde l'ordre des acteurs, remise à zéro du tick,
  progression de comportement, réservations du prochain segment et trafic.
- `prepareMovementCommand` reçoit un acteur, sa définition, l'observation et le pas.
  Il raccorde les trois chemins natifs existants : contrôleur, réservation,
  réservation pilotée par modèle. Aucune validation ou physique recopiée.
- `prepareActionCommand` consomme exactement une frame ActionSession puis contrôle
  sa réservation avant d'exposer la proposition. Ses échecs gardent leurs événements.
- `acceptActorCommand` valide la commande, applique arrivée/cycles/parking et publie
  la préférence. Les positions restent dans la phase de publication déjà extraite.

Ces opérations sont de l'orchestration et des transitions d'état, pas des stratégies
interchangeables. Elles ne deviennent ni catalogue d'algorithmes ni API publique.
Deux déclarations privées, aucun champ ajouté. Les objets native ActionSession,
MovementController et INavigationMotionModel conservent leurs contrats existants.

Validation isolée terminée : compilation baseline/extraction contre les mêmes archives
précédemment gelées (runner-phases/libraries.json). Les 6 exécutions avant/après
passent : rapports historiques, actions réservées, modèles/actions composés.
107 JSON identiques hors champs chronométriques *_ms/*_ns (57, 26, 24).
Clang-tidy du dépôt passe pour les trois unités. Complexité cognitive :
préparation100→27, sélection native6, action14, acceptation32. Aucun nouveau seuil.
Intégré après le commit ABI117 `66fe69e1`. Le checkpoint commun frais
`build/plan-team/runner-commands/20260929-123457-18e8d9ad` passe 9/9 contrats,
dont les trois replays Runner. La comparaison exacte porte sur les 107 rapports
isolés ; les champs exclus sont listés dans `excluded-timing-paths.json`. Aucun
gain temporel ni atomicité supplémentaire de la préparation n'est revendiqué.

Nouveaux fichiers : runner_action_commands.cpp et
runner_command_admission.cpp dans cible modèle Studio ; CMake reste au coordinateur.
