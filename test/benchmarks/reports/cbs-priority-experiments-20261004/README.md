# Égalités de priorité CBS : diagnostic et essais rejetés

PLAN-001, 4 octobre 2026. Référence fonctionnelle `c66fa10c`, Linux x86_64,
Clang 22 Release, CPU. Les deux essais restent isolés : aucun code natif
supplémentaire intégré, mêmes moteur, bornes, objectifs, quotas et ressources.

Les travaux sur CBSH donnent un exemple où départager en profondeur les nœuds
de même priorité facilite l'arrivée à l'optimum. Cela justifie une expérience,
sans établir un avantage sur les trajectoires continues RGN.
[Li et al., IJCAI 2019, §5.3](https://www.ijcai.org/proceedings/2019/0063.pdf).
L'ordre « récent d'abord » testé ici utilise le numéro d'admission existant ;
il n'est pas une mesure exacte de la profondeur de l'arbre.

Cinq catégories conservées :

1. **Diagnostic natif exact.** Quatre originaux reproduisent tous leurs
   résultats, comptes, ressources et marges non temporels. Seul l'objet CBS
   isolé compte les comparaisons ; le binaire et la bibliothèque actifs restent
   inchangés. Les sondages diagnostiques ne sont pas une preuve de performance
   ou de budget d'une nouvelle politique. Le reçu initial nomme `701df4ac`
   avec le changement géométrique alors non commité ; les inputs et hashes
   de bibliothèque correspondent à la version validée intégrée par `c66fa10c`.
2. **Contrat d'ordre partagé.** Deux politiques dans leurs fichiers propres,
   derrière `CbsEqualBoundOrder` ; noyau `CbsNodePriority` commun. La borne
   finie immutable domine toujours l'ordre secondaire. Aucun probe, mutation,
   callback ou allocation de comparaison. Par politique : 40 clés,
   1 600 paires, 64 000 triples ; irréflexivité, asymétrie, transitivité,
   équivalence, domination de l'objectif et séquences triées vérifiées, avec
   numéro d'admission maximal. Ces propriétés finies complètent le contrat.
3. **Oracle physique partagé.** Chaque politique conserve 512 catalogues
   trois/quatre routes : 480 optima exacts, 32 `noPath`, 3 375/8 000 affectations
   par catalogue. L'oracle et le kernel continu restent ceux du dépôt.
4. **Replays Studio.** Huit essais, quatre arrivées à 12 avec coût exact,
   quatre refus à 24 au million de contrôles ; audits continus conservés.
   Aucun 24 résolu. Les sorties indiquent `physics=not_simulated` ; pas de
   certification des contacts d'un hôte physique ni de gain temporel annoncé.
5. **Qualité et preuve.** Compilations strictes, gardes identité RGN/imports
   Java/racines IDE/diff, sources et commandes conservées. Graphique généré
   par `tools/visualization` depuis les JSON natifs puis inspecté. Archive
   relue entrée par entrée, CRC et SHA-256 vérifiés. Aucun seuil relâché.

| Original | Comparaisons | Borne égale | Borne et coût égaux | Ambiguïté différente sur égalité exacte | Nœuds retirés |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 7 957 | 1 213 | 215 | 11 | 548 |
| 12 retour | 236 | 103 | 0 | 0 | 31 |
| 24 aller | 2 281 | 178 | 36 | 27 | 220 |
| 24 retour | 1 110 | 32 | 0 | 0 | 131 |

Tous les nœuds retirés des deux originaux à 24 gardent une ambiguïté de routes.
Ces compteurs concernent les comparaisons effectuées, pas la taille exhaustive
d'une classe d'égalité ni une preuve d'impossibilité.

| Politique | 12 aller : contrôles/états | 12 retour | 24 aller | 24 retour |
| --- | ---: | ---: | ---: | ---: |
| Livrée | 739 510 / 907 | 183 261 / 54 | 1 000 000 / 333 | 1 000 000 / 186 |
| Coût puis récent | 739 511 / 907 | 183 261 / 54 | 1 000 000 / 333 | 1 000 000 / 186 |
| Récent à borne égale | 739 559 / 907 | 183 261 / 54 | 1 000 000 / 333 | 1 000 000 / 186 |

![Comparaisons à quotas conservés](comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota ; échelle commune de contrôles
natifs. Les deux variantes sont rejetées : surcoût à 12 et aucun 24 résolu.
La seconde politique supprime la préférence secondaire du plus grand coût ;
la première la conserve, puis inverse uniquement le numéro d'admission.

`evidence.zip` : 112 entrées, 1 666 320 octets,
SHA-256 `33b473b80bcb304ef3ba8b734988cdbf91d4a8bc59108c8feb0d7beb485f62b7`.
`manifest.json` décrit chaque entrée. Aucun rejeu des scopes natifs/Java inchangés
n'est réannoncé comme une nouvelle qualification globale.

Prochaine action : mesurer les baisses de bornes entre parent/enfant et face
à la racine avant d'étudier un plancher admissible hérité. PLAN-001 et ARCH-001
restent ouverts ; les huit refus à 24 de la campagne variée précédente persistent.
