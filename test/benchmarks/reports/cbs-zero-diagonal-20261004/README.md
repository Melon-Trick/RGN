# CBS : diagonale nulle implicite des matrices

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `063387eb`.
Le domaine relatif stocke n×(n−1) bornes int64 au lieu de n×n ; seule la
diagonale canonique zéro est implicite. Dense et compact satisfont les contrats
statiques vue/disposition, dans leurs unités, composition privée centrale.
Fermeture et propagation ont un seul kernel, mêmes charges et admissions.
Snapshots PMR possédés et immuables après insertion, vues empruntées synchrones.
Le parent est fermé ; le garde de cycle interdit une diagonale positive.
Retirer des zéros aux mêmes positions conserve l’ordre lexicographique.
Aucun mode public, ABI, algorithme Java, callback retenu ou quota ajouté.

## Cinq catégories

1. **Matrices/admissions** : 2 688 insertions (7 tailles, 4 seeds, deux
   branches) comparent dense/compact et fermeture max-plus indépendante ;
   refus et travail identiques. 126 cas aux limites de cap7/int32/4/int64/4,
   1 008 préfixes budget/annulation, propagation et valeurs partielles exactes.
   56 admissions PMR réelles aux limites de bytes, overflow d’étendue refusé,
   INT64_MIN/MAX conservés par le stockage. Ancien garde 64 agents inchangé :
   4 097 contrôles, fermeture générale 262 144. Matrice24 : 4 608 → 4 416
   octets ; toutes les autres valeurs restent int64, aucune compression lossy.
2. **Anciens lots/parité** : CBS **11/11**, Recast **18/18**, mondes édités et
   deux sens, coordination **35/35**, Java FFM/Javadoc/publication locale.
   Cinq consommateurs recompilés contre les headers candidats : optima fixes,
   catalogues, domaines larges, Engine et catalogues physiques. La première
   reliaison et la recompilation sont conservées. Ces cinq consommateurs passent
   par l’API native ; les domaines inline sont contrôlés séparément par CBS11.
   Dernier CBS11 après
   corrections de tests seulement ; librairie/runner finaux bit-identiques au
   candidat isolé rejoué, pas de campagne large répétée sans changement.
3. **Studio/ressources** : dix scènes (12/24, aller/retour, corps, ordre,
   repère). Contrôles/états/routes/coûts/statuts/arrivées/audits exacts ;
   **10/10 pics réduits**. Originaux24 : −21 696/−13 440 octets. Huit cas24
   toujours refusés au million, zéro arrivée, originaux371/198 états ; aucune
   résolution ni preuve d’impossibilité. Les huit catalogues natifs gardent
   leurs charges242/3553/100694/742020 dans les deux sens et baissent aussi.
4. **Gardes temporels, limites conservées** : huit catalogues physiques,
   huit rondes et contrôles référence passent le garde10 %/5 ms inchangé ;
   médianes **476,395 → 494,755 ms (+3,85 %)**, contrôle490,273 ms.
   Aucun gain CPU. Seulement navigation-engine change de binaire parmi les20
   benchmarks : contrat absolu et comparatif contrôlé passent. **20/21**
   gardes absolus, résultat global `passed=false` conservé : streaming
   **389,519 > 320 ms**. Référence/candidat streaming bit-identiques SHA
   `0f0f070822122cabf5ec82c7c2f3ef2cad7083d1133f1bb71afb8c88b6c7a205`.
   Investigation bornée huit rondes : timers processus ET requêtes
   **inconclusifs**, jamais un pass ; médianes requêtes325,205/346,495/
   390,999 ms (référence/candidat/contrôle). Le lot modifie CBS, dont les
   comparatifs pertinents passent ; il ne qualifie pas le streaming inchangé.
   Aucun seuil/workload modifié, refus initial et toutes les sorties conservés.
5. **Architecture/conventions** : revue contrats/SRP/ownership/composition,
   absence de branches de fixture, noyaux arithmétiques partagés. Complexités
   extent dense2/compact3, get/set compact1/1, initialize3/constrain12/
   propagate19 ; matching22 reste visible sous ARCH-001. Lint strict **2/2**,
   Java/RGN/IDE/diff passent. Premier lint de test refusé (optional/direct
   include/side-effect), corrigé sans suppression ; premier log conservé.
   Main/root sources finaux exacts, bibliothèque SHA
   `27b542fbfac069ad9cf4085e373cfde76121f1b6bb1c3afad835dc5d5cb509c9`. Référence gardée avant production :
   Windows propre + sources Git exacts ; statut WSL discordant du sous-arbre
   protégé non corrigé/non modifié. Aucun source retiré/dossier devenu vide.

![Mémoire mesurée sur les dix scènes](resource-deltas.png)

Vert : baisse du pic scratch en octets, axe commun ; valeurs natives.
Physique hôte `not_simulated`. Pas de qualification globale, CPU Studio,
Windows ARM64, GPU ou garantie universelle. PLAN-001/ARCH-001/REG-002 ouverts.
Prochaine piste : porteur de bornes adapté au maximum certifié, fallback large,
arithmétique int64 et kernels communs, oracles/préfixes/ordre conservés.

| Scène | Contrôles inchangés | États inchangés | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 704224 | 907 | 3588096 → 3559104 |
| catalog-12-volume-True | 163975 | 53 | 2824544 → 2823776 |
| catalog-24-volume-False | 1000000 | 371 | 5861752 → 5840056 |
| catalog-24-volume-True | 1000000 | 198 | 5548912 → 5535472 |
| catalog-24-volume-False-mixed | 1000000 | 558 | 6630896 → 6603632 |
| catalog-24-volume-False-order | 1000000 | 369 | 5832064 → 5811328 |
| catalog-24-volume-False-transform | 1000000 | 361 | 5741000 → 5720648 |
| catalog-24-volume-True-mixed | 1000000 | 435 | 6469024 → 6445408 |
| catalog-24-volume-True-order | 1000000 | 214 | 5590264 → 5575672 |
| catalog-24-volume-True-transform | 1000000 | 234 | 5617432 → 5602264 |

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé.
Sources/référence/scènes/logs/commandes/producteurs dans [evidence.zip](evidence.zip) :
**338 entrées**, **1381347 octets**, SHA-256
`d888d49454091b26d6d4a4d19de4486fd43add0b96cda02571230bdaf352a810` ; archive relue et comparée aux sources.
[Manifest](manifest.json), [résultats bornés](summary.json), [gardes](guards.json).
Artefacts lourds .a/.o/ELF retenus sous Linux /tmp, hashes dans les reçus.
Rejouer sur063387eb, adapter les chemins, réutiliser le build ; rapports vivants
sous Linux /tmp. Appliquer les corrections de test après le premier lint
refusé ; `final-source` fournit les huit sources réellement qualifiés.
