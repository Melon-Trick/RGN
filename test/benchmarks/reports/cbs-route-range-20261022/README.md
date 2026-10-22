# Sélection de route explicite et diagnostic mémoire CBS

Lot borné ARCH-001/LINT-002 du **22 octobre 2026**, depuis `6e9c3af4`.
La sélection facultative d'une route est convertie en intervalle explicite avant
l'énumération commune. Les stratégies, options, callbacks, crédits, résultats et
configurations restent inchangés ; ABI **1.138**. Ce lot ne clôt pas la migration.

## Cause identifiée

La compilation isolée GCC **13.3**, mêmes options Release avec symboles `-g1`,
reproduit les huit alertes dans un contexte et les localise sur le filtre de route
de `reservation/departure/search.h`. À la racine CBS, `selectedRoute` est vide.
L'assembleur compare d'abord sa charge non initialisée, branche sur l'égalité,
puis teste l'indicateur de présence ; lorsque cet indicateur est faux, les deux
chemins convergent. Le court-circuit source est conservé dans son résultat, mais
Memcheck voit cette branche machine indéfinie. Il ne s'agit pas d'un transfert
de contrôleur ou d'une fuite introduits par l'extraction Engine.

L'intervalle `[first,last)` est déterminé après lecture de la présence. Un indice
hors borne, y compris `size_t::max()`, rend l'absence avant tout callback. Aucun
padding n'est initialisé pour taire l'outil ; aucune suppression ou option de
désactivation Memcheck. La variante privée puis le binaire de production passent
Memcheck sans erreur, avec les mêmes sorties et trajectoires.

Le contrat reste celui d'une vue immuable et d'une politique statique substituable
`ReservationRouteDepartureSearch`. Le proposant reste privé ; certificat physique,
admission et autorité restent chez leurs propriétaires. Aucun nouveau type public,
fichier de production, mode, ordonnanceur ou algorithme de navigation.

## Cinq catégories de validation

1. **Frontières de sélection.** **40 cas** : zéro/une/trois/seize routes, sélection
   absente, première/dernière, borne exclue et entier maximal, deux adaptateurs de
   vue. Les appels d'acceptation et crédits doivent correspondre exactement aux
   routes sélectionnées. Ces cas passent déjà avant la modification de production.
2. **Contrats substituables.** **27 648 comparaisons exhaustives**, deux stratégies
   de départ contre l'oracle indépendant : exclusions, délais, freinage, corps,
   horloges, quantums et sélections. Optima canoniques, ordre et refus conservés.
   L'ancien compteur de matrice a été corrigé de18 432 à27 648 après ajout des deux
   sélections ; son premier échec est retenu, sans le présenter comme un passage.
3. **Mémoire et propriété.** Avant : huit alertes/un contexte, déjà identiques
   sur témoin Engine et candidat. Après : **zéro erreur, zéro fuite**,
   **237 441 allocations libérées**,70 006 264 octets alloués au total et zéro
   octet retenu. Les CSV et sorties hors `replan_ms` sont identiques. Le diagnostic
   symbolisé, l'assembleur et les deux variantes sont conservés.
   La sonde privée recompilée compte237 442 allocations libérées ; l'égalité
   de ressources ci-dessus concerne les exécutables de production avant/après,
   sans identité de la trace globale d'allocations entre constructions différentes.
4. **Revue et ressources.** Revue Clang22 avant/après bornée au header et au nouveau
   helper, six étapes. Le fixture réserve finalement sa capacité avant construction
   des vues ; contrôle ciblé final sur chaque OS après ce seul ajustement de test.
   L'énumération visite O(R) routes sans sélection, O(1) avec sélection, contre R
   tours sautés auparavant. Mémoire auxiliaire/retenue O(1), aucune allocation.
   Les coûts des callbacks, de recherche et de réclamation sont exclus et les
   crédits restent identiques. Aucun gain CPU/RSS revendiqué.
5. **Consommateurs.** **78 contrats par OS** et Gradle check/nativeTest/build/
   verifyPublication ; les seize cas d'adaptateur, dix cas de callbacks et deux
   parcours Volume édités reproduisent la référence,205 frames par parcours.
   **50 rapports Studio par OS** conservent tous leurs faits hors neuf noms CPU,
   dont les refus des grands cas. Aucun plafond ou contrôle physique assoupli.

La première revue signale la capacité non réservée du nouveau fixture ; la revue
finale après réparation et le rejeu ciblé sont distincts de la campagne complète.
Les anciennes alertes restent dans leurs preuves historiques, sans réécriture.
CTest tronque la sortie réussie à1024 octets ; les replays directs finaux
conservent la sortie complète et les compteurs. Le passage avant modification
reste celui du même contrat enrichi, dont l'XML conserve le verdict complet.

## Vérification et portée

```text
python test/benchmarks/reports/cbs-route-range-20261022/verify.py --current
```

Le manifeste SHA-256 indexe l'archive : source avant/après, baseline officielle,
essais négatifs, campagnes, revue bornée, replays, mémoire, diagnostic symbolisé,
assembleur et scripts. Les rapports Studio sont reconstruits sans perte de
contenu JSON depuis l'[archive du contrat partagé](../catalog-member-contract-20261022/README.md)
référencée par empreinte, avec leur télémétrie actuelle. Le formatage brut n'est
pas reconstructible. Les scripts supposent les outils/builds locaux indiqués.

Ce résultat ferme le diagnostic précis de huit alertes, sans certifier la mémoire
de tout le projet. La migration reste prioritaire : propriétaire du trafic réservé,
contexte de tentative/provenances/quotas, capacités composées exécutables et
parcours individuel/dense/perturbé avec frontière d'acquittement hôte. ARCH-001 et
PLAN-001 restent ouverts ; les neuf grands refus Ground et les huit optimums
exacts CBS ne sont pas résolus ni exigés par le périmètre CBS accepté.
