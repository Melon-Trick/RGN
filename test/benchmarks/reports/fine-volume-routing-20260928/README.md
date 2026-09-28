# PLAN-001 — routage fin Volume, 28 septembre 2026

ABI 1.111 : graphe immutable par corps/politiques, LPA*/D* Lite et champs partagés,
Engine, C++, C et Java. Studio GUI/headless consomme ce même service, conserve les
réglages, exporte ses compteurs et partage un contexte entre acteurs compatibles.
L’ancien mode entre providers reste le défaut ; le mode interne est explicite.
[Contrat et exemples](../../../../docs/incremental_routes.md).

## Validation

| Contrôle | Résultat retenu |
| --- | --- |
| Campagne Windows complète | 232/233, seul refus : registre des valeurs par défaut oublié pour `fine_graph` ; une ligne migrée, contrôle et configuration relancés 2/2 |
| ABI/bindings/publication | Suite Java complète et publication passent ; 513 fonctions, 46 configurations contrôlées |
| Framework Python | 62 tests passent |
| Profil minimal | Provider et Domain incrémentaux : 2/2 |
| Corpus Recast externe | Dungeon et Undulating, voxelisation grossière `maxExtent/20`, 384 recherches, deux sens, terrain modifié, deux algorithmes et champ partagé |
| Corps et objectif | Comparaison au Dijkstra complet, endpoints et segments contrôlés, réutilisation après mutation ; pas une preuve Ground ni un workload de foule |
| Studio | 20 replays physiques : 4 références + 16 variantes ; persistance, champ réellement partagé et refus explicite de quota |
| Remplacement de publication | Nouvelle géométrie avec même numéro de révision : réparation correcte ; retirer l’invalidation fait échouer le test, restauration puis succès |
| Qualité | 20 unités modifiées clang-tidy propres, puis contrôles des deux tests complétés ; trois clones historiques d’imports Java, aucun nouveau clone détecté |
| Performance historique | `navigation-engine` et `registry-pipeline`, 8 alternances contre `209a4af3`, contrôles et seuils inchangés : passent |

La campagne complète a pris 11 min 23 s, dont 88 s de compilation et 592 s de
CTest. Son échec initial est conservé. Les validations Python/Java ont ensuite
été exécutées séparément ; aucun second passage complet n’est prétendu.
Les libellés des variantes ont été précisés après cette campagne puis le test
Studio rejoué. Le contrat de remplacement à révision identique a été ajouté,
vérifié avec une contre-épreuve et rejoué après restauration des mêmes sources.

La première fixture Studio à 26 voisins dépassait le quota de 262144 portails.
Son refus est conservé ; la nouvelle fixture physique utilise explicitement
6 voisins avec la même référence et les mêmes quotas. Le corpus externe couvre
26 voisins. Cela ne valide pas les grandes scènes Studio à haute résolution.

Les mesures isolées du corpus séparent capture initiale et requêtes suivantes.
Sur les groupes de 12 demandes avant édition, la capture est de 23 à 156 ms,
et les médianes suivantes de 0,10 à 0,35 ms ; valeurs brutes et ordre conservés.
La variabilité est visible, notamment un groupe Dungeon nettement plus lent.
Ces observations ne constituent ni une garantie de latence ni le passage de
toute la campagne comparative des 21 benchmarks. REG-002 reste ouvert.

## Vues natives

![Variantes physiques, chemins et corridors](catalog.png)

![D* Lite, champ partagé, retour sur terrain modifié](retained-1-1-1-1.png)

Images générées par `tools/visualization/render_editor_campaign.py` à partir des
rapports JSON natifs, inspectées après génération. Les échelles sont cohérentes.
La trace orange vient du runner physique, le corridor vert de la capture native.

## Limites encore ouvertes

- Adaptateurs fins Ground/Surface, rétention entre reconstructions complètes
  Studio et vue des directions des champs.
- Capture initiale linéaire en cellules adressables, incluant le padding ;
  quotas vérifiés, pas d’index adaptatif. Les grands volumes peuvent être refusés.
- Admission mémoire des captures et wrappers présente ; graphe de connectivité
  et états du solveur ne relèvent pas encore entièrement du ledger commun.
- Annulation contrôlée avant/après les réparations bornées, pas à chaque expansion.
- Réservations, actions avancées, formations mobiles, CBS physique et GPU restent
  ouverts selon `remaining.md`. Aucun ticket clos par ce lot.

`evidence.tar.xz` contient rapports, CSV, tests, scènes, logs, scripts de mesure et
contre-épreuve. `manifest.json` en conserve les empreintes. Les échecs historiques
et le refus initial du registre sont conservés, sans modification des seuils.
