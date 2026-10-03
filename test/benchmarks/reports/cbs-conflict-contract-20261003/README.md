# CBS physique : contrat de sélection et admission commune

Revue du **3 octobre 2026**, ARCH-001 / PLAN-001. Référence :
`303b88e3c4c26cb01c4ae0451100dacbf327e77f`. Linux x86_64 WSL Ubuntu,
Clang 22 Release/libstdc++ 13, JDK 25 ; Ground, avoidance, Studio/Jolt et
benchmarks activés, Vulkan/laboratoire/profiling désactivés.

## Contrats et responsabilités

Le moteur best-first choisissait directement le premier conflit. Une autre
politique aurait exigé de modifier cette boucle, qui possède admission, quotas,
déduplication, ordre de frontière et publication du résultat. Cette politique
est maintenant composée par `ReservationCbsScheduler`, derrière le concept
privé `ReservationCbsConflictSelector`. Le moteur ne dépend que de ce contrat.

`motion/control/cbs/first_conflict.h` contient l'implémentation statique sans état.
Elle conserve strictement l'ordre historique et emprunte les options et le
prédicat de collision. Ce prédicat conserve certificats, témoins, annulation,
contrôle de travail et caches ; aucun callback alloué ni dispatch virtuel ajouté.
Un résultat vide exige l'absence certifiée de tout conflit. Un témoin à l'instant
zéro reste un conflit. Les domaines relatif et général partagent cette composition.

La validation de la borne était aussi répétée pour racine et enfants. Le helper
commun `assignCbsLowerBound` rejette une estimation absente, non finie ou inférieure
au coût courant avant admission. Les domaines gardent leurs algorithmes de borne
et leurs partitions ; les statuts et l'objectif ne changent pas.

```mermaid
flowchart LR
    Clients[Engine / C / Java / Studio] --> Composition[ReservationCbsScheduler]
    Composition --> Search[Moteur CBS partagé]
    Composition --> First[Premier conflit statique]
    Search --> Contract[Contrat de sélection]
    First -. satisfait .-> Contract
    Search --> Bound[Admission commune des bornes]
    Search --> Domains[Contrats des domaines relatif / général]
    Contract --> Context[Certificats / budgets / annulation empruntés]
    Domains --> Context
```

Cette frontière est interne, avec un seul comportement livré. Aucun nouvel ID,
champ ABI, mode public, algorithme Java ou fallback n'est ajouté. Un futur mode
public exige toujours son inscription et la parité C++/C/Java/Studio. La sélection
MAPF topologique, ses portails et holds ont une autre sémantique ; elle n'est pas
fusionnée avec les conflits de trajectoires physiques.

## Tests et revue

- **128 substitutions** : première et dernière paire certifiée, pour chacun des
  64 graphes à quatre participants. L'oracle indépendant énumère **16 384**
  combinaisons de départ ; optimum exact sur 56 graphes, refus des huit autres.
  Fenêtres bornées, trous unaires et deux quanta temporels sont variés.
- Certificats : ordre/arrêt au premier conflit, zéro comme instant valide,
  options empruntées inchangées, toutes les paires avant résultat vide,
  participant unique et propagation de l'annulation.
- Admission : borne absente, NaN, infini et borne sous le coût refusés avant
  toute admission ; borne égale au coût admise une fois. Contrat incompatible
  refusé par `static_assert`.
- Caractérisation CBS ciblée : **10/10 avant et après**. Les oracles physiques
  historiques d'optimalité et les consommateurs Engine/Studio sont conservés.
- CBS élargi : **17/17**, dont Dungeon/Undulating, routes fixes et catalogues
  2/4/8/16, avec les variantes existantes de monde et direction.
- Parité finale : **35/35 CTest**, Gradle FFM `nativeTest`, Spotless, Javadoc
  et publication Maven locale réussis.
