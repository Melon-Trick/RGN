# Audit des remplacements — 14 septembre 2026

Recherche des cibles CMake, workflows, imports, scripts et recettes ; comparaison
des fonctions réellement reprises par l'éditeur. `test/integrations/foxglove` intact.

| Élément | Décision et justification |
| --- | --- |
| Refus systématique des sauts et texte d'escalade indisponible | Remplacés par `NavigationService` natif et l'adaptateur d'arcs/rails de l'éditeur. Aucun second planificateur ni solveur physique. L'unique panneau de capacités sert au logiciel et aux tests d'événements ImGui. Les essais de refus deviennent des contrats d'exécution et de collisions, sans supprimer les anciens cas. |
| Remplissage en éventail des régions et affichage systématique des arêtes de corridor | Remplacés par la triangulation native détaillée, mise en cache par build, et un remplissage translucide. L'ancien éventail n'est pas conservé en fallback ; les contours simplifiés de `debugSnapshot()` restent une API de diagnostic utilisée par les autres outils. Aucun extracteur natif dupliqué. |
| Propriétés fixes dans les panneaux et outils d'agents numérotés par onglet | Retirés au profit des popups agent/objet, du placement dans l'éditeur terrain et d'un enum d'outils partagé. `scene_input` centralise la souris, `scene_edit` le déplacement ; les anciennes branches de picking et d'inspection concurrentes sont retirées. La liste de scène, les calques et réglages de construction restent utiles. |
| Anciens agents filaires, bouton d'ajout par copie et requête unique dans le runner | Remplacés par corps partagés capsule/boîte, placement 3D, inspecteur dédié et `planLeg` commun au départ et aux étapes. Le helper filaire de boîte reste utilisé pour les tuiles/bornes/voxels. Aucun ancien contrat de croisement n'est supprimé. |
| Ancienne édition par ajout de boîte aplatie et disposition en deux demi-vues | Remplacées par objets paramétriques, inspecteur et onglets ; retirés `boxSize`, l'ancien chemin d'insertion UI et le bouton d'annulation redondant. Le contrat `addBox` reste un adaptateur testé vers la primitive commune. |
| `modules/rgn-engine/tests/ground_corpus_mesh.h` | Supprimé : lecteur déplacé dans `tools/scene/obj_mesh.h`, consommé par les deux anciens tests et l'éditeur. Aucun second parseur OBJ. |
| Génération de terrain / boîtes du laboratoire | Conservée et réutilisée directement par l'éditeur ; aucun générateur concurrent. |
| `tools/rerun` | Supprimé à la demande de l'utilisateur : SDK, viewer local, installateurs, adaptateur et branchement CMake/Arrow. Le laboratoire écrit directement ses preuves JSON/NDJSON, dont géométrie et trajectoires horodatées. L'éditeur existant reste l'outil visuel ; aucune migration de viewer à construire. |
| Sérialisation et configuration Jolt | `documentJson` et `writeJson` servent scènes et rapports, avec le même remplacement atomique. `cmake/jolt.cmake` sert éditeur et laboratoire, sans recopier le moteur tiers ni ajouter un téléchargement. Les balayages de l'éditeur sont distincts du solveur de forces du laboratoire. |
| `test/lab/run_visual_tests.ps1` | Supprimé avec Rerun. `ctest --preset lab` conserve les scénarios physiques ; `test/benchmarks/run_saved_benchmarks.sh` conserve les benchmarks. `modules/rgn-studio/run.ps1` et `run.sh` lancent l'éditeur existant. |
| `tools/visualization` | Conservé : rapports scientifiques automatisés/CTest et reproduction des preuves de régression. Une vue interactive ne remplace pas ces assertions ni les images historiques. |
| `tools/test`, anciens contrats et corpus Recast | Conservés : l'éditeur s'ajoute à leur validation ; il ne remplace ni le framework de performances ni les tests moteur. |
| `modules/rgn-engine/tools` | Conservé : simulateur soak encore utilisé dans CMake et `native-soak.yml`. |
| Import `.rgncase` et miniz | Retirés avec l’intégration Minecraft ; scène convertie en JSON natif et contrats de géométrie/import conservés. OBJ, scènes et rapports JSON restent pris en charge. |
| Outils lint / profils / codebase-memory-mcp | Conservés : contrôle du code et diagnostic, fonctions absentes de l'éditeur. |

Les captures historiques restent des preuves datées. Les anciens fichiers `.rrd`
dans les sorties de tests ne sont plus produits ni lus par le projet. Le retrait
ne supprime aucun scénario physique ou contrat de navigation. L'inspection des
télémétries physiques du laboratoire dans l'éditeur demeure une évolution séparée.
