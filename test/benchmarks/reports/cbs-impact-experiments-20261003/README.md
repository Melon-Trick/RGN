# PLAN-001 — trois politiques d’impact rejetées

Les trois essais sont compilés dans des copies isolées sur **c402652a**,
Linux x86_64, Clang 22 Release/libstdc++ 13, CPU. Aucun algorithme expérimental
n’est intégré. Objectif d’arrivée physique, scènes et quotas restent inchangés.
La bibliothèque, les sources et le runner qualifiés sont vérifiés inchangés.

## Quatre catégories conservées

1. **Contrats finis indépendants** : matching disjoint admissible sur 729
   domaines pondérés / 59 049 affectations, 28 347 faisables ; contre-exemple
   où la borne passe de 3 à 6, refus NaN/infeasible et libération à chacun des
   16 points d’annulation observés. Les deux sélecteurs passent chacun les
   mêmes 64 graphes / 16 384 départs exhaustifs : 56 optima exacts, huit
   domaines épuisés. Cela ne prouve pas tout optimum physique.
2. **Douze replays originaux Studio** : quatre catalogues par stratégie,
   audits corporels continus conformes. Cinq arrivées complètes conservent
   exactement le coût `57.51666966639459` ; sept refus explicites restent
   au million de contrôles, zéro arrivée. Le nouveau refus à 12 interdit
   l’intégration du sélecteur global malgré son meilleur retour.
3. **Isolation/provenance** : flags, commandes, sources d’origine/overlays,
   objets et exécutables conservés ; inputs natifs identiques entre dépôt
   et WSL, hashes live bibliothèque/runner inchangés. Les caches, bandes,
   kernel de coût par paire et moteur restent partagés. Le matching garde
   les anciennes bornes comme plancher ; les sélecteurs utilisent un port
   de nœud emprunté et une relaxation couvrant toutes ses routes admises.
4. **Outillage/conventions** : scope `tools` final conforme, 142 exécutés
   et trois ignorés pour Windows ; renderer partagé, figure inspectée,
   gardes imports Java/RGN/IDE/diff conformes. Les premiers refus de fixtures
   sont conservés : nombre d’annulations initialement supposé, puis mesuré ;
   raccordement du départ à son overload de route imposée.

| Politique | 12 aller : contrôles / états | 12 retour : contrôles / états | 24 aller : états au quota | 24 retour : états au quota |
| --- | ---: | ---: | ---: | ---: |
| Livrée | 740 652 / 907 | 184 081 / 54 | 333 | 183 |
| Matching disjoint ordonné par impact | 800 771 / 673 | 218 206 / 51 | 111 | 79 |
| Impact maximal, égalité par degré | **Refus** : 1 000 000 / 1 808 | 171 768 / 51 | 272 | 129 |
| Premier impact positif, sinon ordre initial | 774 796 / 907 | 185 618 / 54 | 323 | 182 |

Le matching réduit les états mais ajoute sondes et tri à chaque borne.
Le sélecteur global sonde toutes les paires et change l’ordre des égalités ;
le premier impact réduit ces sondes sans résoudre les refus. Aucun cas à 24
ne progresse. Ces comptes sont du travail facturé, pas une mesure de temps
CPU. Aucun gain temporel, seuil assoupli ni qualification globale annoncé.
Les variantes élargies/Recast ne sont pas relancées pour des essais déjà
rejetés par leurs originaux ; les anciens rapports restent conservés.

![Contrôles natifs et arrivées des essais](policy-work.png)

Bleu : arrivée complète vérifiée ; rouge : refus au quota. Chaque cellule
compare livré/essai sur la même entrée ; échelle commune, valeurs mesurées.
La priorité/matching d’impact suivent les [pistes CCBS publiées](https://arxiv.org/abs/2101.09723),
sans importer leurs hypothèses de mouvement dans les catalogues physiques RGN.

Prochaine action : comparer un balayage temporel exact des segments au
parcours des indices, sous le même contrat de premier contact ; partager
cache et quadratic continu, vérifier waits/holds, transformations, directions
et budgets avant toute intégration. PLAN-001 et ARCH-001 restent ouverts.

`evidence.zip` : **139 entrées**, **8 255 645 octets**,
SHA-256 `468cacffcefa8fc0b9acdae880fba9618a56a3adc253261fe0d0515819a12201`.
CRC, tailles, hashes et contenus relus ; producteurs et diagnostics inclus.
