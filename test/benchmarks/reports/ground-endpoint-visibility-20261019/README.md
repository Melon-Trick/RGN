# Raccorder les extrémités isolées du graphe Ground

19 octobre 2026, référence `ef66fd03`, GCC 13 Release Windows/Linux et contrôle
ciblé Clang 22 Linux. **Deux refus de proposition spatiale corrigés sous le
plafond existant de 100 000 contrôles. Aucun des neuf grands refus locaux Ground
n'est clos par ce lot.** ABI 1.131, configuration et défauts inchangés.

## 1. Cause et régression avant/après

Les captures natives aller/retour montrent une extrémité de départ sans arête
dans le premier graphe de coins. La seconde préparation finit au plafond ;
augmenter le quota ne corrige pas cette couverture finie. Le diagnostic de
cycles de corps fixes n'établit aucun séparateur : cette absence ne prouve pas
la faisabilité. Les chemins ci-dessous, eux, passent les oracles natifs.

| Requête sur capture immuable | Référence | Candidat |
| --- | --- | --- |
| Aller, départ isolé | refus à 100 000 | route à 28 151 contrôles |
| Retour, départ isolé | refus à 100 000 | route à 55 440 contrôles |

Réduction à trois et deux obstacles : retirer un obstacle suffit à faire
réussir l'ancien graphe. La **fixture finale**, liée aux deux archives natives,
échoue sur la référence et passe sur le candidat, indépendamment des assertions
de capacité propres aux catalogues de familles. Les captures, sources, commandes
et premières variantes rejetées sont retenues.

576 variantes natives : trois routeurs, trois échelles, quatre poses,
deux ordres, deux sens et deux répartitions de rayons. **288 routes certifiées,
288 refus attendus**. Les poses translatées peuvent fermer le jeu sous les
réserves numériques existantes ; un oracle indépendant vérifie les extrémités
non admissibles et exige alors `noPath`, sans publication. La première matrice
attendait incorrectement un succès sur ces poses ; ses échecs sont conservés,
aucune réserve n'a été réduite. Les72 passages étroits et216 anciens détours passent
aussi sur GCC Windows/Linux, Clang et le contrôle sanitaire ciblé.

Un goulet intérieur ajoute 18 variantes : extrémités éloignées et connectées,
terrain restreignant les passages extérieurs, trois routeurs, trois échelles
et deux ordres. La famille d'extrémités n'émet rien à cette distance ; les
propositions entre paires restent nécessaires. Ces 18 cas passent sur référence
et candidat ; limiter aux six anciens sommets conserve le refus atomique.
L'ancienne famille de passages reste donc utile et conserve sa régression.

## 2. Contrat et architecture

`stationary_endpoints.cpp` implémente une famille de propositions derrière
`StationarySeedSink` : pour les deux extrémités proches d'un corps, contacts et
sorties des deux tangentes, au plus 8B propositions pour B observations. La table
native immuable sélectionne cette famille quand un graphe isole une extrémité.
La marge des coins est extraite dans `stationary_seed_geometry.h` et réutilisée.
Rayons, `seedDeviation`, terrain et limites viennent des entrées existantes.

Le collecteur commun certifie chaque point ; chaque corde conserve la séparation
continue exacte, les deux réserves et l'oracle de terrain. Aucun corps ne bouge.
Le même routeur incrémental réalise la recherche ; aucun algorithme n'est copié
dans Studio ou Java. Géométrie, annulation, versions, ledger et publication
atomique restent partagés. L'ancienne fonction locale de marge est retirée.

L'ajout conserve les anciennes arêtes et n'examine que les paires touchant un
nouveau sommet : O(V+VN) parcours/tentatives pour V sommets et N nouveaux,
O(1) scratch hors buffers admis. Chaque corde garde ses O(B) visites et ses
callbacks. Le majorant dense global reste O(V²B), avec O(V+E) stockage admis
par graphe ; allocation, capture, recherche et destruction gardent leurs coûts.
Les plafonds et compteurs ne sont jamais renouvelés. La capacité de sortie,
calculée centralement pour C++/C/Java, borne désormais
`min(maximumNodes, 2+12B+3B(B-1)/2)` ; ce majorant n'augmente aucun quota.

