# Reprendre RGN

Passation du **6 octobre 2026**. RGN compile sous Clang 22 Release ; SDK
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

Studio Windows : `tools/editor/run.ps1` compile et lance à nouveau le desktop
GCC13 x86_64 strict ; capture inspectée, neuf unités natives strictes et
coordination35/Java/publication, incrémental22, CBS/Recast18 passent.
L’import d’un acteur refusé conserve maintenant le document et son rapport
courant : rouge avant/vert après, Windows6, Linux7 et launcher3/3, deux captures
inspectées. Continuations et refus globaux conservés, pas de session longue
ou de qualification multiplateforme/globale. [Import et limites](../test/benchmarks/reports/studio-actor-import-20261005/README.md).
[Build et limites](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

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
appliquée dans chaque lot. État au 5 octobre : Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS sous contrats stateless/noexcept et PMR query-local : indices compacts32 avec fallback64, entrées56/64 octets et2 048 slots ; gain précédent16 384 octets par scène conservé sans compenser les groupes refusés. Mots uint32 indépendants maintenant admis dans la même étendue, vues typées mutables/readonly, aucune allocation supplémentaire ; zéro avant admission, certificats préservés après collisions/évictions et aucun hint sélectionné. Deux dispositions génériques,2 048 cas de certificats non nuls,18 refus quota/cancel/OOM et2 publications invalides passent Clang/GCC ; kernel1/CBS11/Recast18/coordination35 et Java/publication. Traces historiques exactes6 883 840 et69 336 opérations ; fixtures slots/priming déjà séparées, verify11/payload11/oracle13, couvertures conservées. Dix Studio gardent tous les champs non temporels, scratch compris ; deux12 arrivent, huit24 restent refusés au million. Strict5, nouvelles fonctions≤8, projection1/lecture4/preview11 ;19 benchmarks identiques, navigation-engine et huit catalogues passent les comparatifs contrôlés, sans gain CPU annoncé. Historique privé injecté sous contrat de source borrowed/factory stateless dans960 mots existants :153 620 contrôles, capacités/refus/identités complètes et canaries Clang/GCC ; aucun pool supplémentaire. Deux substitutions4 536 valeurs/1 347 192 objectifs indépendants,1 974 préfixes/144 transitions/48 PMR chacun ; math/travail/appels exacts Windows, vector<bool>4 contre8 octets pour3 240 petits cas, pas de parité mémoire globale. Strict3, contrat retained renforcé et optional réparé, binaires identiques ; quatre catégories de preuves et refus conservés. Essai de groupe hors main :12aller668 487/3 163 572/855, retour exact163 975/2 795 156/53 ;24aller reste au million,371→372 états et+576 scratch, arrêt avant retour/variantes/scopes/timings. Diagnostic privé des deux côtés reproduit les champs natifs et attribue+576 à+24/+48/+128/+384−8 au pic, cache inchangé ; registres du diagnostic hors quota/process, aucune qualification de mémoire totale ou timing. Ordre intégral partagé qualifié et compilation Studio GCC13 réparée : refus reproduit sur main inchangé, kernel standard/comparateur scalaire pour flags, masques et matrices ;960 048 paires/six types Clang/GCC, strict2/fixture≤8, kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio exacts jusque dans le scratch, lanceur Windows réel3/3 et capture import inspectée ;19 benchmarks identiques, navigation-engine/huit catalogues sous contrôles passent, aucun gain CPU promis ni suppression de warning. Cinq catégories bornées, aucun mode/ABI public ni groupe/rétention ajouté. Rétention des états développés qualifiée contre e572d791 : clé canonique complète possédée séparée du nœud de travail, contrat statique consommé et politiques whole/canonical distinctes, transition de frontière partagée sans réadmission. Ownership/rollback/alias/terminal et six dispositions relatifs passent Clang/GCC et ASan/UBSan ciblés ;128 traces et six buts substituables identiques,16 384 affectations indépendantes. Strict4 réel, transfert4/rebind2/fixture≤7, moteur22 inchangé ; kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio gardent tous les champs non temporels sauf scratch réduit de696 à13 128 octets ;deux12 arrivent, huit24 restent refusés au million. Unité native Studio GCC13 Release et lanceur réel3/3/capture inspectée passent ;19 benchmarks identiques, navigation-engine/huit catalogues passent les comparatifs contrôlés sans gain CPU promis. Chevauchement de contrôle PMR payé, refus/alias forts/move throwing gardent le nœud, comparateurs purs/nonthrowing et aucun alias faible/raw sont des préconditions internes ; aucun mode/ABI public ou groupe ajouté. Cinq catégories bornées, mémoire totale/autres distributions/plateformes et architecture globale non qualifiées. Historique de groupe rejoué contre5d645b64 avec ordre portable/rétention actuels : stockage153 620 et deux substitutions4 536/1 347 192, préfixes1 974/transitions144/PMR48 exacts Clang/GCC ; strict3 final et snapshot de test reserve réparé sans changement natif. Deux12 passent :aller668 487/3 151 308/855, retour exact163 975/2 794 460/53. Premier24 toujours refusé au million,371→372 états, scratch5 317 472→5 318 024 :+552 refusés, arrêt avant retour/variantes/scopes/timings. Sources et quatre catégories retenues pour cet essai refusé. Composition courante qualifiée contre04f82ea7 : historique dans toute la capacité déjà admise, contrat d’étendue stateless et moteur unique ;147 identités complètes dans2 048 mots, ancien préfixe fixe sous politique distincte. Bornes triangle/clique uniforme dans leurs unités, preuve entière complète, cinq probes supplémentaires payées et validation partagée des deux membres supplémentaires ; aucun pool, mode public/ABI ou algorithme Java ajouté. Cinq catégories :48 uniformes/4 096 graphes pondérés,24 576 adaptateurs et matching/six exposants/six gains stricts,491 584 contrôles d’historique/16 capacités/deux propriétaires,40 refus membership/40 transitions ; Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11/Recast18 édité deux sens/coordination35, Java/publication, cinq unités prototypes/trois intégrées/deux finales strictes passent ; fixtures nouvelles≤17, moteur22 inchangé, régressions conservées. Dix Studio passent les gardes et le build intégré :aller12−9 092 contrôles/−6 528 octets, aller24−488, ordre aller24−14 728, repère aller24−6 648/retour24−144 ; autres scratch stables, états/conflits bruts retenus. Deux12 arrivent ; huit24 toujours refusés au million. Lancement Windows réel3/3/capture inspectée ;19 benchmarks identiques, navigation-engine et huit catalogues passent contrôles de ressources/process/natif sans gain CPU/global revendiqué. Essai fixe à quatre encore refusé+552 ; diagnostic12aller :62 triangles/aucun quatrième avec fixe,33/aucun quatrième avec admis, gains natifs non attribués au nouveau kernel. Contrat d’étendue complété :minimumRecords size_t constant/positif désormais exigé, taille annoncée représentable et résultats sous minimum refusés avant accès. Quatre refus structurels rouge/vert, overflow115 reproduit puis refusé, trois résultats invalides/canaries2 050,491 584 contrôles historiques Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11 et deux unités strictes passent ; binaires bibliothèque/Studio headless identiques àfa1241f4, pas de campagne globale ni de rejeu inchangé annoncé. Prochaine action : examiner la disponibilité des identités de paire du cache déjà certifié avant de renforcer la borne pondérée du sous-graphe borné ; préserver probes payées, ownership, quotas et gardes, aucun solveur global non borné. Les dix anciens groupes et les essais fixes refusés576/552 restent exclus ; la composition à capacité admise conserve ces refus et ne compense aucune hausse. Conserver quotas, couvertures et clés figées ; aucune exception de fixture ou conformité globale. [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md).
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
