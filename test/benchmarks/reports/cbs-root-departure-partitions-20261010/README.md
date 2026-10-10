# CBS : racine commune et partitions de départ, essais refusés

PLAN-001 / ARCH-001, **10 octobre 2026**. **Aucun prototype intégré et aucun
grand cas exact résolu par ce lot.** Six essais du même aller standard restent
au million de contrôles, zéro arrivée. Les sept autres grands cas ne sont pas
rejoués dans ce lot ; leur dernière campagne reste dans le
[rapport précédent](../cbs-independence-20261010/README.md).
Production : code `fbf12659`, suivi `bdf34539`, ABI1.124, exact/boundedArrival.

## Cinq catégories de preuves

1. **Racine et quotas.** Un port privé intervient seulement après admission,
   validation et conflit réel de la racine canonique, avant toute partition.
   Retour immédiat sans conflit conservé ; refus du port sans admission nouvelle.
   Le même moteur possède toujours la boucle de recherche. Les singleton CBS
   sont supprimés de la reprise en groupes : 3 072 reprises comparées aux
   optima finis indépendants. 256 substitutions sous quotas1–32 conservent
   résultats/admissions ; 468 préfixes d’annulation,218 allocations refusées
   et23 récupérations facultatives de rétention gardent zéro PMR vivant.
   La récupération mémoire était prévue par le contrat de rétention ; l’attente
   initiale de la fixture, trop forte, est conservée comme refus.
2. **Partitions exactes du catalogue.** 12 825 rectangles entiers vérifiés
   point par point. Pour un produit dangereux A×B, une branche interdit A,
   l’autre exige A et interdit B : couverture disjointe des affectations
   réalisables, routes alternatives conservées. 288 catalogues synthétiques
   sont comparés à toutes leurs affectations, avec occupation retenue et
   composantes temporelles dangereuses disjointes. 14 400 bicliques de routes
   vérifient l’inclusion des identités et la couverture complète de chaque
   paire ;12 496 ajouts, inconnus et bandes trop courtes refusés.
3. **Départs et index partagé.** 411 264 successeurs contre lecture littérale
   des exclusions ;8 192 recherches du vrai `CbsEarliestDeparture` contre
   énumération, avec attentes, freinage, exclusions, minimum et route imposée.
   Les clauses portant sur plusieurs routes sont vérifiées dans le dernier
   overlay. Un raccourci de minimum interdit est reproduit rouge puis corrigé
   par l’admission commune, pas par une fixture. Cinq refus numériques et12
   préfixes de contrôle supplémentaires ;4 883 vues d’acteur,57 936 comparaisons
   et autant de préfixes d’annulation, identité empruntée et SIZE_MAX vérifiés.
   Régression des départs inchangés :37 440 fenêtres,7 168 recherches plafonnées,
   36 864 anciens départs et leurs gardes d’attente/contrôle passent.
4. **Bornes et mémoire.** 2 026 états sous exclusions comparés aux optima
   exhaustifs restreints, deux matchings ;139 domaines unaires épuisés et110
   refus de paires. Les caches de cette variante sont propres à chaque nœud :
   aucune absence ne traverse une autre conjonction. Huit fixtures passent
   Clang22.1.8 x86_64 ASan/UBSan, avertissements compilateur fatals et détection
   des fuites. Trois mutants **compilés puis rejetés** couvrent une bande
   partielle, une exclusion de mauvaise route et le minimum non contrôlé.
   Le premier mutant supprimait aussi une variable et ne compilait pas ; ce
   refus est conservé mais ne compte pas comme détection comportementale.
5. **Consommateurs et refus physiques.** Chacun des six overlays relie puis
   exécute les trois objets historiques catalogue/réservations/composition :
   18 exécutions réussies. Le catalogue auparavant rouge sur l’ancien prototype
   à un nœud redevient vert ; la production était déjà verte. Six archives ont
   chacune384 membres,383 identiques à la base figée ; seul l’objet CBS est
   remplacé. Le runner Studio réel conserve les configurations et caps d’origine.
   Toutes les exécutions ci-dessous refusent, `physics=not_simulated` : la
   sécurité des corps arrêtés ne qualifie pas leur progression.

