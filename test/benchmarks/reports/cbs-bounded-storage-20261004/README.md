# CBS : porteur de bornes certifié sans perte

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `26548f25`.
La composition choisit une fois int16 si la plage entière de ticks admise tient
dans INT16_MAX, sinon int64. Le domaine relatif dépend du contrat de disposition,
avec des snapshots PMR typés, partagés et immuables après admission. Vue int64,
adaptateur int16 et composition dans leurs unités ; indexation générique unique,
fermeture/propagation et arithmétique int64 communes. Le garde refuse une borne
au-delà du maximum avant stockage ; les valeurs retenues restent dans la plage
certifiée. Initialisation vérifie capacité/étendue/bytes avant toute allocation.
Aucune troncature, identité de fixture, mode ABI, algorithme Java ou quota ajouté.

## Cinq catégories

1. **Valeurs/refus/mémoire** : 2 688 insertions nouvelles sur7 tailles/4seeds
   face au dense, fermeture/propagation/ordre/charges exacts ; les2 688
   insertions et oracle max-plus indépendant précédents sont conservés.
   252 cas numériques sur caps7/32766/32767/32768/int32/4/int64/4, deux
   branches ; **2 016 préfixes** budget/annulation et18 frontières de dispatch.
   56 admissions PMR réelles, refus d’int16 sur32768 avant allocation.
   Matrice24 **4 416 → 1 104 octets (−75 %)** ; les anciens126/1008/56
   contrats et stockage INT64_MIN/MAX restent verts pour le fallback large.
2. **Anciens lots/parité** : deux substitutions directes du domaine (16/64)
   passent la même suite ; régressions permanentes de borne/normalisation
   paramétrées pour les deux. Cinq consommateurs par API native passent ;
   correction de libellé du rapport précédent : ces cinq ne sont pas des
   consommateurs inline, les contrats de domaine sont séparés.
   CBS **11/11**, Recast édité aller/retour **18/18**, coordination **35/35**
   et Java FFM/Javadoc/publication locale. Dernier CBS11 après simple include
   direct de test ; aucun scope large inchangé répété.
3. **Studio/ressources** : dix scènes12/24, aller/retour, corps/ordre/repère.
   Toutes les métriques fonctionnelles, routes/coûts/statuts/arrivées/sécurité,
   contrôles et états exacts ; **10/10 pics réduits**, −374 256/−231 840
   octets sur les originaux24. Tous les huit24 encore refusés au million,
   zéro arrivée, 371/198 états originaux. Aucun progrès d’arrivée revendiqué.
4. **Comparatifs protégés** : huit catalogues, huit rondes avec contrôles
   référence passent le garde10 %/5 ms : médiane **477,168 → 482,301 ms
   (+1,08 %)**, contrôle479,720 ms. Aucun gain CPU. Vingt binaires relinkés
   et hashés : seul navigation-engine change, contrat absolu et comparatif
   huit rondes passent. Les19 autres sont bit-identiques à leurs binaires
   qualifiés précédents ; **20/21 résultats absolus conservés**, globalfalse.
   Streaming toujours en échec389,519 >320/inconclusif, pas relancé ni déclaré
   pass. Ancienne investigation/hashes/logs retenus dans l’archive.
   Producteur arrêté après40 links par mauvais type passé au digest, corrigé
   et repris après les links, aucune mesure répétée ni seuil/workload modifié.
5. **Architecture/conventions** : revue contrats, SRP, ownership, substitution,
   plage entière certifiée indépendamment du budget et des scènes. Dispatch1,
   extent2/3, get/set1/1, initialise3/contraint12/propage19 ; scheduler11,
   domaine initialize10/split11/prepare9/matching22 visible sousARCH-001.
   Lint strict **3/3** ; premiers refus d’includes directs et compilation de
   fixture conservés, corrigés sans suppression. Java/RGN/IDE/diff passent.
   Main/root sources finaux exacts ; bibliothèque et runner **bit-identiques**
   aux artefacts isolés des dix replays, dont la correction d’include produit
   les mêmes bits. Aucun source supprimé/dossier source devenu vide.

![Baisse mémoire sur les dix scènes](resource-deltas.png)

Vert : variation du pic scratch en octets ; axe commun, mesures natives.
Physique hôte `not_simulated`. Pas de qualification globale, CPU Studio,
Windows ARM64 ou GPU. PLAN-001, ARCH-001 et REG-002 restent ouverts.
Prochaine action : matching de borne/mutations sous contrat consommé, puis
sélection plus informative sans requêtes physiques superflues.

| Scène | Contrôles inchangés | États inchangés | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 704224 | 907 | 3559104 → 3319920 |
| catalog-12-volume-True | 163975 | 53 | 2823776 → 2817440 |
| catalog-24-volume-False | 1000000 | 371 | 5840056 → 5465800 |
| catalog-24-volume-True | 1000000 | 198 | 5535472 → 5303632 |
| catalog-24-volume-False-mixed | 1000000 | 558 | 6603632 → 6133328 |
| catalog-24-volume-False-order | 1000000 | 369 | 5811328 → 5453632 |
| catalog-24-volume-False-transform | 1000000 | 361 | 5720648 → 5369576 |
| catalog-24-volume-True-mixed | 1000000 | 435 | 6445408 → 6038032 |
| catalog-24-volume-True-order | 1000000 | 214 | 5575672 → 5323960 |
| catalog-24-volume-True-transform | 1000000 | 234 | 5602264 → 5340616 |

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé.
Bibliothèque SHA `fb78b9b9bdc1846fdc0719a0d9ed6e2828b16a90c7b51cb6b59fd31d19d85c1a` ; référence avant édition,
source Git et état Windows propre retenus, sous-arbre protégé non modifié.
Sources/scènes/logs/commandes/producteurs dans [evidence.zip](evidence.zip) :
**458 entrées**, **1497377 octets**, SHA-256
`6e04224a2f4ca83fcebc0ef601fc74ab6545fb27ec7c54f1422b4e47d23b8071` ; archive relue. [Manifest](manifest.json),
[résultats bornés](summary.json), [gardes](guards.json).
Artefacts lourds .a/.o/ELF sous Linux/tmp, hashes dans les reçus.
Rejouer sur26548f25, adapter les chemins, réutiliser le build ; corrections de
fixture et includes directs explicitement retenues, sources finales dans
`final-source`. Produire les rapports vivants sous Linux/tmp avant copie.
