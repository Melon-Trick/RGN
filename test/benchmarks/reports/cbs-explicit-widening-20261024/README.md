# CBS : élargissements numériques explicites

LINT-002 / ARCH-001, 24 octobre 2026. Référence `83d3d4bc`.
Le contrat CBS échouait sous Clang22 avec les flags stricts CMake : **14 erreurs
sur huit sites**, toutes `-Wdouble-promotion`. Le relevé de17du20octobre est une
preuve historique ; trois conversions avaient déjà été clarifiées depuis.

Les huit conversions float→double sont maintenant explicites dans les propriétaires
existants de géométrie de paire, d'occupation physique et leur fixture. L'addition
rayon+marge reste évaluée en **float, puis élargie**. Convertir les opérandes avant
l'addition changerait l'arrondi ; ce lot conserve l'ordre et les valeurs existantes.
Aucun nouveau helper, algorithme, branche de mode, callback ou type public.

## Cinq catégories de qualification

| Catégorie | Preuve et périmètre |
| --- | --- |
| Diagnostic reproduit | Contrat CBS refusé14fois sur huit sites avec Clang22 ; mêmes flags après : zéro erreur. Seuls les deux flags GCC non reconnus par Clang sont retirés dans l'adaptateur d'analyse, comme dans le contrôle antérieur ; flags de production et règles inchangés |
| Contrats exécutés | `cbs-domain-contracts` et `indexed-adjacency` passent avant/après sous Windows GCC13 et Linux GCC13 ; deux programmes par OS, mêmes assertions et sorties CTest |
| Code produit | Huit objets GCC et les deux archives natives complètes sont identiques octet par octet avant/après ; binaire Linux identique. Le binaire Windows relinké diffère : aucune identité complète de ce PE n'est revendiquée |
| Revue et composition | Clang-tidy strict passe sur le consommateur CBS et les trois headers ciblés ; les calculs restent dans leurs propriétaires, sans nouvelle API ou mécanisme d'autorité. Les avertissements hors de ce filtre ne sont pas qualifiés |
| Frontières et non-régression | Aucun changement C/C++ public/Java/Studio, ABI1.139 et configuration conservées ; réutilisation explicite de la qualification SDK de83d3d4bc par identité des archives. Aucun nouveau passage global FFM/Recast/benchmarks, gain CPU ou mémoire annoncé |

Les sources avant/après, commandes, flags, erreurs et résultats des contrôles sont
dans `evidence.zip`. `qualification.json` distingue compilations, code produit et
le prochain constat ouvert. Vérifier avec `python verify.py --check-source` sur
ce checkout, ou sans cette option pour vérifier l'archive historique seule.

## Limites et dette suivante

Le propriétaire de routage incrémental passe aussi la compilation Clang stricte.
Son fixture `indexed-adjacency` reste **refusé par Clang-tidy :11 diagnostics** :
deux du header, trois d'imports et six sur des lectures d'états déplacés. Il faut
préserver les garanties de déplacement, les refus sous ledgers différents et
les assertions ; ce lot de conversions ne les corrige pas et ne les masque pas.
Un premier lancement étiqueté « after-windows » avait précédé les modifications
réelles après un refus de chemin dans le driver de gel ; il est exclu des preuves
après correctif. Les seuls retours après correctif sont `after-casts-*`.

Le scan global ancien (21diagnostics/16unités) ne décrit pas le HEAD : les804
fichiers natifs uniques de la base Linux configurée ne sont pas tous analysés ici.
LINT-002/ARCH-001 restent ouverts ;120cases cochées/102ouvertes,11tickets actifs.
Les neuf grands refus Ground et les limites exactes CBS ne sont pas résolus par
ce correctif de compilation. Aucun nouveau test ne remplace les contrats existants.
