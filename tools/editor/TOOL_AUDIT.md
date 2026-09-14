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
| `native/tests/ground_corpus_mesh.h` | Supprimé : lecteur déplacé dans `tools/scene/obj_mesh.h`, consommé par les deux anciens tests et l'éditeur. Aucun second parseur OBJ. |
| Génération de terrain / boîtes du laboratoire | Conservée et réutilisée directement par l'éditeur ; aucun générateur concurrent. |
| `tools/rerun` | Retrait demandé, migration encore incomplète : `test/lab/src/telemetry.cpp` consomme son API ; le laboratoire enregistre terrain, trajectoires, corps Jolt, obstacle mobile, métriques et événements dans `.rrd`. La chronologie de l'éditeur rejoue maintenant ses propres poses/routes, mais ne lit pas ces télémétries physiques et ne remplace pas leur exécution. |
| Sérialisation et configuration Jolt | `documentJson` et `writeJson` servent scènes et rapports, avec le même remplacement atomique. `cmake/jolt.cmake` sert éditeur et laboratoire, sans recopier le moteur tiers ni ajouter un téléchargement. Les balayages de l'éditeur sont distincts du solveur de forces du laboratoire. |
| `test/lab/run_visual_tests.ps1` | Encore actif : lance les scénarios physiques et le viewer Rerun. À retirer avec le raccordement de cette télémétrie à l'éditeur, pas avant. |
| `tools/visualization` | Conservé : rapports scientifiques automatisés/CTest et reproduction des preuves de régression. Une vue interactive ne remplace pas ces assertions ni les images historiques. |
| `tools/test`, anciens contrats et corpus Recast | Conservés : l'éditeur s'ajoute à leur validation ; il ne remplace ni le framework de performances ni les tests moteur. |
| `native/tools` | Conservé : simulateur soak encore utilisé dans CMake et `native-soak.yml`. |
| Outils lint / profils / codebase-memory-mcp | Conservés : contrôle du code et diagnostic, fonctions absentes de l'éditeur. |

Prochaine suppression : migrer l'enregistrement et le rejeu des scénarios physiques,
mettre à jour le laboratoire et ses recettes, démontrer les mêmes sorties, puis retirer
le SDK, les installateurs et les adaptateurs Rerun ensemble. Aucun vieux test utile
n'est supprimé pour contourner une différence du nouvel éditeur.
