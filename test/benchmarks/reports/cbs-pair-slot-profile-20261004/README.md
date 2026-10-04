# CBS : pertes de certificats dans les slots

Diagnostic isolé du **4 octobre 2026**, PLAN-001 / ARCH-001, production
`3bf204436e24e6167d6b8ab2755a1da1e94e0600`. Observer les résultats des lectures déjà payées et les
écritures terminées révèle des requêtes dont un certificat complet a déjà été
publié puis perdu dans le stockage direct. Le minimum agrégé utilise l’adresse
de son premier scalaire ; des masques différents peuvent donc partager cette
adresse. Le relevé ne prouve pas que cette relation explique chaque miss.

## Trois catégories

1. **Contrat sur cache réel** : 32 cas / 64 ledgers, un slot payé, ordre et
   bits de routes hauts/bas, fini/noPath complet/partiel, perte et hit,
   complétude conservée dans l’ombre après écritures partielles, priming,
   écritures croisées, identité étrangère, annulation avant observation et
   reset. Entrées, valeurs, présence, complétudes et charges vérifiées. Le
   premier fixture à deux masques singleton est refusé par le contrat
   d’agrégat ; correction avec un côté ambigu, échec et source retenus.
2. **Studio exact** : dix scènes conservent tous les résultats non temporels,
   routes/coûts/arrivées/sécurité/contrôles/admissions/pics du lot
   [coûts séparés](../cbs-pair-bound-contracts-20261004/README.md). Les 12 arrivent,
   les huit 24 restent refusés au million ; aucune impossibilité certifiée.
3. **Intégrité/portée** : SHA sources main/WSL, bibliothèque et Studio vivants
   inchangés ; un seul objet instrumenté dans une copie isolée. L’ombre
   diagnostique est allouée hors PMR natif, vidée par preview et ne sert aucune
   valeur à la production. Aucune lecture/charge supplémentaire. Ce relevé
   ne qualifie ni CPU ni mémoire globale ; aucun nouveau rejeu Java/publication.

| Scène | Probes de minima | Hits de minima | Miss après minimum complet | Miss après scalaire complet | Écritures scalaire→minimum / inverse |
| --- | --- | --- | --- | --- | --- |
| catalog-12-volume-False | 2272 | 2006 | 195 | 23 | 67/13 |
| catalog-12-volume-True | 289 | 247 | 0 | 0 | 28/0 |
| catalog-24-volume-False | 5929 | 5754 | 70 | 0 | 82/0 |
| catalog-24-volume-True | 2987 | 2819 | 44 | 4 | 98/6 |
| catalog-24-volume-False-mixed | 6924 | 6696 | 139 | 3 | 64/3 |
| catalog-24-volume-False-order | 5905 | 5718 | 81 | 0 | 82/0 |
| catalog-24-volume-False-transform | 5856 | 5681 | 67 | 0 | 84/0 |
| catalog-24-volume-True-mixed | 4892 | 4690 | 95 | 0 | 81/0 |
| catalog-24-volume-True-order | 3182 | 3003 | 51 | 4 | 102/6 |
| catalog-24-volume-True-transform | 3511 | 3332 | 57 | 4 | 98/6 |

![Certificats complets absents](forgotten-certificates.png)

Bleu : minima complets précédemment publiés ; vert : scalaires directs ou
primés précédemment publiés. Axes communs, comptes d’appels répétés, aucun
nombre de routes uniques ni économie prédite. Un priming appartient à la même
lecture physique que le minimum ; ne pas additionner ces lectures. Une écriture
croisée peut conserver son premier scalaire et n’est pas toujours une perte.
Les sorties détaillent aussi misses après partiels et hits partiels après un
complet observé ; l’observateur n’upgrade aucun certificat du stockage réel.

Prochaine action : essayer une sélection d’adresse sur masque complet,
une seule lecture payée/primée et le même pool. L’éloignement du slot scalaire
peut coûter des calculs supplémentaires : froid 251, complétudes, annulation,
anciens consommateurs et dix scènes/gardes avant toute intégration. Aucun
candidat ni gain livré par ce diagnostic ; PLAN-001/ARCH-001 restent ouverts.

## Preuves et rejeu

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25 ; CPU, Vulkan/LAB/profiling désactivés. WSL checkout
`c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources synchronisées.
Rapports vivants Linux `/tmp`, archivés une fois terminés. Physique hôte
`not_simulated`. [evidence.zip](evidence.zip) : **81 entrées**,
**1137831 octets**, SHA-256 `7ba94b3773b4c8da47705ee62319bd0a43340aab1645415cde08db501bbb7933` ; ZIP relu.
[Manifest](manifest.json), [mesures](summary.json), [gardes](guards.json).
Extraire les producteurs, adapter les chemins, construire l’observateur
isolé, lancer son contrat puis les dix replays. Helpers/sources, scènes,
sorties/commandes/configuration/politique conservés ; pas de binaires livrés.
