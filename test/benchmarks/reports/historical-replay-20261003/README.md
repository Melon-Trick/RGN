# REG-002 / PLAN-001 — rejeu des anciens lots

Le commit **b89937cf** est qualifié sur **Linux x86_64, Clang 22 Release** :
build complet, **400/400 CTest**, outillage et Java/publication locale réussis.
Les **396 tests du catalogue précédent sont conservés**, quatre sont ajoutés,
aucun n'est désactivé ou ignoré et leurs timeouts sont inchangés. Cette campagne
termine la vérification globale Linux restée ouverte après les reprises ciblées.
Les refus historiques ARM64 et les anomalies d'horloge restent conservés.

## Cinq catégories vérifiées

1. **379 contrats fonctionnels**, comprenant les corpus Recast, mondes édités,
   routes inverses, anciennes API C/C++, mémoire, publication, architecture et
   **87 tests portant le label Studio**. Les régressions scheduler, headless,
   post-traitement et saut Studio passent ; aucun ancien test n'a disparu.
2. **21 contrats de benchmark**, dans le même CTest complet. L'ordonnancement
   original conserve `RUN_SERIAL`, fixtures, ressources et délais. Ces passes
   vérifient les gardes intégrés ; elles ne constituent pas une comparaison
   temporelle contrôlée avant/après ni une revendication de gain.
3. **145 tests d'outillage recensés, 142 exécutés, trois ignorés**, ces derniers
   exigeant les contrats de lancement/partage Windows. Le garde décimal exact,
   les sélections et rapports de campagnes, les imports Java et les gardes de
   catalogue sont conservés.
4. **Java FFM, Spotless, Javadoc et publication locale** : un seul graphe Gradle
   `check nativeTest build verifyPublication`, compilation réutilisée et suite
   native exécutée. Aucun algorithme Java ajouté. Il s'agit du dépôt de
   vérification local, pas d'une publication distante Maven.
5. **Quatre entrées Studio archivées vérifiées**, dans les deux directions :
   les deux catalogues à 12 agents sont exactement les entrées du CTest complet,
   dont les résultats frais sont conservés ; les deux cas à 24 sont rejoués
   ensuite, isolément. L'oracle indépendant partagé vérifie corps sphériques,
   vitesses, accélérations, jerk et séparation continue. Budget d'origine :
   1 000 000 contrôles, 1 800 pas, timeout du helper 120 s, sans relâchement.

| Volume | Arrivées | Contrôles | États admis | Résultat natif |
| --- | ---: | ---: | ---: | --- |
| 12 aller | 12/12 | 740 652 | 907 | success |
| 12 retour | 12/12 | 184 081 | 54 | success |
| 24 aller | 0/24 | 1 000 000 | 333 | budgetExceeded |
| 24 retour | 0/24 | 1 000 000 | 183 | budgetExceeded |

Les refus à 24 **ne sont pas des réussites de navigation**. Aucun itinéraire
n'est sélectionné/publié ; l'audit des acteurs restés immobiles ne certifie pas
leur progression. La première assertion du producteur exigeait par erreur un
code de sortie de réussite pour ce refus. Le code 1 est celui de l'archive et
du contrat `report_main.cpp` ; son résultat natif initial est conservé sans
réexécution. Producteur initial, correction et receipt sont retenus.

![Trajectoires natives et refus conservés](catalog-replay.png)

Échelles communes ; lignes et marqueurs issus des positions natives observées.
Vert : arrivé ; orange : attente ; rouge : échec signalé ; gris : triangles de
la scène d'origine. Rond : départ ; étoile : dernier point observé. Écart corporel
continu minimal : **0,705 m** à 12 et **0,900 m** à 24 immobiles. Image inspectée.

## Écarts examinés et revue bornée

Face à l'[archive Windows ARM64](../cbs-occupancy-20261002/README.md), la
préparation Linux facture **1 152 octets supplémentaires pour 48 routes**, ou
**2 304 pour 96** ; l'aller à 12 compte sept contrôles de moins. Les autres
métriques catalogue, sélections, coûts et statuts sont identiques. Ces écarts
sont conservés exactement, sans tolérance ajoutée ni seuil modifié.

Pour isoler les deux dernières captures, l'objet CBS authentifié de **859b4569**
est substitué dans une copie de la bibliothèque courante, puis lié à un runner
distinct. Les quatre scènes donnent **exactement les mêmes métriques catalogue,
arrivées, statuts et séparation continue** que le candidat. Les empreintes de
l'objet, bibliothèque et runner du build qualifié restent identiques. Cette
comparaison isole les captures capacité/indices ; **ce n'est pas un build complet
de 859b4569**. La cause plateforme/source antérieure des écarts avec Windows
reste à établir sous REG-002 et PLAN-001 ; aucune portabilité générale démontrée.

Les anciens contrats CBS ont aussi été relus : calcul temporel pur et ordre des
charges ; leases locale/partagée vivantes jusqu'au contrôle final ; certificat
d'extrémités distinct de l'oracle mobile ; occupation sous concept et diagnostics
consommateurs ; scratch PMR possédé et points empruntés sous le verrou du snapshot.
Les moteurs communs restent partagés. Cette revue bornée et les tests ne ferment
pas ARCH-001 : paires/admission A11, audit global et autres frontières restent ouverts.

## Configuration et reproductibilité

```sh
JAVA_HOME=/usr/lib/jvm/java-25-openjdk-amd64 python3 tools/test/development.py \
  --scope full --publication --build build/Linux/clang-dev \
  --configuration Release --jobs 2 \
  --output /tmp/rgn-historical-replay-20261003
```

Build **477,28 s**, CTest **1 203,38 s**, Python **7,83 s**, Java **12,63 s** ;
total **1 703,62 s**. Studio Volume isolé : **133,675 s**, délai original 240 s.
Ces durées décrivent ce passage ; elles ne qualifient pas une performance générale.
Vulkan, laboratoire et profilage sont désactivés ; Ground, Studio, avoidance et
Jolt sont activés. Les autres configurations, GPU matériel et gain total restent ouverts.

La copie WSL porte encore le HEAD de validation c738208c : les **19 sources/outils
modifiés depuis ce HEAD** correspondent, en UTF-8 LF et SHA-256, au main b89937cf.
Rapport complet, catalogue actuel et précédent, JUnit, logs Python/Java,
CMakeCache, versions, delta des sources, scènes/rapports/audits Studio, objet et
runner isolés, commandes et producteurs sont retenus. L'historique Git fournit
le reste des sources ; la copie de validation n'est pas une branche à fusionner.

`evidence.zip` : **95 entrées**, **4 442 780 octets**, SHA-256
`8018dc7e7b8c76af2bce39ee581a286b8f27c788836bfd2c4755d3d2b4106a6e`.
CRC, contenu, tailles et hashes relus ; couverture exacte des 400 noms vérifiée.
Les anciens 137/140, référence 369/373, streaming 363,485 ms > 320 et timeout
Studio initial ne sont ni effacés ni transformés en passes par cette campagne.
