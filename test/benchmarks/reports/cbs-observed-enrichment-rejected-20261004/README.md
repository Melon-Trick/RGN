# CBS : admission d’enrichissement après observation rejetée

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `f91f3588`.
La politique attend qu’un autre tick du bloc ait été observé avant d’anticiper
des certificats positifs voisins. Contrat pur explicite, politiques eager/
observed dans leurs fichiers, composition centrale et adaptateur empruntant
le kernel physique existant. Aucun état, crédit ou oracle géométrique dupliqué.
Sauter l’enrichissement garde les voisins inconnus : chaque requête non cachée
reste certifiée complètement. **Candidat rejeté, aucune intégration.**

## Quatre catégories

1. **Contrat physique partagé** : eager et observed passent chacun 74
   prévisions / **76 368 requêtes exactes**, trois échelles, seeds, shifts
   communs, magnitudes signées, permutation non triée, deux ordres et capacités
   zéro/un/beaucoup. Oracle continu de toutes les trajectoires et ancien garde
   de réduction conservés. Main ajoute l’enrichissement nul substituable sur
   **73 prévisions / 75 336 nouvelles requêtes**, sans dupliquer le kernel.
   147 prévisions au total, zéro certificat optionnel n’invente pas la clarté.
2. **Anciens consommateurs** : cinq suites, optima fixes/catalogues/larges,
   Engine et huit catalogues physiques passent ; contrôles des catalogues
   augmentent de 4/32/128/256 dans chaque direction, scratch exact. Les
   **11/11 CBS** actuels avec la régression supplémentaire et le lint strict
   du consommateur passent. Pas de qualification globale du candidat.
3. **Studio/ressources** : dix scènes, routes/coûts/statuts/arrivées et audits
   conformes ; deux 12 **704 224 → 710 259**, **163 975 → 168 996**,
   +6 035/+5 021 (**+0,86 %/+3,06 %**). Six gardes mémoire passent, quatre
   pics des allers 24 augmentent. Original aller explore 371 → 408 états mais
   scratch 5 861 752 → 5 940 176 (+78 424). Les huit 24 restent au million,
   zéro arrivée, aucune preuve d’impossibilité. Aucun seuil relâché.
4. **Architecture/isolation/conventions** : admission pure sans stockage,
   wrapper sous le contrat d’enrichissement, politiques distinctes et
   composition ; géométrie/ownership PMR/callbacks/budgets partagés. Un objet
   CBS remplacé dans une copie, sources/lib/runner production SHA inchangés.
   La politique candidate reste dans l’archive. Java/RGN/IDE/diff passent,
   aucun source retiré/dossier source devenu vide. Pas de comparatif CPU,
   qualification C/Java/publication ou conformité globale du candidat.

![Pics mesurés, quatre refus de garde](resource-deltas.png)

Rouge : hausse refusée ; vert : baisse/égalité. Axe commun, valeurs natives.
Une exploration plus avancée sous le même travail ne justifie pas de masquer
une hausse mémoire ni de présenter une arrivée inexistante.
Prochaine piste : rendre implicite la diagonale toujours nulle des contraintes
de différences, contrat de vue et kernels communs, valeurs int64 entières,
comparaison des états et charges conservées. Physique hôte not_simulated.

| Scène | Contrôles | États | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 704224 → 710259 | 907 → 907 | 3588096 → 3588096 |
| catalog-12-volume-True | 163975 → 168996 | 53 → 53 | 2824544 → 2824544 |
| catalog-24-volume-False | 1000000 → 1000000 | 371 → 408 | 5861752 → 5940176 |
| catalog-24-volume-True | 1000000 → 1000000 | 198 → 196 | 5548912 → 5541992 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 558 → 565 | 6630896 → 6646200 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 369 → 382 | 5832064 → 5879808 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 361 → 383 | 5741000 → 5800216 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 435 → 434 | 6469024 → 6460592 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 214 → 209 | 5590264 → 5590088 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 234 → 230 | 5617432 → 5615832 |

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé.
Sources/scènes/logs/commandes dans [evidence.zip](evidence.zip) :
**105 entrées**, **1158070 octets**, SHA-256
`61f583a57235e2c5c6773ce3df037a5d9ef810051f137e124bbff249534e91c9` ; archive relue. [Manifest](manifest.json),
[mesures](summary.json), [gardes](guards.json).
Rejouer les producteurs sur f91f3588, adapter les chemins et réutiliser le build,
rapports vivants sous Linux /tmp. PLAN-001 et ARCH-001 restent ouverts.
