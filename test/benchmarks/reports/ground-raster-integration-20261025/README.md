# Ground horizontal — intégration qualifiée

Le défaut de couverture des triangles dépassant largement la grille est corrigé
dans le propriétaire privé de rasterisation. Les coordonnées de cellule sont
bornées **avant** leur conversion entière ; les triangles sont préparés dans le
rectangle réellement demandé avant le parcours des cellules. Les chemins rapides
boîte/quad utilisent le même contrat d'indices. Les normales conservent le calcul
binary32 ordinaire et recalculent depuis les positions originales en binary64
si sa norme s'annule ou déborde. Aucun rayon, pente, budget, défaut ou ABI ajouté.

Le noyau segment/plan est celui [qualifié séparément](../binary32-plane-construction-20261024/README.md).
Les helpers remplacés disparaissent ; aucun moteur ni stratégie parallèle n'est
introduit. La préparation est O(1) par triangle : quatre plans, sept sommets au
plus, stockage de pile borné. Les commentaires d'implémentation distinguent cette
borne du coût des cellules, fusions de spans, allocations et callbacks exclus.
Ce lot corrige la plage numérique ; il ne revendique aucun gain CPU propre.

## Composition et portée

| Contrat | Propriétaire existant et garantie conservée |
| --- | --- |
| Intent | `GroundBuildSettings`, géométrie et bornes fournies au builder ; aucun réglage caché dans les helpers |
| Candidate | Heightfield et maillage privés pendant la construction ; refus avant remplacement d'une région publiée |
| Certificate | Résultats typés de rasterisation/build : plage représentable ou cause de refus conservée ; aucun certificat universel de géométrie exacte |
| Admission | Publication provider/Engine existante ; les tests d'échec, de mémoire et de publication sont rejoués |
| ExecutionAuthority | Cette préparation ne fait avancer aucun corps et ne transfère aucune autorité de mouvement |

Les helpers purs portent leur contrat de valeur, sans hiérarchie virtuelle ni
événement par sommet. Le transport C et Java utilise le même calcul natif ;
aucun algorithme n'est recopié dans les bindings.

## Cinq catégories de validation

1. **Régression et variations** : 432 couvertures brutes, 21 normales horizontales,
   32 pentes/sens et 648 constructions C++ par OS ; échelles, translations,
   tessellations, axes et partitions variés. Les cas d'indices comprennent
   soustraction débordante, subnormaux, frontière int32 et troncature négative.
   L'ancien rouge est conservé dans le [rapport du prototype](../ground-raster-clipping-20261024/README.md).
   Un contrôle actuel du SDK complet confirme encore 13/16 cellules avant et
   16/16 après : vert = span présent, rose = absent, axes et paramètres communs.
2. **Contrats et consommateurs** : 36 contrats Windows et 36 Linux passent,
   Gradle/FFM/publication par plateforme compris. Java exécute 324 constructions,
   324 publications Engine et 648 directions par OS. Studio desktop est recompilé
   et six contrats de consommateurs passent sous Windows ; 17 tests d'outillage
   vérifient la composition des scopes permanents `ground-build` et `multi-domain-cost`.
3. **Revue et mémoire** : sept unités/headers passent Clang 22 avec les règles
   fatales du projet. Quatre producteurs Ground et le noyau de plan, ainsi que
   la fixture, sont instrumentés ASan/UBSan/float-cast ; le reste du SDK ne l'est
   pas. Memcheck sur le SDK complet : 84 242 allocations et libérations,
   aucune erreur ni mémoire vivante à la sortie.
4. **Corpus et compatibilité** : 208 paires JSON Recast et 24 paires CSV,
   trois mondes édités, deux sens et deux OS. Comparaison de tous les champs,
   sauf quatre durées et les identités de source sous bijection vérifiée.
   Les 29 variantes streaming sérialisées restent identiques octet par octet.
   Headers publics, constantes générées, ABI 1.139 et baseline numérique 164
   restent inchangés. Dans chacune des archives natives complètes, seuls quatre
   objets de construction changent sur 427 ; 28 objets de requêtes/routage,
   dont les deux propriétaires du coût multidomaine, restent identiques.
5. **CPU historique** : 21 contrats absolus passent pour les deux SDK ;
   18 entrées sont identiques. Les comparatifs navigation et streaming passent.
   La série interne de 32 requêtes streaming est à **190,892 ms**, sous
   **320 ms**, sans observation hors plafond, warmups compris. Le comparatif
   initial `ground-scenarios` reste **inconclusif** : contrôles référence
   54,439/61,555 ms, candidat dans sa limite. Après diagnostic PMU conservé et
   fin des autres travaux lourds, une seule reprise ciblée avec mêmes binaires,
   CPU et politique passe : référence **17,647 ms**, candidat **17,592 ms**,
   contrôle **17,521 ms**. Huit triplets, un warmup, limites 10 %/5 ms inchangées.
   La campagne initiale n'est ni écrasée ni transformée en succès ; la
   qualification CPU compose ses passages et cette reprise explicitement délimitée.

![Couverture native](coverage.png)

## Limites conservées

Le repli de normale répare sa plage arithmétique ; il n'est pas un prédicat
d'orientation exact pour toutes les combinaisons d'échelles. Chaque intersection
segment/plan est correctement arrondie sous son contrat, ce qui ne constitue
pas une preuve de rasterisation exacte de tout polygone après arrondis successifs.
Les capacités/bornes verticales conservent leurs refus typés. Les sources et
observations doivent respecter les contrats existants de construction/publication.

Ces campagnes finies ne qualifient ni tous les mondes, ni toute la mémoire,
ni Studio interactif/macOS. Les neuf grands refus Ground, ARCH-001, LINT-002 et
PLAN-001 restent ouverts. Aucun optimum CBS exact n'est revendiqué. Les anciens
refus CPU du prototype, antérieurs à la correction du
[coût multidomaine](../domain-route-cost-20261024/README.md), restent documentés.

L'archive contient sources, commandes, reçus, JUnit, captures et diagnostics,
sans objets, exécutables, copies de SDK ni profils binaires. Elle a été relue
avant publication. `verify.py` vérifie l'intégrité et les contrats de ces preuves ;
`--check-source` ajoute le contrôle des fichiers source courants. Il ne rejoue
pas les builds. Les extraits bruts devenus redondants peuvent ensuite être retirés
selon le [cycle de vie](../../../../docs/storage_lifecycle.md).

Après vérification, les deux dossiers de corpus terminés du checkout sont
retirés : **278 441 748 octets logiques**, 487 fichiers. Leur doublon WSL sous
`/tmp` est aussi retiré : **147 516 104 octets**, 245 fichiers Linux, sans
déduire de contraction du VHD. Chaque rapport correspond à son empreinte
archivée ; seuls les clients compilés et leurs fichiers de dépendances
reconstructibles sont supplémentaires. SDK courants et références conservés.
Le vérificateur passe encore après retrait des dossiers bruts.
[Reçu Windows](retirement-windows.json) · [Reçu Linux](retirement-linux.json).

[Manifeste et empreintes](manifest.json) · [Preuves compactes](evidence.zip).
