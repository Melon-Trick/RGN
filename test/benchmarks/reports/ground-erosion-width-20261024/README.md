# Érosion Ground sans débordement de rayon

Qualification ciblée du24octobre2026,référence `06416cfc`,ABI1.139 et baseline164 conservés.
LINT-002/ARCH-001/PLAN-001 restent ouverts ;120 cases cochées/102 ouvertes,11 tickets actifs.

## Défaut et contrat

Sur un sol de32×32 voxels,le SDK original refuse correctement un rayon127,
mais publie neuf polygones aux rayons128,129 et256 sur Windows et Linux.
Le seuil `radius*2` était ramené à un octet :128 devenait zéro ;à `INT_MAX`,
la multiplication signée débordait aussi,comme le confirme le témoin UBSan.

Le point d’entrée conservé choisit maintenant une représentation8/16/32 bits
selon le seuil,calculé après élargissement. Un seul kernel sous contrat statique
`DistanceStorage` réalise les mêmes deux passes chamfer2/3 ;les additions saturent
sans débordement. Le chemin courant garde un octet/span,les demandes plus grandes
en utilisent deux ou quatre. Aucun réglage,plafond ou mode public supplémentaire,
aucun fallback vers un rayon réduit. L’ancien corps concurrent est remplacé.
Les autres fonctions du fichier sont intégralement conservées,hors inclusions/espaces.
L’exception de taille héritée721 lignes est retirée :ancien propriétaire et nouveau
kernel respectent maintenant la limite commune600,contrôlée directement par CMake
sur les deux OS. Cette dernière modification concerne uniquement le garde ;les
validations de comportement précèdent ce retrait,le graphe et ses options restent inchangés.

Le compact heightfield reste un **Candidate** privé dérivé de l’**Intent** public.
Les validations et faits de construction constituent le **Certificate** existant ;
ce correctif ne transforme pas la métrique approchée en preuve euclidienne exacte.
L’**Admission** reste l’unique remplacement final de la génération du provider.
Aucune **ExecutionAuthority** n’est ajoutée ou transférée par ce calcul.
Le refus d’allocation laisse le masque inchangé ;un build refusé conserve la génération
publiée. Les ports C/Java consomment le même noyau et les refus typés existants.

Pour c cellules et n spans :O(c+n) temps,n×1/2/4 octets auxiliaires,O(1) autre espace,
zéro stockage retenu ;sélection O(1). Les coûts des callbacks,allocation/libération
et chronométrage sont exclus de ces bornes. Aucun gain CPU global revendiqué.

## Cinq catégories de validation

| Catégorie | Preuves et périmètre |
| --- | --- |
| Masques et stockage | Par OS,39 configurations de grilles/rayons dans deux modes d’allocation :refus sans mutation puis masque attendu,octets demandés exacts,zéro bloc restant. Rayons0/1/2/3,127/128/129,255/256,32767/32768/65536 et `INT_MAX`. En plus,16 masques troués×6 rayons×3 représentations donnent96 comparaisons égales ;types bool/signé/flottant exclus. |
| Parcours publics et transports | Par OS,66 builds C++ :trois échelles×trois partitions,12 admissions dont trois sols512² aux rayons127/128/129,54 refus emptySurface avec génération conservée. Enveloppes et route centrale vérifiées. Java/FFM :trois contrôles positifs et18 refus BUILD_FAILED par OS. Sept contrats natifs et cinq contrats de ports par OS,une suite Gradle nativeTest/check/build/publication locale par OS. Aucun rejeu GUI global annoncé. |
| Mémoire et revue | Témoin UBSan rouge sur le débordement original,puis ASan/UBSan verts sur le test et toute l’implémentation d’aires/kernel ;reste du SDK non instrumenté par sanitizers. Memcheck voit tout le SDK :zéro erreur/fuite,13897 allocations/libérations avant malgré le verdict fonctionnel rouge,9704 après. Nouveau header et test Linux/Clang22 stricts propres ;douze constats hérités restent dans les autres fonctions d’aires. Aucune soustraction au scan global daté. |
| Historiques externes | Dungeon,nav_test et undulating en marche,SDK figé/corrigé par OS :208 paires de captures,mondes édités et deux directions. Géométrie/payload/résultats identiques ;quatre champs CPU exclus explicitement et identités locales de sources reliées par bijection injective,écarts bruts retenus. Le cas historique undulating-links au timeout600s reste hors qualification de ce lot. |
| Performance et flamme |21 entrées Linux protégées rejouées,18 binaires identiques ;trois clients Ground modifiés qualifiés sous les seuils originaux,huit triplets après chauffe et contrôles de référence passants. Médianes processus référence/candidat :Ground187,754/186,420ms,streaming333,360/328,846ms,scénarios14,817/14,751ms. Les [flammes avant](before.svg) et [après](after.svg) proviennent de500 érosions257²,rayon1 :521/463 échantillons,pondérés par leur période CPU-clock,aucune pile inconnue,32512500 spans conservés dans les deux runs. Les boucles du kernel dominent encore ces piles ;un seul run observé ne prouve pas un gain CPU. |

![Masques natifs avant/après](erosion.png)

Turquoise=walkable,gris=retiré ;mêmes axes et rayons demandés. Le contrôle rayon1
garde285 spans avant/après ;le rayon128 incorrectement admis garde357 avant,zéro après.
Le visuel provient exclusivement des sorties natives et a été inspecté.

## Limites et suite

Les conversions publiques float→int et les produits de préparation Ground restent
à borner,notamment pour les valeurs finies extrêmes ;le test privé `INT_MAX` ne
qualifie pas toutes ces conversions publiques. Les helpers de marquage/offset et le
pipeline de heightfield layers sans consommateur sont à retirer après découverte ;
la partition publique `layers`,active et testée,est distincte et doit être conservée.
Les neuf grands refus locaux Ground,la revue transversale et le scan global restent ouverts.
Aucun nouveau défaut/budget n’a été relevé,aucun contrôle de collision/qualité affaibli.

Les erreurs de préparation sont conservées :réglage de saut de fixture initialement
incohérent,verrou Windows lors d’une tentative de relien pendant un rejeu,cache Gradle
non accessible sans son droit d’écriture habituel et ancien Matplotlib sans position
de légende `outside`. Le rendu final utilise une position compatible,sans installer
ni modifier les dépendances. Le premier relevé de benchmark est conservé mais écarté
de la qualification chronométrée,car l’analyse JSON des captures chevauchait son début ;
le relevé final isolé reprend exactement archives,workloads et seuils. Les sorties
rouges et les diagnostics hérités ne sont pas reclassés en passages.

[Qualification](qualification.json),[preuves et commandes](evidence.zip),
[vérificateur](verify.py). Exécuter `python verify.py --check-source` dans ce dossier
pour vérifier les empreintes,faits retenus et sources du lot. Les archives SDK privées
restent des entrées figées sous `build/ground-erosion-width-20261024/reference`,
reconstructibles depuis la référence Git ;aucune dépendance du runtime aux outils de preuve.
