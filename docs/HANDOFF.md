# Reprendre RGN

Passation du **14 octobre 2026**. RGN compile sous Clang 22 Release ; SDK
installé C++/C/plugin et contrats de frontière validés dans le lot de migration.
Transport CBS Java : propriétaire et six packages consommateurs déclarés,
13 gardes et bindings7/7, FFM/publication locale passent.
[Périmètre Java](../test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Qualification automatisée Studio actuelle : 102/102 tests enregistrés et 24/24 scènes du catalogue sous Windows GCC13 Release, sans échec/skip ni seuil modifié. Interface/modèles, acteurs/dynamiques, foules, formations/coordination, CBS et budgets rejoués ; JUnit et rapports natifs complets conservés. Aucun contrôle interactif GUI ni moteur physique hôte externe ; les huit grands exacts restent un objectif distinct au quota historique.
[Suite Studio actuelle](../test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md). La frontière du panneau CBS reste
qualifiée dans son [périmètre](../test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).
CBS livré, ABI1.125 : budget fixe conservé et croissance automatique sous durée/mémoire utilisateur, C++/C/Java/Studio sous contrats partagés. CBS ciblé5/5, bornes21/21, CBS/Recast24/24, Studio22/22, bindings7/7, FFM/publication et outillage155 passent ; échéance binary64 rouge/verte GCC/Clang UBSan. Quatre nouvelles scènes automatiques : huit arrivées. Dix grands bornés/216 arrivées restent la référence datée. Fixtures historiques remises sous contrat complet fixe : six gardes de composition, trois retours/72 arrivées sur candidat et référence indépendante, campagne de généralisation ; [preuve et échec conservé](../test/benchmarks/reports/studio-cbs-budget-fixtures-20261013/README.md). Huit grands exacts à1s/64Mio : huit échéances,17,78–20,57M unités et14,58–16,60Mio de recherche ; deux grands aperçus bornés admis, aucun pas simulé dans cette campagne. À5s/64Mio : huit échéances,69,70–87,40M unités et40,11–57,20Mio ; augmenter la durée seule reste insuffisant dans cet essai. [Budget dynamique, cinq catégories et limites](../test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md). Quotas initiaux1M/4096/64Mio inchangés ; aucune clôture des huit exacts ou qualification globale. Préparation et CBS restent distincts : la durée nouvelle démarre après les routes, contrôle coopératif. Audit de boucles via piles DWARF32K et sondes : pression partagée corrigée,99,25–99,35% de clipping supprimé sur trois catalogues, rapports/ressources identiques ; mixte29,149→27,903s,−4,3%, contrôle stable. Coordination40/Recast24 et FFM/publication passent. [Cinq catégories et carte de boucles](../test/benchmarks/reports/spatial-pressure-loops-20261012/README.md). Kernel de rangées clearance qualifié : projection/norme partagées inline, carré de seuil local et repli arrondi exact ; 79–80% de racines supprimées,235,4M projections et distances retirées sur le mixte, ressources/rapports identiques. Préparation25,286→20,479s,−19,0%, échauffement/huit triplets et contrôle stable ; Volume10/CBS-Recast24/mouvement-Studio12 et FFM passent. [Cinq catégories, refus conservés et vrais profils](../test/benchmarks/reports/clearance-inline-row-kernel-20261013/README.md). Sampling corrigé sous contrat de segment immuable : dérivée brute unique, tangente normalisée séparée ; 216,12→72,04M évaluations sur le mixte, samples/rapports/ressources identiques. GCC/Clang480k samples,6240 propriétés, mouvement-Studio12/CBS-Recast24 et FFM passent ; 18,698→18,360s,−1,8%, huit triplets et contrôle stable. [Cinq catégories et profils](../test/benchmarks/reports/trajectory-derivative-reuse-20261013/README.md). Sélections sans conflit réutilisées entre passes sous politique substituable et cycle de vie explicite :1 552 octets bornés, zéro heap, identité route/départ et remise à zéro après normalisation ;9 étendues/12 532 paires, trois substitutions dont une non copiable, GCC/Clang UBSan et fautes rouges. Borné24 :547 194→514 768 unités (−5,93%), mêmes routes/objectif/pic PMR ;12 :126 192→125 154. Mixte exact :706→822 admissions au même1M, mais huit exacts originaux restent refusés. CBS21/Recast24/coordination40/FFM,72 anciens retours et généralisation8 passent. Timing29,61→29,47ms avec huit triplets et contrôle stable :non-régression, aucun gain CPU établi. La composition finale conserve707 sections exécutables et les trois rapports hors temps. [Politiques, profils et limites](../test/benchmarks/reports/cbs-pass-clear-reuse-20261013/README.md). Arrondis spatiaux : prototype à7,73–12,29% d’appels en moins rejeté, médianes29,14→29,42ms avec contrôle30,14ms ; aucun gain CPU établi, production conservée. Nouveaux oracles200 112 écarts/4 modes FENV, GCC/Clang UBSan, zéros signés Windows et fautes rouges ; noyau restauré/recompilé CBS21/21. Trois cartes et huit exacts du prototype gardent tous les champs hors temps ; aucun nouveau progrès/arrivée. [Tests, rejet et vrais profils](../test/benchmarks/reports/cbs-spatial-rounding-guard-20261013/README.md). Kernel de voisins flottants partagé : ports +0/+∞, normales binary64 par mot encodé, frontières/flags/errno via bibliothèque ; ancien header retiré, aucune duplication, allocation ou configuration ajoutée. 800 432 voisins et 200 112 écarts sous quatre FENV, GCC/Clang UBSan, huit fautes rouges et replis passent. Trois cartes : 35,12–42,17 % d’appels instrumentés en moins, mêmes champs hors temps/pics PMR ; huit exacts restent refusés au quota historique. Recherche bornée à 24 : 23.0908→20.9149 ms (−9.42 %), huit triplets et contrôle stable ; préparation hors mesure. CBS21/Recast24/coordination40/FFM-publication, 72 anciens retours, généralisation8 et budget5 passent ; palier 192 arrivées rejoué. Anciennes familles hors CBS : 21 contrats et 21 comparaisons à contrôles passent, workloads/seuils conservés, résultats et ressources comparés ; aucune qualification native-all complète. Piles générales relues : pression/clearance/sampling et filtre Volume restent des coûts à instrumenter. [Cinq catégories, contrats et vrais profils](../test/benchmarks/reports/cbs-upward-float-step-20261013/README.md). Palier réaliste qualifié : huit catalogues à 24 agents, mode borné facteur 1,25, échéance CBS configurée 1 s/64 Mio ; 192 arrivées, oracle balayé, paramètres consommés et PMR validés. [Cinq catégories et limites](../test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md). Préparation séparée, moteur physique externe non qualifié, optimums exacts distincts et refus conservés. Relevé général retenu : prototype de projection/norme clearance rejeté, 4,81M appels retirés mais gain faible face au contrôle ; production restaurée. Gardes indépendants600020 bits/FENV/errno sous quatre modes, GCC/Clang UBSan, quatre fautes rouges et Volume10/10 passent. Piles complètes de préparation : incrémental16,53%, clearance14,46%, sampling14,15%, pression7,59% inclusifs recouvrants ; tas5,18% propre, CBS0,20% dans ce workload sans pas. [Diagnostic, rejet et cinq catégories](../test/benchmarks/reports/clearance-point-kernel-guard-20261014/README.md). Frontière LPA*/D* partagée qualifiée : clé complète derrière contrat de valeur, réparations sans effet omises après calcul frais, zéro stockage/réglage ajouté. Trois cartes :82–83% de fix retirés, mêmes champs hors temps/ressources ;522 observations GCC/Clang UBSan, deux mutations rouges et budget1/ledger saturé passent. Préparation mixte finale17.264→16.784s,−2.78%, huit triplets/contrôle stable.183 contrats dont102 Studio/24 scènes, Recast édité aller/retour, C++/C/Java-FFM/publication et21 anciens contrats/comparatifs passent ;192 arrivées rejouées, huit exacts refusés inchangés. [Contrat, cinq catégories et profils](../test/benchmarks/reports/incremental-unchanged-frontier-20261014/README.md). Diagnostic multi-outils conservé : PMU matériel, Cachegrind et Heaptrack disponibles ; prototype spatial à lectures réduites rejeté sans gain CPU (19,140→19,487s, contrôle17,943s), trois contrats Windows et oracles GCC/Clang UBSan renforcés. Préparation mixte :5,33M allocations, listes d’adjacence dominantes ; aucune qualification globale ou arrivée exacte nouvelle. [Cinq catégories et preuves](../test/benchmarks/reports/hotspot-multitool-20261014/README.md). Adjacences entrantes LPA*/D* compactées sous contrat de données/projection pure :un buffer au ledger, vues constantes, ordre original et snapshots préservés ; ancien stockage imbriqué retiré, aucun réglage ou ABI ajouté. Préparation mixte :5 332 799→3 049 893 allocations (−42,81%),562 768–1 688 304 octets de routage retirés sur trois cartes, autres champs hors temps identiques. Chrono19,225→18,509s, contrôle18,155s :non-régression, aucun gain CPU global robuste revendiqué. Noyau isolé/GCC-Clang UBSan/mutations rouges,522 observations publiques,184 contrats dont102 Studio/24 scènes, C++/C/Java-FFM/publication,21 anciens contrats/comparatifs et192 arrivées passent ; huit exacts au quota historique refusés inchangés. [Cinq catégories et profils](../test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md). Priorité suivante : appliquer le contrat compact aux adjacences sortantes après attribution/validation, puis reprendre filtres/clearance/sampling et matchingBound ; préserver ordre, snapshots, ledger, corpus édités aller/retour, anciens benchmarks et consommateurs Studio. Compromis utilisateur : clôturer l’objectif d’optimisation après épuisement des pistes utiles et validation du palier réaliste, en conservant explicitement les refus exacts ; les huit optimums ne deviennent pas des arrivées certifiées. Aucune qualification globale des boucles. Le diagnostic précédent attribue68,75% du travail aux deux bornes ; [attribution](../test/benchmarks/reports/cbs-work-refresh-20261012/README.md). Les gains LPA*/D* et leurs contrôles initiaux restent acquis dans leur [périmètre](../test/benchmarks/reports/incremental-edge-relaxation-20261012/README.md). Préparation, mémoire transversale et autres familles restent sous PLAN-001/ARCH-001.
Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](../test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.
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

Studio Windows : `tools/editor/run.ps1` compile et lance à nouveau le desktop
GCC13 x86_64 strict ; capture inspectée, neuf unités natives strictes et
coordination35/Java/publication, incrémental22, CBS/Recast18 passent.
L’import d’un acteur refusé conserve maintenant le document et son rapport
courant : rouge avant/vert après, Windows6, Linux7 et launcher3/3, deux captures
inspectées. Continuations et refus globaux conservés, pas de session longue
ou de qualification multiplateforme/globale. [Import et limites](../test/benchmarks/reports/studio-actor-import-20261005/README.md).
[Build et limites](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](../test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](../test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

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

Documentation publique :douze contrats manquants corrigés, garde182 headers/15
stratégies passant Windows/Linux ;36 flux C++20/macros identiques Clang/GCC
Linux-Windows et feedback docs. Les21 diagnostics/16 unités statiques historiques
restent à requalifier ;ce garde documentaire n'est pas ce scan.
[Trois catégories](../test/benchmarks/reports/public-header-contracts-20261007/README.md).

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
appliquée dans chaque lot. État au 10 octobre : État courant CBS et prochaines limites : voir le point de reprise en tête et les [cinq catégories retenues](../test/benchmarks/reports/cbs-contact-following-20261010/README.md).
[Cinq catégories et limites](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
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

La copie active restaurée le 4 octobre garde `/tmp/rgn-validation-20261003`,
build Clang 22 Release `build/Linux/clang-dev`, index privé promu à `21c186fd` (documents seulement) après contrôle des sources matricielles
qualifiées dans [ce rapport](../test/benchmarks/reports/cbs-byte-bounds-20261004/README.md) ; son backing
Linux persistant est `/home/riege/rgn-matrix-validation-20261004`.
Recréer les liens `/tmp` avec le producteur `persist_cbs_matrix_paths.py`
conservé dans [le rapport matriciel](../test/benchmarks/reports/cbs-matrix-profile-20261004/README.md).
Vérifier le HEAD/configuration et les hashes avant chaque campagne ; le scope
CBS11 restauré et les identités natives initiales sont conservés dans le rapport
matriciel ; les hashes du build courant et la reprise Java sont dans le nouveau lot.
Les liens du lot matriciel sont créés par `build_cbs_byte_bounds_trial.py`, archivé avec ses preuves.
Les liens du prototype de certificat ont le même backing Linux ; sources, producteurs et
refus sont conservés dans [son rapport](../test/benchmarks/reports/cbs-incumbent-probe-rejected-20261005/README.md). Ne pas intégrer son .a ni son runner.
Le profil de coût égal utilise les liens `rgn-cbs-equal-cost-profile-*-20261005`,
avec le même backing ; [producteurs/preuves](../test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md). Aucun changement de recherche livré.
Les primitives numériques utilisent `rgn-cbs-fractional-triangle-values-20261005`
et le même backing ; [sources/producteurs/preuves](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
Ces helpers sont archivés hors main, sans caller CBS : ne pas les présenter comme
une optimisation qualifiée des catalogues Studio.
Le cache historique local ignoré `build/rgn-validation-20261003.tar.gz`
conserve la source `c738208c` et son build avec timestamps ; hash/inventaire
dans `build/rgn-validation-20261003-cache.json`. Il permet une restauration
rapide mais doit être synchronisé avec les sources actuelles avant qualification.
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

`cbs-bounds` : onze contrats rapides, sans Java. `coordination` ajoute les contrats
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
| Frontière de recherche CBS, quotas et ordre | [kernel.h](../native/internal/rgn/motion/control/cbs/search/kernel.h) |
| Domaines de routes/délais, bornes et partitions | [relative.h](../native/internal/rgn/motion/control/cbs/domains/relative.h) |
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
