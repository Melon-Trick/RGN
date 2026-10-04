# CBS : supports de routes avant admission

Lot du **4 octobre 2026**, ARCH-001 / PLAN-001. Sur les huit catalogues physiques
natifs existants, mêmes inputs, routes et coûts : médiane **997.45 → 382.71 ms**
(−61.6 %), huit tours avec contrôles de référence stables. Le gain porte
sur cet exécutable natif, sans qualification de vitesse Studio ni globale.
Les catalogues Studio à 24 restent refusés à un million de contrôles.

## Changement et architecture

Le domaine relatif collecte les certificats scalaires complets noPath déjà
calculés à départ nul. Une route est retirée uniquement si chaque route du
domaine d’un autre participant est exclue par une preuve complète sur le même
snapshot et la fenêtre validée. Résultats partiels, coûts finis et absence de
preuve gardent la route. Normalisation avant admission, réduction stricte puis
matching depuis l’objectif unaire actuel ; les clés/options retenues sont figées.
Le plancher parent, la frontière best-first, le domaine général, les budgets
et la certification/publication restent communs.

Contrat dans `reservation_cbs_route_support_contract.h`, collecte,
normalisation et minimum unaire dans leurs unités `cbs/`. Concepts exigés par
les consommateurs ; stratégie statique pour le catalogue privé, ownership
emprunté et synchrone. 1 024 octets de stack, aucun nouveau cache/callback/indice
retenu ni allocation de collecte. Le stack n’est pas une mesure globale PMR.
Les coûts stockés sont encodés avec présence indépendante de tous leurs bits,
sans sentinelle numérique : slots **72 → 64 octets** sur cette configuration,
même capacité/identités/charges, économie de 32 768 octets à 4 096 slots.
Aucun nouveau mode public/ABI, branche de scène ou algorithme Java.