## Mesures du même aller standard

Caps :1 000 000 contrôles,4 096 admissions,64 MiB,1 800 pas,timeout120 s.
Windows x86_64, GCC13 Release, CPU. Les octets sont le pic admis du scratch,
pas la mémoire du processus. Tous les essais font96 requêtes fines et préparent
96 routes ; ils refusent au quota de travail avec zéro arrivée.

| Variante | États admis | Pic scratch, octets | Verdict |
| --- | ---: | ---: | --- |
| Référence incrémentale figée, mesure antérieure | 603 | 5 379 844 | Quota |
| Reprise depuis la racine | 877 | 5 092 984 | Quota |
| Rectangles, parcours littéral | 108 | 5 293 792 | Quota |
| Saut d’intervalles | 1 323 | 8 800 088 | Quota |
| Bornes sous exclusions, cache propre au nœud | 123 | 5 237 284 | Quota |
| Bicliques de routes | 987 | 7 494 776 | Quota |
| Index de clauses par acteur | 1 546 | 9 312 384 | Quota |

![Six essais du même aller, rouge : refus au quota, axes communs](work.png)

Chaque colonne représente une variante du **même** cas. La référence vient des
sorties datées du [correctif incrémental](../cbs-incremental-constraint-20261010/README.md),
pas d’une nouvelle mesure contrôlée. Les champs `before` des replays privés
proviennent de la référence encore plus ancienne du producteur ; `reference.json`
conserve séparément la référence incrémentale réellement utilisée dans le tableau.
Davantage de nœuds examinés ne démontre ni gain CPU, ni arrivée, ni réduction
de mémoire. Aucun garde ou timeout historique n’est relâché.

## Architecture, sources et limites

Les essais réutilisent le moteur, l’ordre canonique des départs, la certification
des bandes, les kernels de paires, les matchings et le même ledger. Contrats
privés séparés pour continuation, rectangles, bicliques, successeur, fenêtres,
bornes et vues empruntées ; les implémentations sont archivées hors de `main`.
Le [papier ID de Standley](https://trevorstandley.com/papers/ID_for_MAPP.pdf)
guide les groupes à coût égal. Les contraintes de produit s’inspirent des
[travaux CCBS sur bicliques et partitions disjointes](https://arxiv.org/html/2312.16106).
Ce sont des adaptations au catalogue fini RGN ; elles n’implémentent pas les
attentes libres de SIPP aux sommets et ne reprennent pas les garanties du modèle
grille/graphes sans preuve physique propre.

L’intégration reste interdite par les six refus. La revue stricte/complexité du
nouveau périmètre, le port typé de capacité physique parent, les projections et
la suppression des observateurs privés inutilisés restent à qualifier sous
ARCH-001 / PLAN-001. Les sanitizers des fixtures ne remplacent pas cette revue
ni une compilation Clang de la nouvelle unité native complète. Aucun nouveau
rejeu Java/C ABI, Recast, GUI, benchmark contrôlé, RSS, Vulkan ou multiplateforme.
Aucun ticket clos ; aucune garantie de progrès universel ou de tout `remaining`.

Prochaine étape : analyser la marge entre plancher et premier plan réalisable,
puis qualifier un filtrage des domaines de coût/compatibilité sous un budget
partagé. Ne pas repartir d’un certificat greedy déjà refusé, réintroduire les
racines singleton, activer une variante de ces overlays ou augmenter les caps
pour annoncer le succès.

## Reproduction et intégrité

`producers.zip` conserve les six overlays, scripts de build/replay, fixtures,
mutants et revue. `evidence.zip` conserve rapports natifs, scènes, anciens
consommateurs, contre-exemples et logs de sanitizers. SHA-256 par fichier dans
`manifest.json`, digests des ZIP et limites dans `receipt.json` ; CRC et digests
revérifiés après rétention. Les binaires privés restent sous `build/`, avec leurs
identités et commandes dans `inputs.json` ; aucun ne remplace le binaire livré.
La base commune est l’archive incrémentale figée, hash
`4e09f9c34868385efc79b33956f444be70556b1ddeea321cee4ecc4cba9a8c2812`.
