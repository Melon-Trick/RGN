# CBS : réemploi potentiel des bandes déjà certifiées

Diagnostic du **4 octobre 2026**, PLAN-001 / ARCH-001, production
`b34abfc5c5cc1506a35f4e5b7856c760f39da20b` (comportement CBS intégré sous 71c75935).
Sur les deux originaux à 24, **1 462 / 2 792** requêtes radiales sont déjà
couvertes par une bande de contact certifiée plus tôt dans la même prévisualisation.
Les frontières sûres couvrent 22 / 17 autres requêtes. Ce sont des observations,
aucune économie de temps, mémoire ou quota n’est prédite ; les dix scènes
gardent exactement leur catalogue courant, arrivées/refus et sécurité native.

## Trois catégories

1. **Observateur indépendant** : 36 cas / 72 ledgers, bornes de fenêtre,
   orientation, bits hauts, zero/une/deux bandes, intérieur en conflit et
   sorties adjacentes sûres, route/agent différents, contradiction forcée de
   l’oracle et reset. Aucune admission de travail ni mutation d’entrée.
2. **Studio exact** : dix replays, quatre originaux et six variantes corps,
   ordre et transformation. Tous les compteurs, identités, routes/coûts,
   arrivées/refus et sécurité non temporelle sont exactement ceux du lot
   [supports](../cbs-route-support-20261004/README.md). Aucune contradiction
   entre preuve stockée et oracle natif, dix fois zéro `violations`.
3. **Intégrité** : SHA sources/main/WSL, bibliothèque et Studio vivants
   inchangés ; observateur compilé dans un unique objet d’une bibliothèque
   copiée. Les vecteurs diagnostiques sont hors PMR, sans qualification CPU
   ou mémoire globale. Rapports sous Linux `/tmp`, archivés après achèvement.

| Scène | Requêtes radiales | Intérieur déjà certifié | Sortie sûre déjà certifiée | Bandes observées |
| --- | --- | --- | --- | --- |
| catalog-12-volume-False | 2861 | 110 | 11 | 29 |
| catalog-12-volume-True | 1584 | 0 | 0 | 6 |
| catalog-24-volume-False | 15092 | 1462 | 22 | 39 |
| catalog-24-volume-True | 25162 | 2792 | 17 | 49 |
| catalog-24-volume-False-mixed | 6128 | 856 | 7 | 21 |
| catalog-24-volume-False-order | 15400 | 1462 | 22 | 39 |
| catalog-24-volume-False-transform | 15081 | 1396 | 20 | 42 |
| catalog-24-volume-True-mixed | 10480 | 134 | 2 | 35 |
| catalog-24-volume-True-order | 24082 | 3004 | 21 | 51 |
| catalog-24-volume-True-transform | 22871 | 2526 | 15 | 49 |

![Couverture des requêtes radiales](radial-coverage.png)

Bleu : requêtes dans l’intérieur en conflit ; vert : requêtes aux extrémités
adjacentes sûres. Une échelle commune à chaque panneau ; chaque compteur
représente un appel, pas une paire unique. Les bandes s’appliquent uniquement
à leur paire, leurs routes, snapshot et fenêtre. La borne terminale ±maximum
n’a pas de sortie certifiée hors domaine. Un intervalle partiel ne prouve pas
ses sorties ; les requêtes non couvertes restent inconnues.

## Suite bornée

Essayer un port de consultation des bandes existantes sous contrat, avec
lecture payée, et un calcul du plus proche départ de sortie sous contrat.
Composer avec le kernel radial actuel sur absence de preuve ; ne pas ajouter
de stockage retenu, géométrie copiée ou crédit. Les coûts/ceilings, fenêtres,
annulation et quotas froids doivent rester conformes. Oracle fini, optima
historiques, dix scènes, ressources et timings avant intégration.
Le [CCBS continu](https://ojs.aaai.org/index.php/AAAI/article/view/17338) motive
le raisonnement en intervalles ; cette adaptation est une inférence, avec les
corps, départs quantifiés et prévisions finies de RGN. Aucun nouvel algorithme
livré ou 24 résolu ; le [candidat de scalaire](../cbs-cached-support-rejected-20261004/README.md)
reste rejeté, PLAN-001 et ARCH-001 ouverts.

## Preuves et rejeu

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25, CPU ; Vulkan/LAB/profiling désactivés. Checkout WSL
`c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources propriétaires synchronisées.
Host physics `not_simulated`, aucune impossibilité certifiée des huit refus.
Extraire [evidence.zip](evidence.zip), adapter les chemins des producteurs
dans `producers/`, construire l’observateur, lancer le contrat puis les replays.
La référence de chaque scène est archivée dans le lot supports ; le renderer
de compteurs partagé et son adaptation exacte sont conservés.
**77 entrées**, **1136499 octets**, SHA-256
`eee5f5ed4ac5d69e57faa89f3c42d2ce39c8b103543824653cdd0620ca49ab51`. [Manifest](manifest.json), [mesures](summary.json),
[gardes](guards.json), ZIP vérifié par relecture. Aucun ancien rejeu global
présenté comme une qualification actuelle.
