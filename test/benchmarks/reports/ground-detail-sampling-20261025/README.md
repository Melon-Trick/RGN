# Ground — comptage des échantillons d'arête

Une construction publique avec `cellSize=cellHeight=agentHeight=1e20`, géométrie
finie et échantillonnage activé produisait une conversion `float → int` indéfinie
dans `buildPolyDetail` : le carré de la longueur débordait avant le calcul du
nombre d'intervalles. La sonde instrumentée reproduit ce défaut dans le SDK de
référence `984495b0` ; le même appel passe après correction.

Le propriétaire privé `rgnGroundBuildDetailGeometry::edgeSampleCount` conserve
le calcul binary32 ordinaire. Si sa plage s'annule ou déborde, il recalcule
longueur/quotient en binary64 depuis les différences finies. La capacité est
comparée **avant** le cast et son incrément. Le builder fournit ses deux
capacités existantes ; aucune distance, qualité, réserve, limite ou valeur
publique par défaut n'est ajoutée. L'ancien calcul et ses clamps après cast
sont retirés. ABI 1.139 et baseline numérique 164 inchangés.

Ce helper pur porte un contrat de valeur : refus sans sortie pour entrée
non finie, espacement ou capacité absents ; résultat positif dans la capacité
sinon. O(1) temps et mémoire auxiliaire, sans allocation, callback ni état
retenu ; coûts de bibliothèque mathématique et de la triangulation exclus.
Ce lot corrige la plage arithmétique et ne revendique aucun gain CPU.

## Composition conservée

L'intention reste celle de `GroundBuildSettings` et des bornes/géométries
capturées par le builder. Heightfield et maillage restent candidats privés.
Le résultat de préparation valide un **nombre représentable**, sans certifier
une triangulation exacte pour toutes les échelles. Les refus continuent à
traverser le build/publication provider et Engine existants ; aucune publication
partielle, nouvelle stratégie, autorité de mouvement ni événement par sommet.
Les ports C/Java utilisent le même noyau natif ; aucune copie de l'algorithme.

## Cinq catégories de preuves

1. **Régression numérique** : rouge instrumenté sur l'appel public avant,
   vert après ; 67 600 comparaisons ordinaires avec l'ancien calcul par OS,
   plus grands/petits exposants, deux signes, quotient débordant, frontière
   int32 et refus d'entrées invalides. Les capacités existantes restent conservées.
2. **Construction et transports** : 27 constructions C++ par OS, trois échelles,
   trois translations et trois partitions ; neuf nouvelles constructions et
   publications Engine Java par OS. L'ancienne fixture Java de sampling
   désactivé/activé et ses directions de routes est restaurée à l'identique et
   exécutée avec la nouvelle fixture distincte dans le graphe Gradle final.
   Les 36 CTest initiaux passent par OS ; leur premier graphe Java refuse une
   indentation, conservée dans les preuves. Après conformité, un contrôle natif
   propriétaire final et Gradle/FFM/publication passent par OS. L'initialisation
   explicite demandée par lint garde les archives SDK identiques octet par octet.
3. **Revue et mémoire** : trois unités/header passent Clang 22 avec les règles
   fatales. Les deux producteurs de détail et la fixture sont instrumentés
   ASan/UBSan/float-cast ; le reste du SDK ne l'est pas. Memcheck du SDK complet :
   6 377 allocations/libérations, aucune erreur ni mémoire vivante à la sortie.
4. **Anciens consommateurs** : 208 paires JSON Recast et 24 paires CSV,
   trois mondes édités et deux directions par OS ; tous les champs hors quatre
   durées et identités de source sous bijection sont comparés. Les 29 variantes
   streaming sérialisées restent identiques. Desktop Studio lié et six contrats
   de consommateurs Windows passent. Un seul objet de détail change sur 427
   dans chaque SDK ; tous les autres sont identiques à la référence complète.
5. **CPU** : les 21 contrats absolus et les comparatifs contrôlés passent,
   dont 18 entrées identiques. Huit triplets et un warmup, limites 10 %/5 ms
   inchangées. Série de 32 requêtes streaming : **175,3385 ms**, référence
   **178,285 ms**, contrôle **178,9925 ms** ; toutes les observations restent
   sous 320 ms. C'est une non-régression, sans attribution d'un gain au helper.

![Comptages natifs](edge-counts.png)

Le tableau vient de la capture C++ : `before` observe le calcul historique
sans exécuter ses casts indéfinis, `after` appelle le helper natif, `limit`
donne la capacité effective. Le diagnostic instrumenté public reste la preuve
du défaut initial ; le tableau n'est pas un rejeu de navigation à toutes ses échelles.

## Limites et conservation

La norme binary64 n'est pas une preuve d'arrondi exact de toute distance
géométrique ou de toute triangulation. Les autres conversions de détail
(`getHeight`, grille de sampling, rayon de recherche), les identités régionales
et les dettes globales restent à auditer. Aucun des neuf grands refus Ground
n'est clos ; aucune qualification universelle ou GUI/macOS n'est déduite.

L'archive conserve le rouge, les échecs de format/revue et les graphes
intermédiaires ; seuls les bindings finaux avec toutes les anciennes fixtures
restaurées font foi. Les copies intermédiaires ne sont pas présentées comme une
qualification globale. Sources, commandes, JUnit et captures sont archivés sans
SDK, exécutables ou objets. Chaque fichier a été relu et comparé par SHA-256
avant publication via le propriétaire d'archivage existant.

`verify.py` contrôle ces preuves, sans relancer les builds ; `--check-source`
ajoute la fraîcheur des sources courantes. [Manifeste](manifest.json) ·
[Preuves compactes](evidence.zip).

Les captures redondantes sont retirées après vérification : **278 458 626 octets
logiques Windows** et **147 533 364 octets Linux** sous `/tmp`. Chaque rapport
est comparé à son empreinte archivée ; seuls les clients compilés reconnus et
leurs dépendances reconstructibles sont supplémentaires. Les SDK et références
restent conservés. Le vérificateur passe après retrait des dossiers bruts.
Ces tailles ne sont pas une mesure d'allocation NTFS ni de contraction du VHD WSL.
[Reçu Windows](retirement-windows.json) · [Reçu Linux](retirement-linux.json).
