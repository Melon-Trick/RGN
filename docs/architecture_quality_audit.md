# Audit d'architecture et de duplication

État vérifié le 4 septembre 2026. L'objectif de cet audit est de distinguer les duplications de
texte, faciles à automatiser, des duplications de responsabilité qui demandent une revue des
frontières du système.

## Frontières actuelles

| Couche | Responsabilité unique |
|---|---|
| Foundation | valeurs, géométrie, domaines, handles et contrats sans dépendance montante |
| World | snapshots, SVO, chunks, archives et mutations spatiales |
| Planning | recherches, coûts, contraintes, post-traitement et trajectoires |
| Providers | adaptation d'un domaine navigable et composition multi-domain |
| Runtime | agents, suivi, avoidance, scheduling et publication des snapshots |
| Engine | façade de lifecycle, LOD, cache, invalidation et orchestration des providers |
| ABI / Java | transport stable et idiomatique des contrats natifs, sans décision de navigation |
| Plateformes | capture de géométrie/physique et application des commandes du noyau |

Les headers publics ne peuvent pas inclure `internal/`, et CMake interdit aux couches basses de
dépendre d'Engine. `internal/` désigne donc une visibilité, pas une couche métier fourre-tout.

## Contrats centralisés pendant la revue

- `PriorityWorkQueue` porte l'ordre stable commun des schedulers natifs ;
- `DestinationQueue` porte la sémantique multi-waypoints d'Engine et Navigator ;
- `QueryPathPolicy` évite que les caches recopient des champs de requête indépendants ;
- `grid_search_runner` porte la boucle commune d'A*, Theta* et Lazy Theta* ;
- les helpers Ground partagent bounds, relaxation de nœud, parcours de polygones par tuile,
  classification des arêtes et stockage des chemins sliced ;
- `NativeGroundInfo` et les structures ABI sont les descriptions canoniques du layout Java ;
- les valeurs réglables vivent dans les settings/defaults et le schéma, pas dans l'intégration MC.

La revue sémantique a notamment supprimé deux représentations parallèles des paramètres de navmesh
Ground et deux implémentations du parcours BV-tree/fallback des polygones de tuile. Une validation
d'indices a également fermé un accès hors limites possible dans le raycast Ground.

## Preuve automatique et limite de la preuve

Le job `source-quality` exécute JSCPD sur C++, headers, Java, Kotlin et JSON. Avec un seuil de 12
lignes et 100 tokens, l'état contrôlé contient 609 fichiers et plus de 62 000 lignes pour **zéro clone
détecté**. Ce résultat empêche la réintroduction des gros copier-coller, mais ne prouve pas
mathématiquement l'absence de duplication sémantique : deux algorithmes écrits différemment peuvent
encore porter la même responsabilité. La revue des frontières et les flamegraphs restent donc
obligatoires.

## Dette résiduelle explicite

- Le fork Ground historique compile et fonctionne, mais son style C ancien produit encore de
  nombreux avertissements de conversion en mode advisory. Les couches natives modernes passent le
  lint strict ; ces avertissements ne doivent pas être présentés comme déjà soldés.
- `native_api.h` et les tables de layouts Java sont longues par nature : ce sont des catalogues ABI
  séquentiels, pas des services métier. Les scinder sans générateur rendrait la compatibilité plus
  difficile à auditer. Une génération depuis un schéma unique est l'évolution saine.
- La façade Engine sérialise les publications et requêtes qui touchent son état. C'est correct pour
  l'atomicité aujourd'hui, mais une future version devra séparer préparation parallèle et commit
  court si plusieurs agents interrogent simultanément le même Engine.
- Ground streaming possède une hiérarchie tuiles/portails et des LOD superposés, pas encore une
  hiérarchie arbitraire multi-échelle avec origine rebasable pour des mondes pratiquement infinis.
- Les fichiers métier dépassant 600 lignes restants sont concentrés dans le fork Ground, le host de
  plugins et l'adaptateur Minecraft de test. Aucun nouveau service Engine n'est autorisé à atteindre
  cette taille sans extraction d'une responsabilité nommée.

## Garde-fous

Toute modification structurelle doit passer : format, lint strict des couches modernes, tests
natifs, contrat ABI Java, tests Minecraft, audit JSCPD, scénarios Ground et benchmarks à invariants.
Une optimisation ne reçoit un commit `perf(flamegraph)` que si une mesure avant/après montre le gain
sur le même scénario et si les oracles fonctionnels restent inchangés.
