# CBS : profil des enfants de coût exactement égal

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `95f4fa784204ec783b13f120848c21ffd48a2d07`.
Quatre originaux Studio reproduisent tous les champs hors temps écoulé,
y compris contrôles, états, routes et scratch. **Aucun enfant observé n’a des
options différentes à coût égal** : les 527 égalités après construction et 517
après préparation sont des restrictions de routes gardant le même représentant.
Aucun bypass ajouté ; source et binaires de production exacts.

## Cinq catégories

1. **Valeurs/identités** : deux substitutions, chacune 2 800 paires de valeurs,
   tailles 0/1/2/3/8/24/64, zéro/signed-zero, dyadiques, nombres adjacents,
   extrême fini, négatif/infinity/NaN ; 0/1/2/64 modifications d’identités,
   routes 63 et ticks SIZE_MAX.28 vecteurs empruntés inchangés ; deux étendues
   incomplètes refusées par le classificateur. Égalité exacte sans epsilon.
2. **Observation/ownership** : deux observateurs substituables chacun 16
   préfixes sur les deux phases, trois propriétaires indépendants et no-op.
   Contrat readonly/noexcept, aucune rétention/acceptation/charge/geometry,
   pas de mutation des clés. Le coût/identité est un diagnostic, pas un
   certificat de réduction de conflits ou d’appartenance au domaine parent.
3. **Anciens consommateurs** : cinq tests recompilés fixed/catalog/wide
   optimality, catalog-engine et catalog passent. L’observateur par défaut
   reste sans effet ; le scheduler du seul candidat compose le rapport local.
   Production 95f4fa78 native-identique à 6de4268a : CBS11/Recast18/coordination35/
   Java/publication conservent leurs preuves datées, pas de rejeu global.
   Échec/inconclusif streaming antérieur conservé.
4. **Studio/ressources** : 1 542 enfants construits et 1 525 préparés, 527/517
   égalités, toutes avec options inchangées ; aucun coût inférieur/nonfini.
   Tous les champs non temporels sont exacts face aux scènes avec matrices int8 intégrées.
   Deux 12 arrivent, deux 24 refusent au million et zéro arrivée, physique
   `not_simulated`. Préfixes incomplets à quota : aucun examen des nœuds non
   générés ni de toutes les alternatives possibles. La reprise du harness
   exclut son erreur initiale de comparaison de formation_ms, champ temporel,
   et réutilise le résultat natif complet ; aucun seuil/workload assoupli.
5. **Architecture/conventions** : port diagnostique emprunté explicite,
   implémentation no-op et rapport séparés, classificateur valeur pur ; insertion
   aux frontières construction/préparation avant admission. Aucune branche
   algorithmique ou I/O dans le moteur. Lint strict2 propre, cognition moteur 22
   inchangée, classificateur 5, observation 1, figure inspectée ; import Java/RGN/
   IDE/diff passent. Compteurs sur stack hors PMR : pas de gain CPU, mémoire
   totale ou conformité globale revendiqués. Aucune source/package vidé.

| Original | Enfants construits/préparés | Égalités construites/préparées | Égalités avec changement | Contrôles exacts | États exacts | Scratch exact (octets) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 906/906 | 303/303 | 0/0 | 704224 | 907 | 3203476 |
| catalog-12-volume-True | 52/52 | 23/23 | 0/0 | 163975 | 53 | 2811540 |
| catalog-24-volume-False | 376/370 | 132/127 | 0/0 | 1000000 | 371 | 5339568 |
| catalog-24-volume-True | 208/197 | 69/64 | 0/0 | 1000000 | 198 | 5230200 |

![Égalités observées, options inchangées](counts.png)

Axe commun : nombre d’enfants exactement égaux au parent, avant et après
préparation. Tous gardent les mêmes options ; réduire le domaine de routes
n’est pas remplacer un trajet. Le profil ajoute une lecture diagnostique des
options, sans appel physique, scratch PMR ou crédit de travail supplémentaire.

## Décision et prochaine action

Le [bypass continu](https://arxiv.org/html/2312.16106v1#S4.SS1) exige un chemin
de coût inchangé et moins conflictuel, puis une réinsertion dans OPEN. Notre
profil n’en fournit aucun parmi ces enfants : copier leurs restrictions au
parent ou les supprimer comme doublons perdrait la couverture disjointe.
Ce constat n’exclut pas des alternatives non générées ; aucune preuve universelle.

Évaluer ensuite une borne de couplage admissible pour les cycles de conflits,
sous un contrat de couverture fractionnaire distinct du matching disjoint.
Partager certificats de paires, objectifs, normalisation et budgets ; prouver
le calcul sur énumération indépendante avant les quatre gardes Studio courants.
Aucun prunage, approximation de coût ou augmentation de quota implicite.
PLAN-001/ARCH-001/REG-002 restent ouverts, huit 24 refusés en production.

`evidence.zip` : **86 entrées /629171 octets**,
SHA-256 `848f930c50d3ed0699d83591ba548a48ed2f8772be5f6d763cbbc5f7aa6ef9bd` ; CRC/hashes/contenu relus.
