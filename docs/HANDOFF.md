# Reprendre RGN

Passation du **4 octobre 2026**. RGN compile sous Clang 22 Release ; SDK
installé C++/C/plugin et contrats de frontière validés dans le lot de migration.
La projection continue commune corrige les deux arrivées Recast à 1 800 pas
et l'escalier transformé : quatre replays originaux et neuf variantes passent.
Le rejeu historique sur b89937cf passe le build complet et **400/400 CTest Linux
x86_64** : 379 fonctionnels, 21 benchmarks dans la même campagne ; les 396 anciens
tests sont conservés avec leurs timeouts. Outillage : 142 exécutés / trois
ignorés ; Java FFM/Javadoc/publication locale passent. Les deux catalogues
archivés à 12 arrivent ; les deux cas à 24 restent au million de contrôles,
333/183 états. Une substitution isolée de l'objet CBS antérieur aux deux
captures reproduit exactement leurs métriques ; les écarts avec Windows ARM64
restent à expliquer, sans qualification globale d'architecture ou d'horloge.
[Rejeu complet daté b89937cf et limites](../test/benchmarks/reports/historical-replay-20261003/README.md).
GCC 13 compile seulement l'objet contrôleur modifié, sans qualification globale GCC.
[Projection, contre-exemples et rejeux](../test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 ; son résultat
20/21 (streaming 363,485 ms > 320) reste conservé. Le contrôle numérique
sensible au formatage est corrigé ; les mesures comparées manquantes et
les autres plateformes/configurations restent ouvertes.
[Contrôle numérique et refus conservés](../test/benchmarks/reports/numeric-default-format-20261002/README.md).
La suite Java FFM passe après
[correction du consommateur de formation](../test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
[Rapport, reproductions et limites](../test/benchmarks/reports/rgn-identity-20261002/README.md).
Le lot Studio du 3 octobre conserve le conflit natif catalogue pour l'admission
des autres affectations configurées : régression rouge avant, quatre cas occupés
verts après. Douze nouvelles scènes coordonnées / 36 arrivées et le catalogue
24/24 passent. Les huit graphes fins Volume dépassant leur quota vérifient un
refus explicite ; les quatre arrivées Volume choisissent le mode ordinaire.
Validations ciblées : 5/5, consommateurs historiques 5/5, Studio élargi 10/10,
coordination 35/35 avec Java/publication, benchmarks séparés 21/21. Ce lot ne
réannonce pas les 375 tests précédents comme une campagne globale actuelle.
[Cartes, avant/après et limites](../test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Les quatre chantiers PLAN-001 restent **partiels**.
CBS physique : choix de conflit sous contrat statique, borne commune,
complexité moteur 39 → 22 ; contrats CBS ciblés 10/10, élargis/Recast 17/17,
parité 35/35 et Java/publication validés. Phase temporelle isolée depuis (3/13),
préparation 125 → 11 : admission de sortie (5/5), matérialisation (3/1/4),
extrémités fixes (12), occupation/diagnostic sous contrat statique (8/3) et
capacité retenue (6), capture des indices sous contrat de valeur PMR (6) et
services de paires sous contrats premier contact/témoin, diagnostic (1),
enrichissement positif (2), départs (10), travail (4), arrivée (2), capacité
des nœuds (5), sous contrats consommés ; composition mémoire RAII stable (3),
pic PMR dans le framework. A11 intégré dans ce périmètre, ownership/verrou/budgets
conservés ; charges attribuées sur dix scènes, quatre originaux et six variantes
exactement reproduits sans instrumentation. Les huit cas à 24 restent refusés ;
aucun verdict de vitesse. [Mesures](../test/benchmarks/reports/cbs-work-profile-20261003/README.md).
Le comparatif des huit catalogues conserve 41 métriques
exactes et respecte les gardes existants. Le timeout Studio à deux workers
(5/6, Volume 240,02 s) reste conservé. L'isolation CTest du seul test Volume
qualifie ensuite ce scope à deux workers : 6/6, Volume 176 s, délais inchangés.
[Isolation et rejeu](../test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
[Phase actuelle et cinq catégories](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md) :
framework isolé 1/1, CBS 10/17, coordination 35 et Java, quatre catalogues
historiques exactement conservés. Studio 6/6 appartient au lot précédent. Les deux refus à 24 restent au million de contrôles ; le 400/400
global sur b89937cf précède cette extraction, aucune qualification globale actuelle.
Départs : 36 864 domaines finis, capacités de repos partagées avec la priorité,
charges/exclusions/annulation conservées ; binaires identiques après partage
final du prédicat. Le diagnostic optional prioritaire est ensuite corrigé sous
LINT-002 : lint strict propre sur deux unités, 10/35 et Java, catalogues et
comparatif contrôlé rejoués. Les binaires diffèrent ; aucun scan global actuel.
[Correction distincte et preuve](../test/benchmarks/reports/prepared-optional-return-20261003/README.md).
[Contrats et limites](../test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
[Phase temporelle](../test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie et périmètre actuel](../test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation et qualification actuelle](../test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes et qualification actuelle](../test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation, diagnostics et qualification actuelle](../test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue et qualification actuelle](../test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Indices et cinq catégories qualifiées](../test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et critères CBS](cbs_scalability.md).
Le garde partagé de ressources utilise des décimales exactes : hausse d'une
unité au-delà de 2^53 refusée, 142 tests d'outillage exécutés (trois ignorés),
52 logs CBS rejoués. Les métriques fonctionnelles restent des textes exacts ;
les mesures de timing ne sont pas relancées pour ce lot d'outillage.
[Garde et régression](../test/benchmarks/reports/resource-integer-guard-20261003/README.md).

## Lecture et source de vérité

1. [AGENTS.md](../AGENTS.md), [CODE_REVIEW.md](../CODE_REVIEW.md) et
   [convention.md](../convention.md) : règles permanentes et commits.
2. [tickets.md](../tickets.md) : les 11 tickets actifs ;
   [remaining.md](../remaining.md) : actions ; [debt.md](../debt.md) : diagnostics.
3. [Carte des frameworks](frameworks.md) et [architecture native](native_architecture.md) :
   contrats, propriétaires, implémentations et dépendances.
4. [Boucle de validation](../tools/test/DEVELOPMENT.md),
   [régressions contrôlées](../tools/test/NATIVE_REGRESSION.md) et
   [Studio](../tools/editor/README.md).

Un résultat daté qualifie son commit, sa configuration et ses scénarios, pas
tout le dépôt actuel. Une case ouverte peut être une validation manquante.
Les rapports négatifs sont conservés ; `budgetExceeded`, `noPath` et
`physics=not_simulated` ont des significations distinctes.

## État à reprendre

| Chantier | Acquis | Restant déterminant |
| --- | --- | --- |
| Congestion/réservations | Coûts, observations, horaires, reprise et actions Engine/C/Java/Studio | Combinaisons physiques et progression de foules contraintes ; neuf refus locaux Ground |
| Incrémental/champs | LPA*, D* Lite, graphes fins, champs retenus et copies indépendantes | Foules, latence froide, grands volumes et mémoire hors buffers |
| Formations/CBS | Formations mobiles, affectations alternatives, routes physiques et catalogues | Deux catalogues Volume 24 au quota ; fluidité et capacités mixtes |
| GPU | Vulkan Bellman–Ford matériel, parité CPU et refus explicites | Gain total non démontré ; build/réparation CPU, autres plateformes non qualifiées |

Campagne PLAN-001 antérieure à la migration : **62 scènes Studio / 236 arrivées** ; les cas mur Volume
et les deux catalogues à 12 auparavant refusés passent. Les matrices locales
Ground restent **18/27** et isolent l'avoidance sans trafic/réservations.
Les formations 20/28 passent **8/8**, mais le retour Volume 28 dure **104,65 s
simulées**, avec des arrêts. Ces ensembles mesurent des propriétés différentes.
[Dernières preuves](../test/benchmarks/reports/cbs-occupancy-20261002/README.md).

Priorité de travail : PLAN-001 un chantier à la fois, seul ; architecture
appliquée dans chaque lot. État au 4 octobre : Calcul du premier tick et recherche par route séparés sous contrats statiques, composition canonique et kernels d’objectif/repos partagés. Complexités catalogue 38 → 8, recherche par route 12, graine 6 et marge 1. Défaut numérique reproduit : une horloge grossière faisait sauter le premier tick à arrivée égale ; la graine rapide exige désormais une marge de précision dérivée du quantum/horloge/cap, sinon énumération paresseuse complète et payée depuis zéro. 18 432 substitutions/optima, 1 920 optima d’horloges grossières rouge avant/vert après, 3 780 domaines de couverture et limites numériques, refus/callbacks conservés. CBS 11/18, coordination 35/Java/publication, dix scènes Studio exactement identiques à la référence et 21+8 comparatifs contrôlés passent. Aucune allocation, identité ABI/mode public ou copie Java ajoutée. Les huit 24 restent au million, originaux 371/198 admissions ; aucune qualification globale ni gain CPU revendiqué. Deux politiques de témoins rejetées : entrée +19,85 %/+81,21 % de contrôles sur les 12 ; témoin centré −318/−205 contrôles mais +5 368 octets sur le retour transformé. Deux fois 5 184 contrats, 817 344 paires de racines exactes, cinq anciens consommateurs et dix scènes ; aucun 24 résolu. Main conserve 5 184 témoins et 144 préfixes budget/annulation, CBS 11/11 et lint strict. Provenance positive attribuée sur dix replays exactement identiques : originaux 24 aller/retour, 142 494/149 806 charges d’enrichissement, 29 629/14 650 bits nouveaux, 6 369/10 259 lus au moins une fois, 22 426/3 311 évincés sans lecture. 72 traces cache/admission/PMR exactes face au source inchangé, attribution vivante et isolation thread/session vérifiées (146 ledgers). Aucun gain prédit. Admission par observation du bloc essayée sous contrat et rejetée : deux 12 +6 035/+5 021 contrôles, quatre pics des 24 en hausse, aucun 24 résolu. Deux politiques passent chacune 76 368 requêtes physiques, cinq consommateurs et dix scènes conformes ; main conserve 73 prévisions sans anticipation (75 336 requêtes nouvelles), CBS 11/11 et lint strict. Prochaine action : rendre implicite la diagonale nulle des matrices de différences derrière un contrat de vue, kernels/charges/ordre exacts et valeurs int64 conservés. [Quatre catégories et refus](../test/benchmarks/reports/cbs-observed-enrichment-rejected-20261004/README.md). [Trois catégories et provenance](../test/benchmarks/reports/cbs-positive-reuse-profile-20261004/README.md). [Quatre catégories et refus](../test/benchmarks/reports/cbs-witness-rejected-20261004/README.md). [Cinq catégories et correction](../test/benchmarks/reports/cbs-departure-tick-safe-20261004/README.md). [Réduction et cache compact](../test/benchmarks/reports/cbs-overlap-compact-20261004/README.md). [Refus des bandes](../test/benchmarks/reports/cbs-band-reuse-rejected-20261004/README.md), [refus du scalaire](../test/benchmarks/reports/cbs-cached-support-rejected-20261004/README.md).
[Preuves courantes bornées](../test/benchmarks/reports/cbs-departure-tick-safe-20261004/README.md).
La référence b89937cf et ses 333/183 états en introduction sont historiques,
pas les compteurs actuels. La qualification courante couvre les scopes retenus,
sans nouveau rejeu global ni qualification des horloges Windows ARM64.

Conserver les services partagés, le contrat de préparation des nœuds et les
clés immuables après admission. Régression permanente au quota d’un nœud :
verte sur la production courante, rouge sur la précédente. Ne pas reprendre
l’évaluation différée rejetée : 24 nouveaux refus physiques aux quotas 2/3 et
mémoire supérieure, aucun candidat intégré.
[Refus conservés](../test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md).
Les autres essais rejetés et leurs limites restent dans
[les critères CBS](cbs_scalability.md). Streaming, Surface, physique, lint,
mémoire, foule et GPU restent dans le suivi actif ; aucun ticket clos par ce lot.

## Démarrer et construire

Prérequis : Git, Python compatible avec les scripts (Python 3.10+), CMake 3.26+,
compilateur C++20 et générateur compatible. Java : **JDK 25**, `JAVA_HOME` et
wrapper Gradle du dépôt. Les outils et builds sous `build/` sont locaux et
ignorés : un clone neuf ne les contient pas. Les builds natifs ne téléchargent
pas leurs dépendances ; consulter les prérequis graphiques de Studio. Un premier
lancement Gradle peut demander l'accès réseau pour sa distribution/dépendances.

Le checkout repris le 2 octobre ne contient pas l’ancien arbre Windows ni son
kit LLVM-MinGW ARM64. Il ne faut pas supposer ces chemins disponibles. La
validation RGN utilise Ubuntu x86_64, Clang 22, Ninja et JDK 25, sur une copie
temporaire Linux pour éviter le coût des lectures sous `/mnt/c`. Les rapports
terminés sont copiés dans le dépôt. Créer un arbre distinct par compilateur ;
**ne pas reconfigurer un arbre existant avec un autre compilateur**.
Le dépôt canonique et `origin` sont `https://github.com/Melon-Trick/RGN.git`.
[Identités et compatibilité](product_identity.md).

Pour un clone neuf, exemple headless avec les outils dans le PATH et un
compilateur déjà configuré dans le shell :

```sh
cmake --preset editor-headless -DCMAKE_BUILD_TYPE=Release -DRGN_NATIVE_BUILD_BENCHMARKS=ON
cmake --build build/Windows/editor-headless --config Release --target rgn.editor-report --parallel 4
python tools/test/development.py --scope cbs-bounds --build build/Windows/editor-headless --configuration Release --jobs 4
```

Remplacer `Windows` par `Linux` ou `Darwin` selon l'hôte. Le premier configure
choisit le compilateur/générateur de cet environnement ; conserver ce choix aux
builds suivants. Cet exemple prépare le CPU, pas Vulkan ni une certification
multiplateforme. Le backend optionnel exige des headers Vulkan au configure,
`RGN_NATIVE_ENABLE_VULKAN=ON` et un pilote matériel compatible ; voir
[configuration, sélection du pilote et limites](gpu_routing.md). Un GPU absent
ne doit jamais être remplacé silencieusement par CPU pour valider son profil.

Studio graphique, depuis la racine : `./tools/editor/run.sh` ou
`.\tools\editor\run.ps1`. Fermer le GUI Windows avant de remplacer son exécutable.
Le [lanceur headless](../tools/editor/headless.py) n'ouvre aucune fenêtre :

```sh
python tools/editor/headless.py --all
```

## Valider sans reconstruire tout le projet

La copie WSL du 3 octobre est `/tmp/rgn-validation-20261003`, build Clang 22
Release `build/Linux/clang-dev`, source `c738208c`. Un cache local ignoré
`build/rgn-validation-20261003.tar.gz` conserve sources et build avec timestamps ;
son hash et son inventaire vérifiés sont dans
`build/rgn-validation-20261003-cache.json`. S'il faut le restaurer, conserver
exactement ce chemin Linux et vérifier le HEAD/configuration avant campagne.
Les rapports historiques et sorties Gradle sont exclus du cache : les preuves
versionnées restent dans le dépôt. Les binaires de référence sont aussi retenus
localement sous `build/rgn-cbs-reference-303b88e3` et
`build/rgn-cbs-preview-reference-a91a4d0c`. Ces caches facilitent la reprise ;
ils ne qualifient aucun scénario supplémentaire.

Sur l'arbre Windows existant, depuis la racine :

```sh
python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-variants --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-maps --build build/Windows/native-dev --jobs 2
python tools/test/development.py --scope cbs-scale --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination --build build/Windows/native-dev --jobs 4
```

`cbs-bounds` : dix contrats rapides, sans Java. `coordination` ajoute les contrats
Engine/ABI et Java FFM, Spotless/Javadoc via Gradle `nativeTest` ; inutile de
recompiler Java avec un second runner. `--plan` affiche la sélection sans exécuter.
Compléter selon la modification par `formation-routing`, `formation-scale`,
`incremental-scale`, `compute-gpu`, les anciens benchmarks et les mesures
alternées du framework. Les [scopes documentés](../tools/test/DEVELOPMENT.md)
précisent leurs limites ; un profil vert ne remplace pas la campagne complète.

Ne pas lancer en parallèle les campagnes temporelles et les gros builds.
Sous WSL, écrire les sorties vivantes dans `/tmp`, puis copier les rapports
terminés. Les anomalies historiques WSL restent REG-002. Il n'y a pas besoin
de droits administrateur pour la boucle locale déjà configurée.

## Reproduire les échecs ouverts

Les scènes et rapports à 24 sont versionnés dans
[`evidence.zip`](../test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip),
avec hashes dans le manifeste voisin. Extraire dans un **nouveau répertoire** :

```sh
python -m zipfile -e test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip build/handoff-cbs-evidence
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-False/scene.json build/handoff-cbs-forward.json 1800
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-True/scene.json build/handoff-cbs-return.json 1800
```

Importer ces mêmes `scene.json` dans Studio pour la visualisation. Examiner
`navigation`, `reservations.catalog_result` et les audits ; le code de sortie
seul ne prouve pas l'arrivée de tous les agents. Résultat retenu : statut
`budgetExceeded`, 1 000 000 contrôles dans les deux sens. Une limite augmentée
peut servir à diagnostiquer, jamais à remplacer le verdict de référence.

Matrice de foule complète, attendue en échec tant que les neuf cas persistent :

```sh
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-crowd --unique-run
```

[Catalogue, transformations et oracle](../tools/editor/tests/CROWD_MATRIX.md).
`editor-crowd-diverse` ne sélectionne que les cas déjà réussis : son passage
n'est pas un 27/27. Garder le rejeu initial, puis varier ordre, échelle,
transformations, corps, dynamique et topologie pour tout correctif générique.

## Où intervenir

| Responsabilité | Point d'entrée |
| --- | --- |
| Frontière de recherche CBS, quotas et ordre | [reservation_cbs_search.h](../native/internal/rgn/motion/control/reservation_cbs_search.h) |
| Domaines de routes/délais, bornes et partitions | [reservation_cbs_relative_domain.h](../native/internal/rgn/motion/control/reservation_cbs_relative_domain.h) |
| Pression d'occupation des alternatives | [contrat](../native/internal/rgn/engine/session/reservation_route_occupancy.h), [implémentation](../native/src/engine/session/navigation_reservation_occupancy.cpp) |
| Consommateurs Engine et Studio | [catalogue Engine](../native/src/engine/session/navigation_service_reservation_catalog.cpp), [catalogue Studio](../tools/editor/src/runner_reservation_catalog.cpp) |
| Régressions de composition | [coordination_variants.py](../tools/editor/tests/coordination_variants.py), [formation_routing.py](../tools/editor/tests/formation_routing.py) |
| Frameworks, ABI et Java | [carte](frameworks.md), [transport C](../native/src/ffi/readme.md), [SDK Java](../bindings/java/README.md), [matrice de parité](extensibility_audit.md) |

## Garde-fous de reprise

- `git status --short`, `git diff`, `git log -5` avant toute modification.
  À la préparation de cette passation, plusieurs fichiers natifs apparaissent
  modifiés sans diff textuel ; ne pas les normaliser ni les indexer en masse.
- `tools/editor/examples/port-montagne-2.json` est une scène personnelle non
  suivie, laissée intacte. Elle ne part pas dans un clone ; transmettre séparément
  si nécessaire. Les scènes de reproduction requises sont dans les preuves suivies.
- `main` uniquement, petits commits `[PLAN-001] fix: ...` ou ticket propriétaire.
  Ne pas ajouter les worktrees de référence sous `build/` aux racines VCS de l'IDE.
  Contrôle : `python tools/lint/check_ide_vcs.py`.
- Ne pas modifier `test/integrations/foxglove`. Garder Java indépendant des hôtes.
- Java : qualifications de types par package uniquement dans les imports,
  noms simples dans signatures, méthodes et Javadoc. Le garde
  `tools/lint/check_java_imports.py` est inclus dans CTest et les scopes Java.
  [Preuve](../test/benchmarks/reports/java-import-style-20261002/README.md).
- Les règles de lint sont dans le [README](../README.md#build)
  et l'[audit de duplication](../tools/lint/DUPLICATION.md). CLion est optionnel ;
  l'index MCP n'est pas un oracle sémantique. Aucun « zéro warning/duplication »
  global n'est établi : LINT-002 et ARCH-001 restent ouverts.
- Après une modification : anciens contrats, reproduction rouge/verte, variations,
  lint du périmètre et mesures appropriées. Mettre à jour les entrées existantes
  du suivi, conserver les preuves négatives ; ne plus empiler des checkpoints.

Cette passation vérifie les documents, leurs liens et la sélection des commandes.
Elle ne constitue ni un nouveau test complet sur machine vierge, ni la fermeture
des bugs listés. Le [rapport de consolidation](../test/benchmarks/reports/handoff-20261002/README.md)
délimite exactement les contrôles exécutés.
