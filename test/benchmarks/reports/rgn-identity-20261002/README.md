# Migration RGN — 2 octobre 2026

Contrats, includes/namespaces, ABI C et plugins, CMake, Java/Maven, Studio et
outillage propriétaires migrés ensemble. Source canonique :
[Melon-Trick/RGN](https://github.com/Melon-Trick/RGN).
[Contrat de migration](../../../../docs/product_identity.md).

Les six identités numériques intégrées restent identiques aux captures antérieures :
un header C-compatible fournit leur contrat commun, avec assertions C++/C et
contrôle Java par le probe natif. La reproduction isolée échoue avant conservation
des valeurs et passe après. Le hash FNV-1a des noms applicatifs ne change pas.
Les lecteurs acceptent les anciens en-têtes ; les nouvelles écritures utilisent RGN.
Les packages obsolètes devenus vides sont supprimés. Archives, fixtures, dépendances
vendored et intégration Foxglove protégée ne sont pas renommées.

## Validation retenue

[Receipts, sources et résultats négatifs](evidence.zip). Les commandes exactes sont
dans les reçus `regression.json`, leurs sorties dans les fichiers voisins.
La copie Linux temporaire a un HEAD historique : ses sources testées sont décrites
par les manifestes, pas par ce HEAD. La mise en forme ultérieure des 1 415 fichiers
C/C++ est comparée fichier par fichier à cette copie, après normalisation par le
même formateur : aucune différence de source canonique. Le premier contrôle
agrégé a échoué ; il est également conservé, sans le présenter comme une passe.

| Contrôle | Résultat et périmètre |
| --- | --- |
| Clang 22/libstdc++ 13, Ubuntu x86_64, Ninja, Release, warnings stricts | Compilation des cibles configurées native, SDK, Studio/report réussie |
| Campagne native complète | **367/371**, quatre refus conservés ; pas de qualification globale |
| Rejeu après correction du consommateur C utilisant un hash de marque | **12/12** contrats CTest de frontière : ABI/bindings, C API/signatures, SVO, runtime/archives, identité, shader |
| Outillage Linux | 119 tests exécutés, trois ignorés, aucun échec |
| Java Windows, JDK 25 | Gradle `check build verifyPublication` passe : contrats purs, Javadoc, format, publication locale |
| Java Linux, JDK 25 et bibliothèque native Clang | `nativeTest` échoue à l’admission de formation sur route Ground composite ; la suite FFM n’est pas certifiée |
| Installation SDK et consommateurs externes | C++, plugin dynamique et C ABI passent avec `find_package(RGN)` et bibliothèque installée |
| Format Clang 22 | 1 415 fichiers propriétaires contrôlés ; stabilité de la table X contrôlée séparément |
| Shader embarqué | SHA source et mots SPIR-V conservés ; contrôle manifeste passe, aucune nouvelle compilation shader |

Le refus C de la campagne complète provenait de deux consommateurs qui recalculaient
le domaine Volume depuis le nouveau nom. Ils utilisent désormais la constante
partagée, et le rejeu C passe. Les trois autres refus restent ouverts :

- `rgn.editor-reports` et `rgn.editor-traffic-corpus` : même arrivée terminale
  Recast incomplète après 1 800 pas, aucune exception de fixture introduite.
- `rgn.editor-comfort-stair-terrace` : direction inverse, `invalid_command` après
  580 pas ; quotas et certificats inchangés.
- Java FFM : `JavaActionTest.exercise`, appelée par
  `JavaMotionPlanTest.selectedGroundLinks`, refuse la formation native sur une
  route composite ; les assertions précédentes de plan/actions passent.

Les reçus complets contiennent les résultats des consommateurs historiques, dont
les scènes de foule, formations 20/28 et catalogues CBS à douze agents. Ils ne
résolvent pas les anciens catalogues à 24 ni les neuf blocages Ground.
Les refus de compilation précédant les petits correctifs de portabilité sont
conservés avec leurs preuves ciblées dans les rapports propriétaires.

## Limites et reprise

Vulkan et laboratoire sont désactivés dans cette configuration ; Windows natif
et macOS ne sont pas qualifiés. GCC 13 Release reste refusé par son diagnostic
`-Wnull-dereference` sur l’insertion vectorielle des spans de trajectoire : aucun
warning supprimé. Aucun gain de performance annoncé, aucune garde détendue.
Les références de régression antérieures à RGN restent intactes ; leurs noms et
hashes de workloads ne sont pas automatiquement assimilés au produit renommé.
Une comparaison de performance doit qualifier cette frontière explicitement.

ARCH-001, KIN-001 et PLAN-001 restent ouverts. Corriger les refus de mouvement et
d’admission par leurs contrats partagés, puis rejouer leurs variations et les
consommateurs historiques avant toute clôture comportementale.
