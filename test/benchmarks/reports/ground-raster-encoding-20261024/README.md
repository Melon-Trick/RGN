# Ground : encodage vertical vérifié et refus typés

Qualification du 24 octobre 2026, référence SDK complète
`ef69bc3bdca81adfedb13a039d8915bf9dfa8ddb`, ABI 1.139 conservée.
Ce lot corrige une cause commune de rasterisation ; les conversions horizontales
et les dettes Ground globales restent ouvertes.

## Défaut reproduit et résultat

La conversion entière précédait le contrôle du domaine vertical existant. Des
hauteurs étaient saturées à son plafond ; une valeur finie de `1e10` débordait
la conversion et pouvait fabriquer un sol près de zéro. Les deux SDK complets
de référence reproduisent une construction publique réussie et une route sur
ce faux sol. Le candidat retourne désormais `invalidInput`, sans polygone ni
route fabriquée. À 8191 voxels, l'ancien refus `emptySurface` devient également
le refus explicite d'entrée non représentable.

Le propriétaire pur `ground_builder_rasterization_contract.h` prépare les spans
après clipping : produit binary32 et arrondis historiques conservés, puis contrôle
de finitude et de représentation avant cast. Les triangles, quads et boîtes
partagent ce contrat. Le domaine 13 bits, le layout des spans et les pools de
2048 éléments restent inchangés. Aucun plafond de monde ni défaut n'est relevé :
des bornes verticales très hautes restent admises si la géométrie réellement
émise est représentable. Une boîte pleine finissant à 8191 reste valide ; un
plan à 8191 nécessitant une épaisseur supplémentaire est refusé.

Le résultat privé distingue réussite, entrée non représentable et échec
d'allocation. Le provider conserve son ancien résultat public d'échec de
rasterisation pour les allocations refusées. Engine propage maintenant le
`invalidInput` existant au lieu de l'écraser en `buildFailed` : le premier échec
FFM ayant révélé cette perte de cause est conservé, son assertion n'est pas affaiblie.

Le domaine et la quantification d'origine ont été confrontés aux sources primaires
[Recast.h](https://raw.githubusercontent.com/recastnavigation/recastnavigation/main/Recast/Include/Recast.h)
et [RecastRasterization.cpp](https://raw.githubusercontent.com/recastnavigation/recastnavigation/main/Recast/Source/RecastRasterization.cpp).
Le contrôle RGN traite la capacité avant la conversion ; il ne dépend pas d'un
clamp pour rendre un cast valide. Aucune bibliothèque ni copie d'algorithme Java
ajoutée ; notices des sources adaptées conservées.

## Propriétaires et composition

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Configuration publique figée et géométrie capturée par le build Ground |
| Candidate | Heightfield et maillage privés ; les producteurs partagent la préparation du span |
| Certificate | Résultat privé de représentation/allocation, contrôles de construction existants |
| Admission | Publication du provider puis enregistrement Engine uniquement après construction complète |
| ExecutionAuthority | Aucun avancement ni transfert du mouvement pendant cette construction |

Un refus peut laisser un préfixe dans le heightfield privé ; il ne remplace pas
un maillage admis. Le chemin optionnel non reconnu rend la main au producteur
ordinaire, sans relance ni remboursement de quota. Le helper est O(1) en temps
et espace auxiliaire/retenu par span, sans allocation, callback ou mutation de
sortie ; traversée, fusion/allocation des spans et destruction restent exclues.
Aucun gain asymptotique ou CPU revendiqué.

## Cinq catégories de validation

1. **Encodage et producteurs** : 73 719 comparaisons sur les 8191 bins valides,
   trois pas et fractions ; 360 variantes sur cinq chemins, deux aires, trois
   échelles, deux origines et six hauteurs. Les cinq refus d'allocation restent
   distincts des refus de représentation.
2. **Admission et état conservé** : trois partitions, trois échelles et deux
   origines ; 18 témoins provider et 18 Engine, 72 refus par frontière et 36
   directions du maillage conservé. Les probes publics avant/après utilisent
   exclusivement les déclarations publiques et un SDK complet par rôle/OS.
3. **Ports et régressions** : 22 contrats natifs et cinq de ports par OS, soit
   54 exécutions finales ; Gradle `check nativeTest build verifyPublication`
   Windows/Linux. Par OS : 18 constructions FFM, 18 publications Engine,
   144 refus typés et 36 directions conservées. Les anciens 51 cas mathématiques,
   capacités exactes, refus réels et parcours C/Java restent passants. La fabrique
   Java de configuration est déplacée sans modifier ses valeurs.
4. **Revue et mémoire** : huit unités/headers Clang stricts propres. ASan/UBSan/
   float-cast-overflow instrumentent les quatre producteurs modifiés et la fixture,
   le reste du SDK demeure non instrumenté. Memcheck exécute la fixture liée au
   SDK final complet : 7367 allocations/libérations, zéro erreur et aucun bloc
   retenu. Les diagnostics initiaux, erreurs de harness et cause Engine sont conservés.
5. **Consommateurs historiques** : 208 paires de captures natives Recast,
   mondes édités et deux directions, Windows/Linux. Hors quatre champs CPU et
   identités de sources bijectives par processus, les résultats sont identiques.
   Les 21 benchmarks passent : 18 exécutables identiques, trois comparatifs
   modifiés sous leurs seuils d'origine avec contrôles stables. Deux figures
   natives inspectées conservent maillages, corridors et axes ; leurs temps de
   capture ne sont pas des mesures comparatives isolées.

| Benchmark modifié | Référence médiane | Candidat médian | Limite d'origine |
| --- | ---: | ---: | ---: |
| ground-navigation | 223,513 ms | 227,091 ms | 245,864 ms |
| ground-streaming | 393,594 ms | 390,264 ms | 432,953 ms |
| ground-scenarios | 17,427 ms | 17,581 ms | 22,427 ms |

## Limites et suite

La conversion X/Z et la précision du clipping restent à corriger. Une empreinte
de `1e10` couvrant le champ produit encore une couverture incorrecte dans la
référence, avec débordement de cast diagnostiqué ; le présent lot ne modifie pas
ces opérations. Il faut un contrat spatial partagé, sans exception de scène ni
cap global ajouté. Ces cas ne sont pas qualifiés par les passages mémoire ci-dessus.

Les anciennes sondes brutes bool utilisent l'interface privée d'avant migration :
leurs logs/commandes sont historiques. Ne pas les relier aux headers privés typés
courants ; utiliser l'overlay `before/` correspondant ou les probes publics.
Les essais rapides avec objets substitués sont du feedback, pas une qualification
du SDK complet ni une mesure CPU. Le lot ne qualifie ni tous les tests Studio,
ni une session GUI, ni l'ensemble des capacités/identités Ground. ARCH-001,
LINT-002 et PLAN-001 restent ouverts ; aucun cas global coché par ce correctif.

## Preuves

`evidence.zip` contient un seul `evidence.tar.xz`, avec sources avant/après,
recettes, diagnostics et captures ; les SDK/exécutables/objets ne sont pas dupliqués.
`manifest.json` vérifie chaque membre. `verify.py --check-source` contrôle aussi
les producteurs courants, les 193 headers, le schéma/défauts, le baseline 164 et
les SDK natifs finaux. Les deux figures montrent en orange le monolithique,
en bleu le streaming ; mêmes axes, métriques natives et légende explicite.

![Référence](reference.png)
![Candidat](candidate.png)
