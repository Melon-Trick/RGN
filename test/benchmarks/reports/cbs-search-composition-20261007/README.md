# Composition de la recherche CBS et admission partagée

ARCH-001 / PLAN-001, **7 octobre 2026**, référence `a938bc2e`. Clang22 Linux
x86_64 Release, GCC Linux/Windows13, ASan/UBSan. Huit fichiers intégrés ; aucun
mode borné public activé et aucun ABI modifié.

## Contrat et responsabilités

`CbsSearchOpenFactory` lie une famille aux types Node/Greater du moteur commun.
La valeur de construction possède sa configuration, puis retourne l'Open par
élision garantie. Les factories sont empruntées synchroniquement ; leur état
n'est pas emprunté par le propriétaire query-local non copiable/non mobile.
Le port Open garantit l'ownership et les opérations, tandis que la famille
garantit son ordre et son objectif. Une substitution de queue ne prouve pas
seule l'optimalité. `CbsBinaryHeapOpenFactory` conserve le heap exact historique.
Le comparateur exact est dans son propre fichier, sans branche de mode.

`prepareCbsSearchRoot` construit les options, le coût et l'état du domaine puis
admet sa borne avant admission canonique. `admitCbsSearchChild` valide la borne,
hérite le plancher, déduplique et transfère une seule fois le payload. Le moteur
commun conserve work, budgets, conflits, partitions, rétention et publication.
Domaines relatif et général restent substituables et séparés de ces phases.

## Cinq catégories vérifiées

1. **Substitution et optimum** :deux factories exactes, deux sélecteurs,
   256 recherches/32768 combinaisons indépendantes,128 graphes par factory.
   La seconde inverse seulement les ties. Aucun oracle ne dépend du moteur.
   Les historiques56 cas/60 matrices, six recherches héritées et6305 sous-ensembles/
   56745 estimations restent vérifiés.
2. **Ownership et plateformes** :l'état unique de la factory est détruit dans
   le premier callback après binding ; le résultat, l'admission racine, le travail
   et l'absence de fuite restent exacts. Mauvaise factory refusée au compile,
   bornes absentes/nonfinies et cancellation conservées. Clang/GCC/ASan/UBSan
   et GCC Windows passent, NDEBUG actif. La fixture intégrée est fraîchement
   compilée sur les quatre configurations après sa séparation.
3. **Architecture ciblée** :moteur22→11, racine4, enfant2 ; seuil17 inchangé.
   La revue intégrée a révélé la fixture historique `conflictSelection`68,
   désormais séparée en entrée/oracle indépendant, callbacks et vérification.
   Deux unités réelles strictes revues avec tous les headers modifiés.
   Les refus de compilation initiaux, quatre imports directs et l'inventaire
   refusé68 sont conservés ; aucun diagnostic de production supprimé.
4. **Consommateurs réels** :CBS11, Recast18, coordination35 et Gradle
   check/nativeTest/publication passent sur les sources intégrées.21 anciens
   consommateurs C++/C et cinq Studio transférés par identité SHA de bibliothèque
   et headless ; routes, coûts, travail et PMR strictement identiques.
   Studio Windows réel, CTest domaine et launcher3 passent. Captures défaut/import
   inspectées ; la dernière réparation concerne seulement les fixtures.
5. **Gardes historiques** :19/20 exécutables de benchmark byte identiques.
   Moteur absolu et huit rondes appariées avec contrôles stables passent ; huit
   catalogues2/16/64/128 aller/retour,41 métriques et timings natif/processus
   passent avec leurs seuils originaux. Aucun gain CPU revendiqué.

![Mesures natives identiques](resources.png)

Vert :baisse/égalité ; rouge :hausse. Échelle commune par panneau. Les écarts
de ce lot sont nuls. Deux12 arrivent ; trois24 restent au million de contrôles.

![Studio ouvert](studio-default.png)

![Scène importée](studio-import.png)

## Limites et suite

Les anciens propriétaires MAPF path29/conflicts21/run67, constrainedPairBounds22
et retainedCapacityOwnership23 restent sous ARCH-001/PLAN-001. L'inventaire
historique et sa portée sont retenus ; deux unités ciblées ne certifient pas
l'architecture globale. Onze tickets et huit grands refus24 exacts restent ouverts.

Prochaine unité :famille bornée explicitement sélectionnée avec facteur et garantie,
catalogue central et moteur partagé ; préserver heap exact, préfixes C ABI,
constructeurs Java et anciens documents Studio. Les trois minimums exacts
refusés par le focal privé interdisent toute substitution implicite. Les corps
et dynamiques hors sphères, Ground/GPU/streaming restent à qualifier.

Aucun dossier propriétaire vidé. Archive sources/commandes/configurations/refus
vérifiée CRC/SHA Linux-Windows ; nombres d'entrées et périmètre source dans
summary.json. Une campagne finie ne démontre pas toutes les situations.
