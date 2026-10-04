# CBS : blocs négatifs conservateurs rejetés

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `105d12f8`.
Prototype isolé : certificats de clearance par blocs64, sans racines/quotients
approximatifs, sur les endpoints et boxes originaux. Le complément de l’union
des chevauchements possibles de feuilles est sûr ; les autres bits restent
inconnus. Consommation après deux observations clear par clé, sans état de
cache/PMR ajouté. Aucun code de ce prototype intégré : l’aller12 perd sa solution.

## Cinq catégories

1. **Sûreté géométrique** : deux politiques, chacune **1 460 blocs / 49 922
   départs**, **24 310 exclusions sûres**, **345 913 contrôles payés**.
   Index continu complet et trajectoires matérialisées/leaf indépendant concordent.
   Scales0,001/1/10000, origines0/1024,4/9/21 points non uniformes, deux seeds,
   holds ON/OFF, deux orientations, quantums0,0625/0,375, cinq blocs complets/
   partiels0/64/128/192. Tangences autour du rayon à trois échelles supplémentaires,
   bandes disjointes, borne last0/7/31/48/63. Cas séparé non vide exige64 bits
   négatifs ; politique all-clear invalide rejetée sur une vraie collision.
2. **Contrôles et ownership** : chacune **432 préfixes** budget/annulation,
   mask complet seulement après toutes les charges ; refus sans mask partiel.
   Lecture empruntée réutilisant endpoints/boxes/split originaux, sans géométrie
   copiée ni PMR supplémentaire, leases d’index libérés. Charge par nœud et
   comparaison binaire temporelle ; pas de crédits ou guesses gratuits.
3. **Consommateur physique et rejet** : deux replays Studio12, aller/retour,
   mêmes scènes/quotas. Aller **704 224 →1 000 000**, **12 →0 arrivées**, 907→702
   états. Retour **163 975 →164 550** (+575), mêmes routes/arrivées/53 états.
   Scratch3319424→3202232/2816944→2816944. Le coût d’anticipation ne s’amortit
   pas dans ce screen ; pas de campagne24 ou timing CPU après ce rejet.
4. **Régressions natives retenues et anciens lots** : main garde le cache
   ordinaire : **324 configurations /125 712 demandes**, capacité0/1/4096,
   échelles/repères/origines/quantums/ordres/swap/common shift, oracle physique
   partagé. Deux clear n’effacent pas un conflit inconnu dans le même bloc ;
   budget exact du miss ordinaire, refus d’un inconnu propagé puis retry réel,
   ancien clear conservé et PMR libéré. **CBS11/11** final. Bibliothèque/runner
   de production et20 benchmarks **bit-identiques** à105d12f8 : anciennes preuves
   Recast18/coordination35/Java/Studio10/huit catalogues/comparatif navigation-engine
   rattachées par identité, sans les réannoncer comme nouveaux runs. **20/21**
   absolus conservés, streaming inchangé en échec/inconclusif.
5. **Architecture/conventions** : contrats expérimentaux de hiérarchie,
   clearance et observation, adaptateur emprunté, implémentation/composition
   distinctes ; cache propriétaire de la fusion des seuls masks complets.
   Prototype rejeté ; aucune unité inutilisée entrée en production. Tests retenus
   séparés en requête commune/ordre/capacité/clocks/campagne, helpers1 à8.
   Lint strict main2/2, imports Java/RGN/IDE/diff passent. Complexité seuil0 est
   un inventaire, pas un garde ; aucune qualification de lint globale du prototype.
   Aucun nouveau mode/ABI/Java, source retiré ou dossier devenu vide.

![Scratch natif des deux cas](resources.png)

Vert : scratch plus bas ou égal en octets. L’aller sans solution et le retour
plus coûteux font rejeter l’essai malgré ces deux gardes mémoire. Hôte
`not_simulated`, pas de gain CPU ni de progression24 revendiqués.

## Argument et limites

Les endpoints partagés sont non décroissants en tick (fin held constante).
Pour chaque paire de ranges, les deux inégalités de chevauchement temporel
définissent une plage de ticks possibles. Les comparaisons utilisent exactement
l’arithmétique d’endpoint du solver ; aucun arrondi de division ne retire un tick.
Boxes conservatrices inchangées et descente partagée couvrent toutes les feuilles,
y compris le hold initial de l’agent retardé, l’autre départ normalisé étant zéro.
Une union de possibilités peut contenir des ticks sûrs ; elle ne certifie pas un
contact. Son complément seul certifie la clearance. Radius/clock/indices admis,
quantum positif fini et base+last≤INT64_MAX/4, last≤63. Les tests finis complètent
ces préconditions sans prouver l’amortissement sur des lecteurs futurs.
L’observation après deux clear compte l’état connu de la clé, jamais une identité
de scène/coordonnée/agent. Cette politique coûte trop dans les cas screened.

PLAN-001/ARCH-001/REG-002 restent ouverts, les huit24 de main encore refusés au
million. Prochaine action : mesurer recherches/réutilisations du cache de bandes
et comparer une recherche indexée sous contrat, comparaisons/déplacements payés,
PMR et kernel physique conservés. Ne pas réessayer ce screen inchangé.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25 ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL HEAD c738208ce6e18a2b83eb3d1b52e892d73479ad5f vérifié ; main105d12f8
et ses sources/binaire inchangés durant l’essai. Main ne change que les tests
et le suivi ; lourds .a/.o/ELF sous Linux/tmp. Rejouer les producteurs sur105d12f8
en adaptant les chemins et en réutilisant le build. Prototypes séparés du
final-source (tests retenus), source/générateurs/oracles/callbacks, scènes/logs,
XML, gardes et preuves d’identité dans [evidence.zip](evidence.zip) :
**98 entrées**, **422807 octets**, SHA-256
`5c4538ddadc0357e5cbe350ef451b717b1044cffce642d067ea326410f78f000`. Archive relue ; [manifest](manifest.json),
[résultats](summary.json), [gardes](guards.json).