- Studio final isolé (`--jobs 1`) : **6/6**, douze scènes / 36 arrivées,
  huit refus de capacité explicites et contrats de formation historiques.
  Volume prend **189,92 s**, formations **73,05 s**. Le premier rejeu final
  à deux workers reste **5/6**, Volume interrompu à **240,02 s**, formations
  à **148,97 s**. Les trois premières scènes Volume avaient leurs arrivées.
  L'isolation du test coûteux reste une correction d'ordonnancement à valider,
  sans modifier les scènes, résolutions, quotas ni la limite de 240 s.
- Clang-tidy strict : production et contrat de test propres. Deux simplifications
  booléennes du nouveau test ont été corrigées ; le premier refus reste archivé.

Inventaire cognitif Clang-tidy 22 à seuil zéro, utilisé pour mesurer et non comme
garde : moteur **39 → 22**, sélection **6**, admission de borne **3**. Les deux
nouveaux helpers et le moteur sont sous la cible de 25. La préparation native
`ReservationCbsScheduler::preview` reste à **125**, inchangée dans cet inventaire ;
elle exige une tranche supplémentaire de capture/admission/services/publication,
avec ownership emprunté et budgets conservés. Ce constat est suivi sous A11 et
les deux tickets, sans nouvelle suppression de lint ni certification globale.

## Rejeu et portée

```sh
python tools/test/development.py --scope cbs-bounds --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope cbs-scale --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope coordination --build build/Linux/clang-dev --configuration Release --jobs 2 --publication
python tools/test/development.py --scope coordination-maps --build build/Linux/clang-dev --configuration Release --jobs 1
```

## Mesures comparées et conservation

Le framework de régression existant compare les binaires référence/candidat,
en huit rondes alternées avec warmup et contrôle de référence. Les huit
catalogues physiques historiques, 2/16/64/128 participants dans les deux sens,
conservent **41 métriques exactes**, dont admissions, contrôles, pic mémoire et
digest du stdout complet. Le garde commun reste **10 % / 5 ms**, inchangé.

| Mesure | Référence médiane | Candidat médiane | Contrôle référence | Résultat |
| --- | ---: | ---: | ---: | --- |
| Processus avec adaptateur | 1 822,46 ms | 1 899,37 ms | 1 891,96 ms | +4,22 %, garde et contrôles conformes |
| Binaire natif, lancement inclus | 1 740,30 ms | 1 814,57 ms | 1 814,32 ms | +4,27 %, garde et contrôles conformes |

Les écarts absolus médians natifs sont 229,96 / 265,07 ms : cette mesure
bornée ne démontre ni accélération ni absence de surcoût. Les 21 benchmarks
historiques ne sont pas requalifiés par ce comparatif ; leurs refus précédents
restent sous REG-002. Aucun seuil n'est assoupli.

[Archive des preuves](evidence.zip), [manifest SHA-256](manifest.json) :
**247 entrées**, 3 052 653 octets, archive
`dd77ebe1f576d3830f56379f97a6a12637a493e45624464a11e999ba3e19954b`.
Elle conserve les six sources finales normalisées UTF-8/LF et leurs hashes,
les deux sources de référence, le binaire de catalogue de référence, les
reçus/CTest/XML/Gradle, configurations, producteurs, inventaires cognitifs,
premier refus de style et timeout Studio. `studio-raw/index.json` identifie
les trois sorties finales isolées ; les sorties Volume intermédiaires restent
distinctes. Les reçus `selection-*` précèdent l'extraction commune des bornes ;
`boundary-*` la qualifient, et `boundary-maps-final` conserve le refus parallèle.
Le manifeste et l'intégrité de l'archive sont vérifiés après création ; les
sources finales archivées correspondent exactement aux sources compilées.

Les catalogues Studio à 24 agents, les neuf blocages locaux Ground, la fluidité
à 28 agents, les contacts hôtes et la qualification des autres plateformes
restent ouverts. Un catalogue fini et une campagne finie ne certifient pas
toutes les situations ; les refus de budget gardent leur signification.
