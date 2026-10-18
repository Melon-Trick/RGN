# Passages étroits du guidage Ground stationnaire

Lot du 18 octobre 2026, parent `4f332f09`. Ce lot ne ferme aucun ticket ni
aucune obligation globale de Ground. Les cinq catégories ci-dessous qualifient
uniquement leurs contrats, configurations et scènes conservées.

## Cause et contrat

Deux occupations fixes peuvent laisser le départ et le but libres tout en cachant
tous les coins du graphe initial depuis le départ. La régression minimale refuse
sur le parent ; une sortie supplémentaire permet un détour entièrement certifié.
Les coordonnées de cette reproduction restent dans les tests.

Les patterns stateless proposent via `StationarySeedSink` ; un collecteur partagé
contrôle exécution, séparation native, terrain et admission. Le registre central
compose les coins, puis les médianes et sorties de paires proches uniquement après
`noPath`. Les deux graphes restent finis et incomplets. Le premier est libéré avant
le second ; les expansions consommées sont déduites du quota commun. Les contrôles
de paires et l’échéance absolue restent cumulatifs, sans hausse des défauts.

Pour B obstacles, V₁≤4B+2, V₂≤4B+3B(B−1)/2+2 : préparation dense
O((V₁²+V₂²)B) hors callbacks terrain/recherche, stockage simultané
O(max(V₁+E₁,V₂+E₂)), sous les mêmes limites de nœuds/arcs/ledger. Cette extension
augmente la couverture ; elle n’est pas présentée comme une optimisation CPU.
La borne de sortie est calculée par les cardinalités du registre natif, en O(K)
pour K patterns et O(1) scratch, sans overflow. C et Java consomment ce contrat :
ABI 1.131, 561 exports, aucune formule de graphe recopiée dans Java.

## Cinq catégories de validation

1. **Géométrie** : régression rouge conservée ; 72 variantes de passage étroit
   (trois recherches, trois échelles, quatre rotations, deux ordres) et les
   216 anciens détours passent. Oracle continu indépendant et endpoints exacts.
2. **Quotas et publication** : plafond exact d’expansions et refus à une unité
   de moins, quota de paires diminué, sorties span/Path identiques, refus tardifs
   sur annulation/révision ; aucun préfixe ni payload retenu après refus.
3. **C++/C/Java** : 144 cas C11/FFM et coordonnées float32 identiques sur
   Windows/Linux,
   dont 360 points pour les passages étroits. Les 72 anciennes lignes C sont
   inchangées. `check`, Javadoc, imports, FFM et publication passent.
4. **Consommateurs** : 57 contrats Windows et 57 Linux passent, dont Recast et Studio ;
   72 rejeux historiques conservent tous les faits natifs et audits. Les six
   grandes scènes restent sûres : cinq sont identiques ; mode9 tourné passe de
   26 à 40 fins observées, sans perte individuelle. Il reste 24 non terminés et
   le verdict natif `failed`. Le checkpoint mémoire y passe de 99 612 à
   250 024 octets ; ce n’est ni un pic transitoire complet ni du RSS.
5. **Compilateurs et mesures** : Clang et ASan/UBSan partiels passent chacun
   douze étapes sur six unités et deux contrats. Les autres objets restent
   non instrumentés. Deux tentatives initiales arrêtées sur un compile DB non
   régénéré et la revue stricte refusée pour deux inclusions sont conservées.
   La revue stricte finale passe sur les quatre unités. Après correction des
   inclusions, les quatre objets recompilés sont byte-identiques et 15 contrats
   finaux passent sur chaque plateforme ; Java n’est pas répété pour ces seules
   inclusions. Les 21 exécutables de benchmarks sont identiques au parent
   reconstruit aux mêmes options : leurs contrats absolus sont réutilisés par
   identité, sans nouvelle mesure temporelle ni revendication de vitesse.