Le [résumé primaire de Liu et Arimoto](https://journals.sagepub.com/doi/abs/10.1177/027836499201100409)
décrit un graphe de tangentes et de frontières convexes. Notre famille finie
n'énumère pas toutes ces connexions : aucune complétude ni optimalité globale
n'en est déduite. Aucune bibliothèque externe intégrée.

## 3. Transports et consommateurs

**94 contrats par plateforme**, puis deux contrats finaux ciblés par plateforme,
Gradle `check nativeTest` et publication locale passent. Les corpus Recast
édités et les deux directions sont inclus. Desktop Windows compilé, Linux
headless ; aucune nouvelle qualification GUI interactive ou globale Studio.

Par plateforme, C11 et Java FFM concordent sur216 configurations/1008 points :
72 coins,72 passages et72 départs isolés. Les 72 nouveaux cas concordent sur les
quatre ports C/Java Windows/Linux, compteurs et points bit à bit. Les contrôles
conservent refus, callbacks, limites, paramètres et libération du dernier owner.

![Propositions natives C et Java](endpoint-parity.png)

Bleu et orange : mêmes points natifs par C et Java ; gris : exclusion XY par
somme des rayons, réserves numériques non dessinées. Axes identiques, pose
réellement sélectionnée, compteurs mesurés. Image inspectée ; aucune commande
de mouvement publiée par cette comparaison.

## 4. Replays historiques et exécution indépendante

**149 comparaisons par plateforme,298 au total**, intégralement identiques hors
champs CPU explicites :108 replays / 768 arrivées,27 rapports de catalogue Ground/
96 arrivées, huit catalogues CBS bornés / 192 arrivées et six grands diagnostics.
États individuels, premières alertes, refus, ressources et audits physiques sont
conservés. Le vérificateur relit aussi les vrais rapports publiés de référence.
Les neuf refus locaux de foule et les refus distincts des grands catalogues
restent ouverts ; les huit grands optimums exacts CBS restent hors clôture.

Sur quatre captures, les préparations diagnostiques indépendantes passent de
48 à 50 routes sur 50. Les suivis isolés complets passent de 41 à 43, sans réussite
individuelle perdue ;84 suivis avant/après passent l'audit indépendant des sphères
balayées, états float, limites, repos et régions fines. Les sept suivis restants
refusent une commande (`noPath`) sur des plans courbes certifiés, sans quota
de préparation épuisé : ils restent des échecs à investiguer. Le résumé
exploratoire initial comptait incorrectement le statut de plan 0 comme un succès ;
les comptages retenus proviennent du comparatif corrigé et des sorties brutes.

Ces clients préparent de nouveaux ledgers diagnostiques et omettent explicitement
les autres pairs actifs. **Aucune reprise collective, relance de propriétaire,
échéance initiale ou publication Studio n'est qualifiée par ces 43 suivis.**

## 5. Coût, profils et limites de qualification

Les 72 anciens coins publics restent identiques. Les72 passages changent de route :
longueur géométrique des cordes représentées −0,571%, avec 54 à 58 contrôles de paire
supplémentaires, sous les mêmes plafonds. Ce compromis n'est pas un gain CPU.
Les 21 exécutables/entrées protégés de benchmarks sont identiques après lien,
drivers et arguments conservés : leurs qualifications datées restent applicables,
sans nouveau chrono ni couverture du nouveau proposant déduite de cette identité.

Callgrind sur une requête ordinaire à faits identiques :110 906 572 → 110 940 823
instructions (+0,031%). Les deux requêtes réparées changent de refus à succès :
399 978 139 → 115 049 099 et 396 141 546 → 216 234 553 instructions ; ces coûts ne constituent
pas une comparaison à résultat égal. Le total est lu dans le pied `totals`,
recoupé avec `Collected` ; la première extraction du champ `summary:0` est retenue
comme erreur d'analyse, sans refaire les captures.

[Flamegraph ciblé](flamegraph.svg) :49 Hz, DWARF 32 768 octets, 256 requêtes indépendantes
sur capture immuable, mêmes faits natifs à chaque appel, aucune pile inconnue
ni perte. La préparation des arêtes reste dominante ; le profil inclut aussi
l'amorçage Runner. Aucun gain CPU global ou exhaustivité des optimisations annoncé.

Trois unités de production passent compilation/revue stricte Clang 22. La fixture
conserve cinq diagnostics hérités, reproduits exactement avec la configuration
du dépôt sur la référence ; ARCH-001/LINT-002 restent ouverts. ASan/UBSan passent
sur les trois unités et la fixture instrumentées, liées aux dépendances inchangées
non instrumentées : contrôle partiel, pas une campagne sanitaire globale.

Prochaine action : isoler les refus de commande du suivi courbe, puis qualifier
la réparation face aux nouvelles occupations fixes avec ownership, invalidation
et publication atomique. Préserver toutes les réussites, les régions, permissions
et quotas cumulatifs ; une tentative par propriétaire, sans renouvellement caché.

## Rejeu

Depuis la racine : `python tools/test/development.py --scope stationary-guidance-public`
avec le build configuré et `--publication`, puis les scopes de consommateurs
indiqués dans les recettes retenues. La fixture permanente est
`native/tests/stationary_endpoint_fixture.h`. Les archives conservent sources,
politiques complètes, commandes, JUnit, captures, refus et profils, sans exécutables.

`python test/benchmarks/reports/ground-endpoint-visibility-20261019/verify.py`
vérifie chaque membre par taille/SHA-256, les assertions de qualification finie
et les 298 comparaisons aux rapports réels du lot `interval-neighbor-20261019`.
Les rapports WSL ont été écrits sous `/tmp`, puis copiés après terminaison.
