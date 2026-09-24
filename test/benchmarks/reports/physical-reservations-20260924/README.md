# Horaires physiques et exécution réservée — PLAN-001

23–24 septembre 2026, Windows ARM64, Release LLVM/MinGW 20260826.
Base du lot : `fe723805`. Les empreintes des sources modifiées et des binaires
mesurés sont conservées dans `provenance.json` et `benchmarks.json`.

## Périmètre

Le contrôleur installé produit maintenant une prévision à pas fixe jusqu’au
repos complet, sans modifier son curseur réel. Engine, C ABI 1.80 et Java
exposent cette prévision et ses limites chaînées. Engine et Studio utilisent le
même exécuteur pour les attentes, le mouvement et le freinage réservés.

Studio conserve l’accélération native, les occupations des corps arrêtés et les
horaires de chaque trajet dans la chronologie. Contrôles, persistance, rapports
et rendu sont communs aux exécutions GUI/headless. Un refus d’allocation produit
un rapport inspectable avant tout déplacement.

## Résultats

| Vérification | Résultat |
| --- | --- |
| Contrats natifs, fonctionnalités activées | 177/178 dans la campagne interrompue ; le contrat restant passe lors du diagnostic isolé décrit ci-dessous |
| Configuration native minimale | 130/130 |
| Contrats et comparaisons de benchmark séparés | 21/21 par version ; 21/21 comparatifs temporels acceptés, contrôles référence inclus |
| Croisement Studio, deux directions | 424 pas par direction, deux arrivées au repos, séparation corporelle minimale 1,10929 m |
| Studio, Recast `dungeon`, terrain initial/édité et deux directions | 26/32 arrivées ; six refus de route conservés, aucun échec pendant l’exécution des 26 horaires admis |
| Exécution native Volume | 152 pas ; vitesse, accélération et jerk identiques au contrôleur de référence jusqu’au repos |
| Java FFM | Suite réelle sur la DLL locale acceptée, dont prévision puis exécution de l’horaire |
| Gradle | `build verifyPublication` acceptés ; le test FFM est exécuté séparément |
| Parité | 453 entrées C, 41 configurations ; trois tests du garde de parité acceptés |
| clang-tidy | 19 unités C++ modifiées acceptées ; retouches finales du panneau/test vérifiées séparément |
| Duplication | Aucun corps substantiel strictement identique en production dans l’audit AST ; quatre clones historiques d’imports Java maintiennent le refus jscpd strict |

L’audit AST est partiel : 155 fichiers signalent des erreurs de parsing, dont
deux nouveaux headers pourtant compilés. Il ne prouve pas l’absence universelle
de duplication ou de code mort. Les lints historiques ouverts restent suivis.

### Interruption de la campagne

La première campagne conservée dans l’archive a révélé deux entrées manquantes
des manifestes ABI/initialiseurs numériques. Elles ont été ajoutées, sans
modifier de seuil de navigation ou de performance.

La seconde conserve 177 contrats acceptés et un timeout `undulating-links`.
L’horloge observée a changé de date pendant cette exécution ; le lanceur a
rapporté un délai négatif de `-2141.9529999999795` secondes. Un diagnostic isolé,
une seule fois par version, passe : référence **162,80 s**, candidat **301,20 s**.
Le timeout n’est pas effacé et la campagne globale n’est pas déclarée acceptée.
Ces durées de contrat ne sont pas une comparaison contrôlée de performance.

Les 21 étapes de benchmark non atteintes sont exécutées séparément, une seule
fois, par les modules du framework existant, avec le profil `native-common`,
huit paires alternées, contrôles référence, workloads et seuils inchangés.
Tous passent. Leurs résultats sont conservés dans `benchmarks.json` ; ils ne remplacent pas
le verdict de la campagne interrompue.

## Preuves

- `validation.zip` : logs, JUnit, mesures natives CSV, rapports Studio compacts,
  scripts de collecte et refus intermédiaires.
- `corpus.json` : résultats et traces des 32 variantes externes.
- `crossing.png` : horaires alloués, mouvements exécutés et vitesses observées.
- `braking.png` : commandes natives jusqu’au repos.
- `studio.png` : capture réelle D3D11 après retour à l’image 100 de la chronologie.

Les images ont été inspectées. Les dumps raster inutiles sont désactivés dans
la fixture de croisement ; la géométrie et les contrôles de collision restent
ceux de la scène importée. Le corpus historique garde ses propres paramètres.

## Limites restantes

L’exécuteur couvre une portée continue cinématique. Les actions, modèles
dynamiques externes, `noLocomotion` réservé et la récupération coordonnée restent
à raccorder. Les délais de départ Studio utilisent l’allocation prioritaire,
pas CBS. LPA*/D* Lite, flow fields et formations/CBS physiques restent des
services à intégrer ; aucun backend GPU n’est livré par ce lot. PLAN-001 reste
ouvert, avec ses actions dans `remaining.md`.
