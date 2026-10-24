# Retrait des fusions/copies de maillage privées inutilisées

Qualification ciblée du **24 octobre 2026**, référence complète `d9dd2e53da6cdda1bf642c00952658a6819ca736`.
LINT-002 / ARCH-001 restent ouverts. Aucun nouveau mode, réglage, défaut, quota,
algorithme ou comportement de navigation ajouté.

La découverte des sources, déclarations, CMake, CI, scripts, documentation, tests
et outils optionnels ne trouve aucun consommateur de `MergePolyMeshes`,
`CopyPolyMesh` et `MergePolyMeshDetails`. Seules leurs définitions/déclarations,
leurs timers et leur liste de compilation étaient actives. Les en-têtes sont
privés ; les rapports historiques et copies de validation restent conservés.
La recherche retenue exclut explicitement le fichier de travail utilisateur
sans rapport et les archives historiques ; recette et sortie dans l'évidence.

Les deux unités, trois déclarations et deux noms de timers inutilisés sont retirés :
**478 lignes physiques nettes**, commentaires compris.
Les ancres13/28 préservent les identités diagnostiques survivantes et la capacité
du contexte. Ce sont des invariants de représentation, aucun réglage utilisateur.
La fusion active des polygones pendant la construction reste dans son propriétaire
géométrique partagé ; elle ne dépend pas de ces anciens assembleurs de maillages.
Aucun dossier ne devient vide. Les licences des sources conservées restent intactes.

Les cinq contrats restent portés par les propriétaires existants : intention
publique capturée, candidat privé construit et vérifié, admission atomique du
provider, aucune modification de l'autorité d'exécution. Aucun chemin de
remplacement ni service global n'est créé. Les corps algorithmiques vivants sont
conservés, avec leurs commentaires de complexité ; aucun gain CPU revendiqué.

## Cinq catégories de validation

| Catégorie | Preuve retenue | Résultat borné |
| --- | --- | --- |
| Découverte et retrait | Recette avant/après, snapshots, CMake et surface publique | Aucun consommateur vivant ; références actives retirées,193 headers publics et schéma inchangés ; simulateur conservé |
| Représentations | Sondes compilées avant/après Windows/Linux | 21 identités de timers survivants,capacité28 et12 layouts privés identiques par OS |
| SDK compilé et anciens benchmarks | Archives natives complètes avant/après,analyse des membres et symboles ;21 clients reliés aux deux SDK Linux complets | 426 objets survivants identiques par OS ;exactement deux membres et trois symboles privés retirés,aucun ajouté ;21 exécutables de benchmark identiques |
| Consommateurs | `tools/test/development.py`,arbres configurés Windows/Linux,18 contrats natifs et5 de ports par OS ;Gradle check/nativeTest/build/verifyPublication dans un graphe par OS | 46 contrats finaux passent,FFM/publication locale passent ;corpus régions/contours,streaming/actions,construction Studio et régressions de coordonnées conservés |
| Outil optionnel et mémoire | Simulateur reconstruit,1/3/16 agents,5/7/12 pas,seed42 ;Memcheck avec SDK complet | Trois smokes par OS ;3,929 + 2,854 allocations/libérations,zéro erreur/fuite |

La première tentative Java Windows est conservée : ses cinq contrats natifs
passent,puis Gradle refuse l'ouverture de son verrou de cache hors workspace.
La reprise avec accès au cache existant passe ;aucun test ou seuil n'est modifié.
La régénération CMake Linux conserve sa recette et sa durée dans son reçu.
Cette campagne ne qualifie pas la GUI interactive,le soak1000/500 ni tous les
consommateurs possibles du SDK.

## Empreinte et limites

| Archive Release | Avant (octets) | Après (octets) | Sections .text retirées |
| --- | ---: | ---: | ---: |
| windows | 19927162 | 19912128 | 5328 |
| linux | 20077132 | 20057310 | 5298 |

Ces tailles décrivent les archives et leurs sections de code, pas la mémoire
d'un processus. Aucune accélération ni amélioration de navigation déduite.
Les 21 clients de benchmark réutilisent leurs objets dont les SHA source/objet
sont vérifiés ;les SDK liés sont complets et cohérents,aucune substitution de membre.
Leurs binaires sont identiques au candidat déjà qualifié du
[lot de coordonnées](../ground-mesh-coordinates-20261024/README.md) :ses21 seuils
gardent leurs preuves datées par identité. Les208 paires de corpus de ce lot
restent des preuves historiques,sans rejeu ici. Aucune nouvelle mesure CPU,
flamegraph,grande campagne de corpus ou nouveau visuel.

La rasterisation verticale,les autres conversions/identités régionales,la parité
de configuration Java et les dettes transversales restent ouvertes. Aucun scan
statique global propre ni nouveau décompte de458 diagnostics n'est revendiqué.
Aucun ticket global ni case supplémentaire n'est clos par ce retrait.

`verify.py` contrôle les hashes,preuves sélectionnées et sources avec `--check-source`.
`evidence.zip` contient un tar.xz avec chaque original nommé et hashé dans le manifeste.
Les SDK complets figés restent sous build/ground-mesh-retirement-20261024/reference.
