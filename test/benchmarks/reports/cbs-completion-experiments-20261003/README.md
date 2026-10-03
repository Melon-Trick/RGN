# PLAN-001 — parcours et complétions rejetés

Cinq essais isolés sur **8a8e49ee**, Linux x86_64, Clang 22 Release, CPU.
Aucun nouvel algorithme livré : tous ajoutent du travail, restent sans effet
ou font régresser un original. Scènes, objectif et plafonds restent inchangés.
Les sources, bibliothèque et runner qualifiés sont vérifiés inchangés.

## Quatre catégories conservées

1. **Géométrie historique** : chaque kernel candidat passe 3 474 comparaisons
   de premier contact contre le quadratic exhaustif original, avec échelles,
   trajectoires, ordre, délais, buts tenus et contacts limites ; rejet diagonal
   conservé en une unité. Les autres contrats de témoin/cache sont conservés.
2. **Contraintes et ressources finies** : complétion minimale sur 384 domaines /
   98 304 affectations, 352 faisables, 325 complétions certifiées dont 160 avec
   minimum temporel fixe conservé. Moteur CSP pondéré séparé de l’adaptateur CBS :
   2 496 domaines / 202 176 affectations, 1 731 faisables ; refus et libération
   vérifiés à chacun des 156 contrôles et 13 admissions d’états observés.
   Ces oracles finis ne qualifient pas toutes les situations physiques.
3. **Vingt originaux Studio / isolation** : quatre cas par essai, neuf arrivées
   complètes au coût exact `57.51666966639459`, onze refus au million, zéro
   arrivée. Audits corporels continus conformes, hashes live et inputs relus.
   Le nouveau refus à 12 de la complétion pondérée interdit son intégration.
4. **Outillage et conventions** : `tools` final conforme, 142 exécutés / trois
   ignorés pour Windows ; figure de deux et trois lignes corrigée et inspectée,
   gardes Java/RGN/IDE/diff conformes. Le premier refus du fixture de complétion
   est conservé : son conteneur est raccordé au contrat PMR de nœud CBS.

| Essai | 12 aller : contrôles / états | 12 retour : contrôles / états | 24 aller : états au quota | 24 retour : états au quota |
| --- | ---: | ---: | ---: | ---: |
| Livré | 740 652 / 907 | 184 081 / 54 | 333 | 183 |
| Balayage temporel exact | 994 791 / 907 | 269 688 / 54 | 50 | 17 |
| Index guidé par durée | 752 780 / 907 | 190 079 / 54 | 322 | 182 |
| Complétion au minimum individuel, racine | 740 761 / 908 | 184 194 / 55 | 334 | 184 |
| Complétion au minimum, nœuds à borne égale | 740 652 / 907 | 184 081 / 54 | 333 | 183 |
| Complétion sous la borne admissible CBS | **Refus** : 1 000 000 / 4 042 | 491 182 / 13 | 26 | 40 |

Le balayage conserve le premier contact mais parcourt davantage de segments
que les rejets hiérarchiques sur ces scènes. Changer le critère de découpe du
même index n’améliore pas leur travail. Le minimum individuel ne suffit pas :
les alternatives utiles coûtent plus cher ; le helper de nœud n’est pas appelé
quand sa borne dépasse ce minimum. Élargir au coût de la borne réduit un arbre,
mais ses sondes et son CSP consomment davantage de contrôles sur les originaux.
Les états internes de complétion sont admis sous le même plafond que CBS ;
aucune charge n’est effacée au retour vers le moteur commun.

![Parcours géométriques : contrôles et arrivées](geometry.png)

![Complétions : contrôles et arrivées](completion.png)

Bleu : arrivée complète ; rouge : refus au quota. Livré/essai partagent entrée
et échelle ; valeurs issues des reports natifs. Les comptes ne mesurent pas
le temps CPU. Aucun seuil relâché ni gain temporel annoncé ; pas de campagne
élargie répétée après les contre-exemples qui suffisent à rejeter l’intégration.

La complétion s’inspire du [bypassing CBS](https://tzin.bgu.ac.il/~felner/2015/CBSnosplit.pdf)
et du [filtrage de contraintes](https://www.cs.cmu.edu/~07280/notes/csp/index.html).
L’adaptation exige certificats continus, routes/délais finis et budgets RGN ;
les performances de ces références ne sont pas nos résultats.

Suite : comparer les partitions de routes par conflit, puis mesurer la
réutilisation/éviction des caches avant un autre changement de stratégie.
Les originaux à 24 et leurs variantes restent ouverts, sans preuve d’impossibilité.

`evidence.zip` : **212 entrées**, **13 563 751 octets**,
SHA-256 `d9ca25f656d5710f00dfc2fdff44d67f3004833aea6212dd802d38599e70ed0c`.
CRC, tailles, hashes et contenus relus ; sources et producteurs retenus.
