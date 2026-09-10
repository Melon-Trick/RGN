# Flags C et exports de plugins — 10 septembre 2026

Suite du commit `8280ac5a`. Les 31 constantes de flags conservent leur valeur et
leur déclaration en enum ; les comptes de décalage sont explicitement non signés.
Les opérations de combinaison et de lecture utilisent le typedef de flags, avec
des conversions explicites des opérandes enum signés en C. Les assertions des
tests C continuent toutes à être évaluées ; leurs accumulateurs ne sont pas
transformés en expressions qui court-circuiteraient les appels suivants.

Le helper `convertHeuristic`, utilisé uniquement dans son fichier, passe dans un
namespace anonyme. La définition C++ de `bts_native_api_version` emploie `()` ;
la déclaration publique conserve `(void)` pour son contrat C strict.

## Suppressions ciblées

La suppression existante `modernize-redundant-void-arg` est replacée immédiatement
au-dessus du prototype C ; son commentaire avait été coupé par le formatteur,
la rendant inopérante. Le commentaire explicatif est maintenant séparé de la
directive pour éviter ce déplacement.

Le seul nouveau bloc `NOLINT` vise `misc-use-internal-linkage` autour de la
fonction exportée `bts_plugin_get_descriptor` de la fixture. Le loader cherche
exactement ce symbole dans la bibliothèque dynamique : le rendre `static`
casserait ce contrat. Aucun fichier ni règle entière n'est exclu du lint.

## Preuves

- Build complet Release Windows ARM64 réussi, LLVM MinGW `20260826`,
  Clang 23.1.0 / libc++.
- **31 valeurs de flags et quatre tailles de types identiques avant/après**,
  compilées et exécutées en C17 et en C++20 : quatre configurations comparées.
  Les headers d'avant proviennent de `git show 8280ac5a`.
- `llvm-readobj --coff-exports` retrouve **les mêmes 117 noms et ordinaux** dans
  la DLL C, ainsi que l'entrée exportée de chacun des quatre plugins. Les adresses
  de code ne sont pas un critère de compatibilité et ne sont pas comparées.
- **80/80 tests natifs**, dont signatures/layout/exports ABI, chargement des
  plugins normal/incompatible/en échec/legacy, trois corpus Recast et quatre
  images ; 27,96 s avec lint et Gradle concurrents.
- **31/31 intégrations Minecraft** sur la DLL reconstruite : 17 navigation,
  14 replay, aucune erreur ni test ignoré ; architecture Gradle validée.
- **21/21 contrats historiques**, exécutés ensuite en série sans build ni lint,
  en 10,36 s. Baselines inchangées. Streaming : 32 recherches en 211,144 ms,
  250 000 triangles et 128 tuiles, 1 140 points, checksum 38 496 ; zéro tuile
  reconstruite à chaud et une seule après édition. Aucun gain n'est déduit de
  ce passage isolé.
- **265 fichiers analysés** par clang-tidy en 196,8 s : **243 propres, 22 en
  échec**, contre 222/43. **189 diagnostics uniques restent**, contre 233 :
  40 alertes bitwise, deux de prototype et deux de linkage ont été traitées.
- Format de 504 fichiers et scan de dette de 790 sources réussis. Les quatre
  images sont régénérées ; la planche de progression en boucle a été inspectée.

[api-validation.json](api-validation.json) conserve les comparaisons de
constantes/exports, l'inventaire actuel et les empreintes des images et de la DLL.
Les journaux locaux sont sous `build/lint-api-*`. WSL et l'exécution physique
Minecraft restent à vérifier ; le lint global n'est pas encore vert.
