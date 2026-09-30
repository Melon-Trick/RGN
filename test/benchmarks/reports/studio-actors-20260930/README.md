# Contrats acteurs et timeline — 30 septembre 2026

Base `23662982`, Windows ARM64 Release. ARCH-001 reste ouvert.

Les propriétés d'acteur sortent de `Document`, l'état vivant de `Runner`.
La timeline et la publication de frame utilisent ces contrats dédiés ; collisions
et trajectoires d'action ne dépendent plus du document. Corps, capacités et
modèles ont leurs fichiers dans `actors`. Aucun algorithme natif n'est recopié.
`bts_editor_timeline` compile sans Runner, Jolt ou interface graphique.

- Équivalence : huit fichiers déplacés et les deux contrats extraits conservent
  leurs corps, hors includes/format. Identités et champs inchangés.
- 6/6 contrats Studio et compilation GUI/headless : 97,65 s. Timeline testée
  isolément : poses immuables, partage par révision, durée de vie après clear,
  libération du dernier propriétaire, rétention bornée à 18 001 frames.
- 2/2 gardes : 10,07 s, dont sept fixtures négatives/positives. Includes locaux,
  relatifs, indirects et inventaires vides contrôlés. Portée explicitement limitée
  aux frontières extraites ; pas de conformité globale revendiquée.
- 6/6 anciens consommateurs : 56,10 s, rapports corporels, dynamique, actions
  composées, formations avec groupes/tiers et déformations sur corpus Recast.
- 8 unités clang-tidy passent, avec headers acteurs/timeline dans le périmètre
  et warnings-as-errors. Les diagnostics hors périmètre restent hors de ce constat.
- Garde VCS et diff whitespace passent. Aucun changement C/Java ou ABI.

La première compilation refusait une comparaison du nouveau test (`PathPoint`
contre `Vec3`) ; le test lit maintenant `position`. Le rapport refusé est conservé
avec le passage corrigé, sans modification des contrats de production.

[Commandes, rapports et équivalences](validation.zip), archive vérifiée SHA256.
Persistance/rapports, autres responsabilités Studio et orchestration Engine
restent à séparer et vérifier.
