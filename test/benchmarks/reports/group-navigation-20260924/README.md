# PLAN-001 — nouvelles destinations coordonnées

24 septembre 2026, Windows ARM64 Release, ABI 1.87.

`navigateReservations` prépare les destinations et files, les chemins fins, les
contrôleurs et les horaires avant de publier le groupe. Un refus laisse aussi
intactes les identités de requête. Les agents inactifs déjà liés à la table sont
acceptés ; les groupes mobiles gardent leurs états observés. Le service de
replanification et l'admission existants sont partagés, sans second contrôleur.
[Utilisation C++/C/Java](../../../../docs/group_navigation.md).

## Validation

- **40 arrivées** : groupes de 4 puis 16 agents dans les deux directions, avec
  rayons et vitesses différents. Changement collectif des objectifs en mouvement,
  séparation physique, nouvelles identités et remplacement des anciens waypoints.
  La tolérance d'arrivée du test est explicitement fixée à 0,1 m.
- Atomicité vérifiée quand le dernier agent ne trouve pas de route, quand le quota
  de points manque ou que les tailles d'entrée diffèrent ; anciens objectifs,
  identités et allocations restent inchangés. Les anciens contrôles d'annulation,
  doublons, occupants tiers et mutations restent actifs.
- Quatre départs/retargetings sur la descente Recast Dungeon, terrain initial et
  modifié, dans les deux directions, arrivent physiquement. Le corpus historique
  conserve ses **41/96 arrivées**, 20 refus initiaux et 35 routes avec transitions
  non exécutées ; aucune de ces limites n'est masquée.
- Campagne Windows **206/207** : seul le manifeste d'exports C manquait le nouveau
  symbole. Après correction, **3/3** contrôles parité/ancien layout/exports passent.
  Puis **5/5** tests concernés passent après explicitation d'un argument privé
  équivalent pour éviter une lacune du parseur AST. L'échec initial reste archivé.
- Minimal **133/133**, Java FFM/layout et publication Gradle passent. Parité
  **458 fonctions / 43 configurations**, garde de parité, génération et racines
  IDE passent. Les avertissements libunwind restent dans la sortie Java.
- Sept unités clang-tidy passent ; diagnostics initiaux conservés. AST final :
  1 404 fichiers, 8 131 méthodes, 157 erreurs de parsing connues ; aucun clone
  substantiel exact en production. jscpd garde quatre clones d'imports Java,
  0,05 %, et refuse donc encore le seuil zéro.
- Trois comparatifs historiques, huit tours alternés et contrôles référence,
  passent avec les seuils inchangés. `diagnostic_passed` dans `timings.json`
  concerne ce périmètre borné, pas une campagne de performance globale.

Le premier test d'arrivée employait une assertion plus stricte que la tolérance
par défaut du contrôleur ; le test configure maintenant explicitement **une
tolérance plus stricte**, sans modifier celle du produit. Les erreurs de
compilation/includes initiales restent également dans l'archive.

## Coût et limites

Le test mesure 81–92 ms pour l'admission de 16 agents pendant la campagne ; ce
sont deux mesures uniques, sans isolation temporelle. Ce coût n'est pas encore
adapté à une admission de grandes foules à chaque frame. La figure est issue des
positions natives exécutées et a été inspectée. CSV, logs, scripts et empreintes
sont conservés dans l'archive ; les grandes listes AST sont résumées séparément.

Cette opération exécute des objectifs de groupe. La matrice automatique de coûts
fins pour choisir l'affectation, le maintien d'une forme pendant le mouvement,
les alternatives CBS, les actions/modèles et le consommateur Studio restent à
compléter. Aucun ticket clos ; pas de nouveau test WSL/macOS ou inspection CLion.

![Exécution native des groupes](groups.png)