La [cohérence d’arcs de Poole et Mackworth, §4.3](https://artint.info/3e/html/ArtInt3e.Ch4.S3.html)
inspire la suppression d’une valeur sans support. L’adaptation est propre aux
certificats physiques RGN ; elle ne prouve pas une solution globale ni
l’optimalité parmi tous les chemins géométriques possibles.

## Cinq catégories de validation

1. **Contrats indépendants** : 1 312 500 configurations de masques/preuves,
   2 400 000 affectations possibles conservées, 512 000 valeurs sans support
   supprimées ; ordre, bits hauts/64 routes, inconnus, certificats partiels et
   départs non nuls. 12 normalisations couvrent clone, choix conservé/remplacé,
   annulation à chaque route, refus sans admission/publication.
2. **Quotas et stockage** : 72 variantes physiques (échelle, transformation,
   ordre, rayon, quotas 1/2/3), dont 24 nouveaux succès au quota d’un nœud ;
   test courant rouge sur la production précédente et vert après.
   256 croisements de valeurs/complétudes, 768 lectures exactes : null,
   ±0, dénormal, max, infini et payloads NaN signés. 13 500 minima historiques,
   491 520 identités / 2 457 600 lectures conservés. Budget fixe de 64 octets :
   rouge avant (slots 72), vert après, charges et libération exacte.
3. **Consommateurs historiques** : CBS **11/11**, élargi/Recast édité dans les
   deux sens **18/18**, coordination C++/C/Java **35/35**, Java FFM/Javadoc/
   publication locale. Trois unités sous lint strict ; revue cognitive et
   ownership. Moteur 22, préparation routes 9, matching 22, normalisation 10,
   minimum unaire 7 ; paire 33 et départ 38 restent sous ARCH-001/PLAN-001.
4. **Studio varié** : dix replays (quatre originaux, six variantes de corps,
   ordre et transformation). Deux scènes à 12 arrivent, 24 arrivées au total,
   routes/coûts/temps exacts ; huit 24 restent `budgetExceeded`, sans publication.
   Dix gardes `search_bytes` d’origine passent ; sécurité native conforme,
   physique hôte `not_simulated`, aucune preuve d’impossibilité des refus.
5. **Performance et ressources** : 21 contrats de benchmark originaux et
   21 comparatifs contrôlés passent, mêmes workloads et politique native-common.
   Comparatif additionnel des huit catalogues physiques, objet de test identique
   lié aux deux bibliothèques ; huit tours, seuil initial 10 % + 5 ms, aucun
   seuil augmenté. Médiane contrôle 994.49 ms.
   Les crédits publics et vérifications routes/coûts/publication sont inchangés ;
   l’attente interne d’admissions des anciens tests devient exactement un nœud.

| Participants (chaque sens) | Admissions | Contrôles | Pic scratch (octets) |
| --- | --- | --- | --- |
| 2 | 2 → 1 | 251 → 246 | 919 416 → 886 280 |
| 16 | 9 → 1 | 5 617 → 3 585 | 934 648 → 897 144 |
| 64 | 33 → 1 | 231 208 → 100 822 | 1 046 392 → 958 200 |
| 128 | 65 → 1 | 1 821 394 → 742 276 | 1 338 744 → 1 096 952 |

![Contrôles et durée mesurés](native-gain.png)

Bleu : référence ; vert : intégré. Une même échelle par panneau ; durée totale
des huit catalogues, médianes avec contrôle stable. Les compteurs sont les
valeurs réellement produites, sans renommage pour cacher un écart.

| Scène Studio | Contrôles | Admissions | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 719643 → 719643 | 907 → 907 | 3751936 → 3719168 |
| catalog-12-volume-True | 168400 → 168400 | 53 → 53 | 2988384 → 2955616 |
| catalog-24-volume-False | 1000000 → 1000000 | 360 → 358 | 5986592 → 5970168 |
| catalog-24-volume-True | 1000000 → 1000000 | 201 → 189 | 5690936 → 5649200 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 548 → 548 | 6777896 → 6744416 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 360 → 357 | 5973752 → 5954768 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 358 → 350 | 5877216 → 5850864 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 426 → 425 | 6609840 → 6576320 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 217 → 199 | 5736680 → 5690376 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 231 → 218 | 5761768 → 5714560 |

## Refus conservés et portée

L’étape initiale intégrée à slots 72 a augmenté trois pics Studio :
24 aller +16 344 octets, ordre aller +13 784, transformation aller +6 416.
Elle a été rejetée par les gardes existants et conservée avec ses sources,
rapports et timings. Le stockage compact corrige ces refus ; aucun seuil
n’a été relâché. Les premiers échecs de compilation et l’ancienne assertion
d’admissions exactes sont également archivés. Les timings prototypes/slots 72
ne qualifient pas la production finale à slots 64.
L’évaluation différée reste [rejetée](../cbs-lazy-bound-rejected-20261004/README.md).
Les anciennes 48 variantes aux quotas 2/3 restent dans la régression actuelle.

PLAN-001 et ARCH-001 restent ouverts. Prochaine action : mesurer les preuves
complètes perdues lors des raccourcis de minima agrégés sur les originaux 24,
avant toute nouvelle rétention ou lecture. Les capacités mixtes, autres domaines,
mémoire globale, physique hôte, GPU et plateformes restent hors qualification.

## Preuves et rejeu

Référence Git **686f7d26** ; checkout WSL de validation **c738208ce6e18a2b83eb3d1b52e892d73479ad5f**,
sources propriétaires synchronisées et SHA vérifiés. Linux x86_64, Clang 22.1.8
Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1, JDK 25 ; Studio/Ground/
avoidance/Jolt activés, Vulkan/LAB/profiling désactivés. Les scopes utilisent
`tools/test/development.py`, Gradle `nativeTest` puis publication locale.
Build configuré réutilisé. Rapports vivants sous Linux `/tmp`, archives copiées
une fois terminées. Sources, commandes, configs, sorties brutes, XML, samples,
contrôles et refus dans [evidence.zip](evidence.zip) : **2253 entrées**,
**3989338 octets**, SHA-256 `376ad69451c39fa6b41d586800b007d130d43ee70e41f9c18cf704c8d54f3f7e`.
[Manifest](manifest.json), [mesures](summary.json), [gardes du dépôt](guards.json).
Les bibliothèques finales exactes sont communes aux replays Studio et aux
deux campagnes de timing ; admission de l’archive vérifiée par SHA et lecture ZIP.

Après extraction, les producteurs sous `producers/` décrivent leur provenance
et leurs chemins ; adapter `main/root/build` au checkout local. Utiliser
`qualify_cbs_route_support.py`, `finalize_cbs_route_support.py`, puis les deux
producteurs de timing (`--prepare` puis exécution) seuls, sans build concurrent.
Le scope CBS bornes conserve les régressions dans le dépôt ; les générations
standalone/prototypes et anciens sources sont des preuves historiques distinctes.