Les deux profils finaux utilisent `cpu-clock:u`, 99 Hz, DWARF 65 528 octets,
1 024 pages de tampon et AIO4. Chaque run conserve tous les faits natifs hors
les six chemins de durées explicitement exclus. Aucune perte ni symbole inconnu
n’est signalé. Les flammes SVG et leur raster ont été inspectés. Les cadres sont
inclusifs et se chevauchent ; leurs pourcentages ne s’additionnent pas.

| Cas | `improveStops` | `forecastIntentActor` | `StationaryGuidanceSupport` | `buildArcs` |
| --- | ---: | ---: | ---: | ---: |
| Mode1 inversé | 44,78 % | 28,16 % | 19,73 % | 0,105 % |
| Mode9 tourné | 43,02 % | 26,56 % | 14,10 % | 0,146 % |

Ce sont des attributions échantillonnées, sans comparaison de vitesse. Les
symboles absents peuvent être inlinés ou simplement non échantillonnés. Les
captures à 249 Hz puis 99 Hz avec 512 pages ont perdu respectivement un et dix
blocs ; elles restent conservées et ne servent pas à une qualification temporelle.
Le préflight à 2 048 pages a été refusé par le noyau, celui à 1 024 a passé ;
aucun réglage système n’a été modifié. Aucun budget du produit n’a été changé.

| Scène64 / lissage | Fins observées avant → après, Windows et Linux |
| --- | ---: |
| Mode1 original | 64 → 64 |
| Mode1 tourné | 44 → 44 |
| Mode1 inversé | 44 → 44 |
| Mode9 original | 64 → 64 |
| Mode9 tourné | 26 → 40 |
| Mode9 inversé | 64 → 64 |

Tous ces verdicts restent `failed`. Les fins observées ne remplacent pas les
événements d’arrivée natifs : le cas amélioré garde ses seize événements.
Les cinq replays Linux strictement identiques réutilisent leur audit antérieur
uniquement après égalité de **tous** les faits natifs, traces complètes comprises,
et identité des scènes. Le cas changé est audité à nouveau ; Windows audite les
six cas et les 72 rejeux historiques.

![Propositions natives C11 et Java FFM](parity.png)

Bleu : points C11 ; croix orange : points FFM superposés. Même échelle sur les
trois recherches ; seuls les waypoints natifs sont tracés, sans simulation de corps.

## Limites conservées

L’API propose une route, sans autorité pour commander ou certifier une arrivée.
Studio exige permission explicite, corps au repos exact, support physique retenu
et publication atomique. Les refus de coûts/directions non représentés, les
capsules lentes, les occupations changeantes, les combinaisons corporelles et
la physique hôte restent ouverts. Aucune qualification universelle, session GUI
globale, amélioration CPU ou baisse de RSS n’est revendiquée.

## Rejouer les contrats

Depuis la racine, après extraction de l’archive dans `build/` :

```text
python tools/test/development.py --scope stationary-narrow --policy build/stationary-narrow-passages-20261018/policy.json --build build/Windows/editor --configuration Release --publication
python tools/test/development.py --scope stationary-narrow-linux --policy build/stationary-narrow-passages-20261018/policy.json --build build/Linux/editor-headless --configuration Release --publication
```

Réutiliser les arbres configurés et JDK25 selon `tools/test/DEVELOPMENT.md`.
Le délai du pilote Linux initial était 3 600 s pour la régénération CMake ; les
timeouts CTest, les quotas des scènes et les défauts/baseline164 restent inchangés.
Les commandes exactes, outils et logs sont dans l’archive. Les scripts de campagne
locaux attendent les archives préalables documentées dans les rapports parents ;
chaque scène courante est aussi retenue avec son rapport. Le binaire Studio est
compilé, sans qualification GUI interactive. Windows/Linux qualifiés ici sont x86_64.

Archive vérifiée : [validation.tar.xz](validation.tar.xz), **22 677 812 octets**, SHA-256 `8499e09f93e18cf665b930d33e9c17dae2deeec53f560bdf5ed724ee6ff151c7`. Les **472 entrées** ont été relues contre leur manifeste. Objets, exécutables et `perf.data` restent hors Git ; chemins et SHA des données brutes sont conservés. [Qualification structurée](qualification.json).
