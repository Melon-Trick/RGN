# PLAN-001 — oracles à trois/quatre routes et partitions rejetées

Le garde **`rgn.cbs-optimality-wide` est intégré** à CMake et aux scopes
`cbs-bounds` / `cbs-scale`. Il réutilise le fixture physique et l’oracle
exhaustif existants, avec trois et quatre routes ; aucun algorithme natif
modifié. Deux partitions équilibrées restent isolées et sont rejetées.
Source de départ `3f45dca3`, Linux x86_64, Clang 22 Release, CPU.

## Cinq catégories conservées

1. **Oracle physique retenu** : 512 catalogues, 256 par largeur, comparés
   aux 3 375/8 000 affectations possibles par catalogue. Chaque largeur
   donne 240 catalogues faisables au coût optimal exact et 16 `noPath`.
   Départs, attentes, routes, holds et contacts continus gardent leur kernel
   partagé. L’extension n’établit pas l’optimalité parmi tous les chemins.
2. **Substitutions de partition** : chacune passe 3 584 cas / 7 168 plans
   du contrat commun (masques disjoints et exhaustifs, minimum courant,
   cardinalités équilibrées, identités 0/31/63), puis les 256 catalogues
   à quatre routes face au même optimum indépendant. Algorithmes en fichiers
   propres, sélection à la composition, moteur partagé, sondages chargés.
3. **Anciens contrats et Studio** : 11/11 dans `cbs-bounds`, incluant les
   dix contrats conservés et le nouveau garde. Huit replays originaux des
   essais : quatre arrivées complètes au coût exact `57.51666966639459`,
   quatre refus au million ; audits corporels conformes. Les partitions
   atteignent plus d’états à 24, mais restent refusées et augmentent le
   travail sur les 12 : aucune intégration.
4. **Diagnostic de hash exact** : quatre replays supplémentaires conservent
   toutes les métriques non temporelles des originaux. 2 891 clés relatives
   observées, 5 782 hashes recalculés et vérifiés contre les helpers C++.
   Aucune collision du hash complet sur ces clés ; mélanger chaque champ
   ne justifie pas un changement. Compteurs/sets isolés, aucun verdict de
   mémoire ou de temps issu de ce diagnostic.
5. **Outillage/conventions** : `tools` conforme, 142 exécutés / trois ignorés
   Windows ; Java/RGN/IDE/diff et format du nouveau test conformes. Image
   inspectée, CRC/contenus/tailles/hashes relus. Refus strict initial de la
   partition (compteur inutile retiré) et tentative antérieure au build
   conservés ; reçu final de compilation/lien séparés retenu.

| Essai | 12 aller : contrôles / états | 12 retour : contrôles / états | 24 aller : états au quota | 24 retour : états au quota |
| --- | ---: | ---: | ---: | ---: |
| Livré | 740 652 / 907 | 184 081 / 54 | 333 | 183 |
| Moitiés équilibrées | 850 649 / 1 214 | 217 311 / 65 | 414 | 335 |
| Routes alternées | 887 420 / 1 203 | 190 855 / 55 | 457 | 340 |

![Partitions : contrôles et arrivées natifs](comparison.png)

Bleu : arrivée complète ; rouge : refus au quota. Même entrée et même échelle.
Les états supplémentaires ne démontrent ni progrès physique ni vitesse.
Les contre-exemples suffisent à rejeter ces essais ; pas de nouveau rejeu
global/Recast/Java pour leur intégration. Les anciens résultats gardent leur
date et leur périmètre ; le catalogue CTest contient désormais 401 tests,
mais ce lot n’en rejoue que les 11 explicitement sélectionnés.

## Hash des clés relatives effectivement utilisées

| Original | Clés | Hashes complets distincts | Emplacements occupés livrés / mélange par champ | Collisions d’emplacements livrées / mélange par champ |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 616 | 616 | 578 / 570 | 38 / 46 |
| 12 retour | 326 | 326 | 316 / 317 | 10 / 9 |
| 24 aller | 936 | 936 | 847 / 823 | 89 / 113 |
| 24 retour | 1 013 | 1 013 | 899 / 884 | 114 / 129 |

Ces distributions portent sur les clés observées et 4 096 emplacements,
sans ordre de réutilisation ; elles ne prédisent pas le nombre d’évictions
d’un autre hash. Aucun hash choisi selon l’identité d’une scène ou ses valeurs.
L’absence de collision complète dans cet échantillon n’est pas une garantie
universelle. Les [essais de cache précédents](../cbs-cache-experiments-20261003/README.md)
conservent les évictions mesurées et le coût des sondages associatifs.

Suite : comparer une relaxation fractionnaire des coûts de paires derrière
un contrat partagé, avec borne admissible, scratch PMR, annulation et quotas.
Conserver le plancher historique, les oracles finis et les refus à 24.
Le matching glouton précédent reste rejeté ; aucune hausse de quota ou
qualification globale de l’architecture annoncée.

`evidence.zip` : **181 entrées**, **10 262 075 octets**,
SHA-256 `806cb211266aaa9bb012167a0d4799b09cd9170d3378cfd3ae1bd0ed8869df5b`.
