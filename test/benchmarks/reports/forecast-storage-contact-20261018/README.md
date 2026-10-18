# Prévisions : stockage, mesures et tangences

Diagnostic du 18 octobre 2026 sur la production `6e0473ff`. Aucune optimisation
de production n'est intégrée par ce lot. La correction des
[détours Ground](../ground-policy-detours-20261018/README.md) reste qualifiée dans
son périmètre ; les refus de recherche/préparation à seize et 64 restent ouverts.

## Échantillonnage : deux prototypes privés

Le sampler normalise la dérivée puis recalcule sa norme pour la courbure.
Le premier prototype réutilise la norme originale, avec le même repli de tangente.
Le second capture aussi le segment immuable par valeur. Ils ne changent ni le
contrat de courbe, ni le nombre de prévisions, ni un budget utilisateur.
L'accès reste O(log S) pour S échantillons d'arc, avec calcul différentiel O(1)
et stockage auxiliaire O(1). Il s'agit de constantes, pas d'un nouveau solveur.

Les deux prototypes et la référence donnent la même empreinte pour
131 472 observations de 144 courbes : trois échelles, trois facteurs de tangente,
quatre modes, deux sens et deux translations. Les observations comprennent tous
les champs du sample, les paramètres de span et les entrées non finies.
Ce contrôle détecte les différences ; il ne prouve pas une équivalence universelle.

Huit triplets référence/candidat/contrôle suivent le framework de régression,
sans compilation ou profilage simultané. Les métriques fonctionnelles émises
restent identiques. Le premier prototype donne les médianes suivantes :

| Charge | Référence | Prototype | Écart mesuré |
| --- | ---: | ---: | ---: |
| Échantillonnage isolé | 31,003 ms | 30,503 ms | −1,61 % |
| Catalogue grille 8, originale | 363,275 ms | 361,636 ms | −0,45 % |
| Catalogue grille 8, transformée | 362,863 ms | 362,455 ms | −0,11 % |
| Catalogue périmètre 16 | 743,497 ms | 730,794 ms | −1,71 % |
| Préparation grille 64, toujours refusée | 870,916 ms | 863,380 ms | −0,87 % |

Le second prototype gagne 3,05 % sur sa microcharge (31,933 → 30,959 ms),
sans qualification de gain sur les replays complets. Ces petits écarts ne
justifient pas encore une intégration ni un gain CPU global annoncé. Les
adaptateurs mesurent `catalog_ms`, émettent une empreinte des faits hors CPU et
suppriment leurs JSON temporaires ; ils ne constituent pas une nouvelle campagne
d'audit physique. Les refus à 64 ne sont pas résolus par ces changements.

## Potentiel de stockage exact, avant toute intégration

Un scan rationnel des neuf horaires admis Linux conserve le premier point et
les deux derniers, donc l'arrivée et son maintien terminal. Il ne supprime un
point intérieur que si les trois coordonnées sont exactement affines dans le
temps, sans tolérance. Les réductions mathématiques observées sont :

| Placement / population | Originale | Rotation/translation | Ordre inversé |
| --- | ---: | ---: | ---: |
| Périmètre 16 | 12 561 → 7 975 | 12 561 → 7 418 | 12 561 → 8 109 |
| Périmètre 8 | 6 275 → 2 584 | 6 275 → 3 026 | 6 276 → 2 948 |
| Grille 8 | 6 282 → 3 615 | 6 279 → 2 522 | 6 282 → 3 615 |

Cela représente 35 à 60 % de points supprimables dans ce corpus. Le scan est
O(N) tests rationnels pour N points, hors coût des entiers de Python ; il retient
O(N) données de diagnostic. **Ce n'est pas une validation de compaction native** :
la trajectoire mathématique peut rester identique tandis qu'un prédicat flottant
change de verdict. Le quota de 65 536 points et la limite physique de pas restent
inchangés ; aucune génération tronquée ou allocation supplémentaire n'est admise.

## Défaut de contact reproduit

Le test natif diagnostique utilise le véritable `firstConflict` sur une ligne
en deux segments ou en un seul, avec un obstacle immobile exactement tangent.
Les 120 000 cas combinent quatre étendues, trois rayons et 10 000 abscisses
binary32 par combinaison, dans une fenêtre temporelle commune. La géométrie
mathématique impose le contact dans tous ces cas.

| Observation avant correction | Cas |
| --- | ---: |
| Contact détecté seulement avec deux segments | 6 213 |
| Contact détecté seulement avec un segment | 5 798 |
| Contact manqué par les deux découpages | 11 108 |

La variante brute manque donc 16 906 contacts de ce corpus et la variante
fusionnée 17 321. Ces nombres concernent les tangences diagnostiques, pas les
cohortes physiques précédemment qualifiées. Cela ne démontre pas la cause des
refus actuels à 64 : cela interdit de qualifier une simplification de stockage
sans corriger ce prédicat. Les coordonnées hexadécimales
des témoins sont conservées ; par exemple étendue 7, rayon `1e-8F`, abscisse
`0x1.5fa9a6p+1F`. Aucun epsilon ajouté ne constitue une correction acceptable.

Une régression est préparée dans `reservation_batch_tests.cpp` via l'API publique :
tangence, intérieur et dégagement d'un ULP, deux découpages, deux axes, deux sens,
deux translations temporelles et spatiales, rayons et étendues variés.
`development.py` compile le test, puis le contrat `reservation-batch` échoue
avant correction. La première recette avec un nom CTest doublement préfixé est
conservée comme erreur de sélection ; la preuve rouge sémantique est distincte.
La fixture en cours n'est pas intégrée seule à `main`.

Le contact spatial de la table est fermé (`distance <= rayon`), tandis que
`StationarySpherePair` autorise la tangence (`distance >= rayon`). Ces contrats
doivent rester distincts ; leur prédicat numérique peut être partagé. Les hints
de corde restent des propositions, sans autorité de certifier une séparation.

## Correction à poursuivre et limites

Le principe retenu est un filtre flottant certifié et un calcul exact pour les
cas ambigus, sans nouvelle tolérance. Les
[travaux de Shewchuk](https://www.cs.cmu.edu/~quake/robust.html) fondent cette
approche générale ; les [prédicats indirects](https://arxiv.org/abs/2105.09772)
expliquent pourquoi garder les éléments primitifs plutôt que leurs constructions
arrondies. L'adaptation à nos segments temporels reste à implémenter et vérifier ;
aucun code de ces bibliothèques n'est intégré ici.

Le futur contrat doit partir des points/temps primitifs : corriger seulement
la distance des positions déjà interpolées ne suffit pas pour garantir
l'invariance de découpage. Il doit préserver les conventions au contact,
les contrôles coopératifs, les refus, les coûts et les bornes mémoire ; ne pas
remplacer la précision par un rayon minimal imposé. Ensuite seulement, mesurer
une représentation de prévisions plus compacte et traiter les refus de quota.

Les scripts, sources privées, mesures, scans et preuve rouge sont conservés dans
`validation.tar.xz`, avec manifeste vérifié. Les binaires de diagnostic restent
locaux, hors archive. Aucune correction de production, nouvelle qualification
globale, clôture PLAN-001/REG-002/ARCH-001 ou arrivée à 64 n'est revendiquée.
