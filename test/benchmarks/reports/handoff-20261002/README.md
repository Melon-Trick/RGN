# ARCH-001 — Consolidation et passation développeur

Revue documentaire du **2 octobre 2026**, base `f6a528f7`.
Aucun algorithme, budget, verdict de test ou fichier de preuve antérieur modifié.
Aucun ticket fonctionnel fermé.

## Changements

- `tickets.md` contient uniquement les 11 tickets actifs, sans journal de lots.
- `remaining.md` conserve les actions ouvertes : 97 entrées avant, 102 après.
  Une entrée documentaire accomplie est retirée ; une entrée du corpus réservé
  est reformulée comme résultat historique à requalifier. Toutes les autres
  entrées préexistantes sont conservées. Six entrées explicites rendent visibles
  CBS 24, foule Ground, fluidité, lint daté, index MCP et sauvegarde intermittente.
- `debt.md` regroupe diagnostics, preuves et critères par ticket ; les statuts
  dépassés sont remplacés, sans créer d'archive de tickets clos.
- `strat.md` conserve décisions, objectifs techniques et références ; les
  chroniques de livraison sont retirées. Les objectifs sont distingués des acquis.
- [Passation](../../../../docs/HANDOFF.md) : baseline, architecture, prérequis,
  commandes, reproductions importables dans Studio et état local à préserver.
- README, conventions, AGENTS et plan d'architecture renvoient au même état ;
  ancienne priorité et ancien blocage 118/128 corrigés dans le plan d'architecture.

L'historique reste dans Git et les rapports versionnés, dont les résultats
négatifs. Les anciens relevés non rejoués ne sont pas présentés comme un scan
actuel. Les 11 tickets restent ouverts ou partiels.

## Vérifications

- Comparaison mécanique des listes d'actions avant/après ; les deux suppressions
  ou reformulations sont explicitées dans `checklist-review.json`.
- Existence des liens locaux et des ancres de la documentation modifiée, puis
  liens entrants depuis les Markdown suivis propriétaires ; résultat dans `audit.json`.
- Identité unique des 11 tickets, présence de leurs diagnostics, aucune case
  terminée conservée dans `remaining.md`.
- SHA-256 et tailles de chaque membre des archives CBS d'occupation et de
  branchement rejeté : **355 + 35 fichiers vérifiés** avec les manifestes existants.
- Neuf scopes de validation résolus avec `development.py --plan` ; sélection
  uniquement, aucun passage de ces tests n'est revendiqué par cette revue.
- Presets CMake listés avec l'outil local ; `editor-headless` disponible.
- `development.py --scope docs` et contrôle des racines VCS IDE réussis.

Les sorties compactes sont retenues dans ce répertoire. Aucun rebuild ni
rejeu fonctionnel large n'est nécessaire pour ces changements documentaires.
L'installation sur machine vierge, les liens web externes et l'exhaustivité
sémantique de toute la codebase ne sont pas certifiés par cette vérification.
Les preuves fonctionnelles restent celles de leurs commits respectifs.
