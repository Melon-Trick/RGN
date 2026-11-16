# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Basculement public complet et retrait C/FFM

#### Contexte

U03/U04/U05/U07/U14/U25. Le DSL, ses algorithmes et la résolution des configurations
restent C++. Java compose les mêmes propriétaires. Les APIs internes JNI et leurs
façades qualifiées ne constituent pas encore un SDK public entièrement migré.
`SearchQuery.open` et `MixedPlanner.load` sont raccordés. IncrementalQuery,
SearchChanges et plusieurs fabriques globales restent sur FFM dans main.
Garde du lot **JNI66/C25**.
Les classes et bibliothèques sont construites ensemble.

Les dépendances qualifiées et leurs limitations sont archivées dans
[docs/build.md](docs/build.md) et [docs/architecture.md](docs/architecture.md) :
[builders des deux formes](docs/architecture.md#jni-profile-builder),
[profil entier](docs/architecture.md#jni-profile-facade),
[contexte](docs/architecture.md#jni-public-context),
[demande](docs/architecture.md#jni-public-agent-request),
[session](docs/architecture.md#jni-public-session),
[plan/exécution](docs/architecture.md#jni-public-plan-execution),
[choix](docs/architecture.md#jni-public-choice) et
[phase](docs/architecture.md#jni-public-phase). Leur réutilisation est obligatoire ;
ce fichier ne conserve pas leur journal de réalisation.

#### Prochaine action concrète

Le contrat de [permis du pont JNI](docs/build.md#jni-public-permit-input)
lit une seule fois chaque pair sous le quota de conversion. Le refus de
preuve périmée intervient avant l'appel à l'autorité, qui doit rester
utilisable pour une proposition avec les preuves corrigées. Les fabriques
publiques de population, permis, ouvertures et profils doivent encore être
validées ensemble avant suppression du chemin C25.

Les [quotas autonomes](docs/build.md#jni-standalone-phase-budgets) conservent
le prix du wire et du modèle, le scratch nul en composition directe et
l'ordre de sélection au petit budget. Les suites publiques de formation
et de steering franchissent ces cas sous Windows et Linux avec les
fabriques candidates. Les [ouvertures directes Mixed](docs/build.md#jni-mixed-direct)
utilisent le même noyau que les profils JNI candidats. La fabrique de profils
publique reste sur C25. Reprendre `RegionalWorld` et `RegionalRoute` par les
propriétaires JNI existants. Valider ensemble résidence, pagination bornée,
rafraîchissement et réparation avant de retirer leurs adaptateurs. Conserver les
consommateurs de population, le même plan, la même session et la même autorité.

La [requête régionale JNI](docs/build.md#jni-regional-route-query) réutilise
le propriétaire C++ avec les callbacks publics, la sélection A*/Dijkstra,
les pages bornées et les ports cubiques déclarés. Le [raffinement JNI depuis
la route](docs/build.md#jni-live-regional-refinement) prépare et transfère deux
fenêtres en conservant les budgets de travail et la destination d'origine.
Le [provider déclaré](docs/build.md#jni-declared-regional-provider) alimente
la préparation JNI à partir de `RegionalRefinement.Provider`. Son graphe C++
compact charge les modèles cubiques à la demande sous le contrat natif de
mouvement. Le [provider géométrique](docs/build.md#jni-regional-geometry-provider)
alimente Ground et Volume, avec placement et quotas sous le même plan JNI.
La [reprise depuis arrêt](docs/build.md#jni-regional-stopped-restart) emprunte
l'autorité qui a reçu le dernier arrêt, vérifie la destination et prépare le
connecteur dans le monde courant. La [réparation régionale JNI](docs/build.md#jni-regional-repair-proof)
fait partager le grant par la route, sa tentative physique et l'exécution.
Raccorder les fabriques publiques avec les réglages physiques de
`RegionalRefinement` et la fermeture du monde/guide sous prêts, puis rejouer
ensemble reprises, preuves, transferts et plafonds avant retrait de C25.
Préserver les limites de transfert et de résidence, le dernier pas du guide
et les diagnostics du plan lors du raccord aux deux fabriques publiques.
Projeter leurs réglages physiques et les plafonds par étape de préparation
sur le profil transmis au propriétaire natif.
Raccorder la [fermeture exclusive du monde JNI](docs/build.md#jni-regional-world-close)
à la fabrique publique. Les ouvertures ponctuelles peuvent libérer leur
handle interne dès la publication du plan, qui garde son validateur. Partager
la projection des limites et réglages de `RegionalRefinement` entre
ouverture ordinaire et réparation via le builder C++ de configuration.

La [capture C++ du profil simple](docs/build.md#jni-profile-configuration-input-budget)
applique le quota aux données copiées et rapporte le stockage fixe à part,
avec le mécanisme de propriété des captures de contexte. La composition
explicite conserve son plafond total. Le [contrat historique des reçus](docs/build.md#permit-receipt-fixture)
franchit les trois scénarios coordonnés. Raccorder les producteurs
Ground/Volume aux permis et à l'évitement JNI. Seule l'exécution issue
du profil Ground résolu est déjà JNI dans le parcours mixte ; conserver
le partage d'une seule population en basculant ses producteurs ensemble.

La sonde Ground et Volume [sur les façades JNI existantes](docs/build.md#permit-receipt-fixture)
passe sur les deux OS, y compris le plafond nul de voisins. Pour les
ouvertures historiques sans profil, préserver l'ordre des déclarations
de mouvement, les limites de géométrie et la consommation du même grant
avant de les raccorder aux propriétaires d'exécution existants. Les
entrées C25 montent directement les choix natifs ; la sonde avec un
profil résolu établit le partage de population et laisse à qualifier
la parité des entrées sans profil.

La [capture JNI sans catalogue](docs/build.md#jni-standalone-domain-choice)
résout la configuration et conserve les choix de mouvement dans le
contexte C++ commun. Raccorder les paramètres déclarés des requêtes
Ground et Volume à cette capture, en réutilisant la conversion de
`CubicMovement` et les propriétaires JNI de géométrie et de callback.
Vérifier le coût de ces préparations avant de passer le crédit consommé
aux terminaux de plan et de session.

Les [ouvertures publiques statiques sans options](docs/build.md#jni-public-plain-domain-opening)
consomment le contexte et l'autorité JNI. Poursuivre sur les options,
les ancres explicites et les sessions en conservant les budgets de
mise en place et les callbacks snapshot/live. Les ouvertures orientées,
les permis et la fabrique publique de population basculent avec leurs
consommateurs.

Le profil simple à 1 024 octets de `VolumeContract` reste à qualifier
avec la fabrique JNI locale. Son précontrôle exige 2 512 octets fixes
sous Windows. Conserver la fabrique de main dans la validation isolée
de la bascule des ouvertures directes. Traiter séparément l'empreinte
fixe et le budget de données quand la fabrique de profil bascule.

Les [options et ancres statiques](docs/build.md#jni-public-static-options)
passent par le résolveur et le garde JNI partagés. Raccorder les
ouvertures orientées et les sessions aux mêmes propriétaires en
préservant la capture du rappel de pose et la séparation snapshot/live.
La population et les permis restent liés aux captures de leurs
consommateurs effectifs.

Les [plans directs avec orientation](docs/build.md#jni-public-oriented-static)
partagent la résolution C++ et le monde JNI. Les ouvertures avec évitement
restent reliées à la population et à la coordination C25. Raccorder d'abord
les sessions directes au builder incrémental et à ses quotas, à partir du même
contexte, avec validateur et rappel de pose distincts par monde. Les inputs de
réparation doivent partager le contrat natif des batches de changements.

Le [raccord des sessions directes](docs/build.md#jni-public-standalone-sessions)
utilise le même batch C++ que les requêtes à profil. En recherche, lire le
snapshot par épisode. La préparation finale et l'exécution conservent le
monde courant. Bascule suivante avec évitement et permis. Partager une seule
population entre le plan Ground, les sessions et les consommateurs de permis
dans le contrat de reçus complet avant de retirer leurs adaptateurs C/FFM.

La [création du registre](docs/build.md#jni-steering-registry-factory) complète
la dépendance de steering. Réutiliser sa façade entière lors de la bascule des
recettes, programmes et phases. Les captures observées imposent le groupe suivant.

| Entrées publiques | Captures C25 à remplacer ensemble | Façades JNI existantes |
| --- | --- | --- |
| MovementModel.sampled, HostMovementModel.create | NativeMovementModel, catalogue et profils hosted, préparation générique | BoundModel, BoundCatalogue, NativeProfile, NativeMovementPreparation |
| MovementCatalogue.create/model/select | MovementCatalogueWire, NativeMovementSelection, profils/contextes | BoundCatalogue, BoundSelection, BoundProfileBuilder, BoundContext |
| NavigationProfile.profile, NavigationContext | géométries, sélection, registres de recherche/réparation, choix de steering | NativeProfile.builder, BoundContext, BoundRegistry, BoundChoices |
| SteeringRegistry, SteeringRecipe, SteeringProgram, SteeringPhase | créations, setup et captures de choix/registre, autorité des phases | BoundSteeringRegistry, BoundRecipe, BoundProgram.Setup, BoundPhase |

Basculer les entrées avec leurs consommateurs dans ce lot de composition
publique. Corriger les manques rencontrés dans ce même raccord, avec leurs
régressions directes. Vérifier les usages de profils/contextes et les plans
produits par les autres fabriques encore C25 avant de retirer leurs adaptateurs.

Fermer les captures des fabriques publiques avant leur bascule. Partir de
MovementModel.sampled et HostMovementModel, puis catalogues/sélections,
préparation, profils/contextes et DSL. Associer chaque entrée à sa façade JNI
entière qualifiée, ses consommateurs C25 effectifs et le code supprimable après
son dernier usage. Les lecteurs, quotas et contrôles physiques sont possédés
par leurs familles existantes. La qualification des preuves de
[départ](docs/build.md#jni-group-start) et d'[arrêt](docs/build.md#jni-group-stop)
est archivée avec les limites de leurs façades globales.

Fixer le prochain scope à partir de ces dépendances observées, avec les
régressions directes et les intégrations qui construisent réellement les
captures. Conserver les résultats, erreurs, grants, callbacks et reçus des
contrats publics. Supprimer les chemins remplacés après leur dernier usage.

Appliquer la [comparaison RFUI](docs/architecture.md#rfui-binding-review) aux
consommateurs réels : signatures/champs dérivés des déclarations C++, politiques
d'export explicites, adaptation JVM seule dans JNI. Ne pas copier une politique
de navigation pour chaque langage, ni faire de peers JNIEnv/jobject le contrat
Rust futur. Le glue manuscrit restant est une limite à réduire, pas une génération
entière annoncée. Réutiliser les producteurs existants ; ne pas relancer une
étude parallèle de générateur ou créer un troisième backend.
La [publication JNI dérivée](docs/architecture.md#rfui-binding-comparison) garde
les en-têtes stables remis à CMake et retire ceux dont les déclarations ont
disparu pendant la migration P46.

Basculer les fabriques publiques avec la fermeture de leurs captures. Le
[service de préparation JNI entier](docs/architecture.md#jni-sampled-search)
possède maintenant ses quatre terminaux réels. MovementPreparation.load reste
sur C25 tant que les modèles et autres inputs publics ne sont pas compatibles.
Ne pas ajouter de copie interop ou relance pour faire accepter un owner FFM par
NativeModel.require : basculer ensemble les fabriques et leurs consommateurs.

Inventorier les points d'entrée effectivement utilisés depuis MovementModel,
DeclaredMovement/HostMovementModel, catalogues/sélections, choix/registres, profils,
contextes/requêtes et DSL. Pour chacun, identifier la façade JNI entière déjà
qualifiée, les usages internes C25 restants, la validation publique nécessaire
et le code retiré après son dernier usage. Réutiliser les readers/émetteurs et
politiques de génération possédés ; ne pas remplacer ce raccord par une nouvelle
étude de générateur ou une série de projections sans consommateurs.

Réutiliser le plan et l'unique autorité existants, leurs rapports et captures,
les mêmes registres/configurations C++, grants et racines. Fixer les familles
modifiées et leurs régressions directes dans le scope avant la bascule. Les
contrats/limitations de préparation sont archivés dans docs/ ; ils ne deviennent
pas des permissions pour réduire une capacité publique ou fabriquer un owner.

Fermer les dépendances des fabriques globales, puis les basculer vers ces façades
entières. Avant modification, inventorier leurs usages effectifs dans les builds,
CI, scripts, tests, DSL et intégrations. NavigationProfile.profile avec/sans
ProfileComposition.Settings doit consommer NativeProfile.builder ; les catalogues,
modèles, géométries, registres et choix qu'il reçoit doivent être compatibles.
Ne pas basculer seulement une entrée si son consommateur conserve un owner C25.

Réutiliser BoundProfileBuilder/BoundProfileComposition et leur terminal commun :
les sous-chaînes vont au vrai NavigationProfileBuilder C++, le catalogue utilise
le convertisseur partagé sous le même grant et le même scratch, et BoundProfile
reçoit le vrai rapport. Les choix sont réellement partagés dès capture ; la
sélection garde son catalogue et sa révision. Préserver toutes les méthodes des
deux formes, les surcharges de requêtes et leurs rapports/limites. Ne pas recopier
ProfileCompositionWire ni résoudre la configuration en Java.

Raccorder la préparation générique et le chaînage public aux mêmes captures de
modèles/monde, plans, sessions et autorités. Conserver préparation directe,
selected/guarded/acquired, cubic/sampled et sources hôtes, body/frame/world,
frontière, ORCA/coasting, observations et publication explicite des révisions.
NextPhase.usingRegistry et continuePhase(recipe, ...) gardent leur registre ou
recette par tentative, sans clone de maps ni choix ignoré. Le contrat public
absent-registre sélectionne explicitement les intégrés lorsqu'il l'exige.

Les plans régionaux gardent résidence, frontière, stage, continuation et guide
capturé depuis la vraie recherche ; route/réparation régionale publique reste
requise. Préserver plafonds de chargement et d'agrégat, budget cumulé, révisions
et racines d'allocateur des transferts. Préserver également les samplers, la
registration physique des permis, les terminaux coordonnés et les capacités
source/repair/provenance, update/reanchor/refresh.

Après le dernier consommateur, supprimer ensemble les anciennes classes C/FFM,
exports, writers, imports, tests et registrations devenus inutiles. Retirer aussi
le garde C25 temporaire avec son dernier usage. Ne pas réappliquer le stash ABI26,
restaurer l'ancien moteur ou promouvoir C25 comme contrat multilangue.

#### Décisions, raisons, alternatives et limites

- La [frontière de génération](docs/architecture.md#generated-language-bindings)
  conserve une définition typée native, une sélection d'exports et des politiques
  explicites. Réutiliser Clang, les lecteurs/émetteurs communs et contrôles dérivés.
  Les projections contenant JNIEnv/jobject restent propres à Java ; un backend
  Rust ne consommera pas JNI et n'est pas annoncé comme disponible.
- La [comparaison RFUI](docs/architecture.md#rfui-binding-review) motive la
  séparation produit/binding/application et la génération du glue. Ce n'est pas
  une qualification de son runtime. Son entrée Java avec fragments C++ ne
  remplace pas l'autorité native demandée pour RGN. Ne pas relancer une étude du
  frontend ou un lot de projections à la place de consommateurs utilisables.
  Le [contrôle sur SearchChangeSet](docs/architecture.md#binding-backend-contract)
  identifie une première famille à consommer depuis son header natif par un
  deuxième émetteur, avec les mêmes politiques de partage et d'emprunt. La
  première frontière à éprouver avec un consommateur Rust est un header C
  généré, consommé par bindgen. Le pilote part du batch immuable et vérifie
  partage, lecture bornée et dérive des deux sorties. Comparer les résultats
  natifs Java/Rust sur les mêmes données, puis mesurer le code manuscrit requis
  pour une évolution C++ exportée. Les [cas et sources du pilote](docs/architecture.md#binding-maintenance-pilot)
  précisent cette preuve. Pour P46, finir le raccord public JNI et retirer les
  derniers chemins C25 avec leurs consommateurs avant d'engager le pilote.
- Réutiliser NativeOwner/Call, QueryScope, PMR/grants, codecs/rapports générés et
  captures existantes. Un objet garde un seul propriétaire natif. La résolution
  atomique commune/profil/requête et les permissions restent dans le kernel.
  Les demandes gardent leurs quatre formes : NavigationRequest seul, avec
  MovementRequest, NavigationSections ou les deux.
- BoundExecution désigne l'unique autorité. Commandes/reçus, interruption,
  engagement, arrêt, confirmations et reprise restent dans cette autorité.
  Préserver scopes, réentrance, threads, première cause, cleanup et refus avant
  effet. Les pairs des permis désignent les véritables autorités appliquées ;
  aucune preuve reconstruite depuis Info ou nouveau handle pour satisfaire un cast.
- Planning et observation courante restent distincts. Une réparation n'avance pas
  implicitement le live ; publication explicite avant reprise. Une recherche
  brute n'accorde ni admission ni certificat physique. Les refus et révisions
  continuent de venir du natif, y compris lorsqu'une façade les rend peu pratiques.
- Les tailles fixes viennent des contrôles C++ ; les rapports des vrais owners.
  Empreinte logique, conversion, mémoire PMR durable et mémoire JVM sont distinctes.
  Travail visité non remboursé, caps finis explicites, aucun retry ou grant neuf.
  Les limites du staging historique sans settings sont documentées dans
  [le contrat du builder](docs/architecture.md#jni-profile-builder).

Raisons : des schémas et owners parallèles multiplient la maintenance, et une
parité interne seule ne livre pas les builders publics demandés. Alternatives
écartées : recopier le transport C/FFM, réimplémenter les algorithmes/politiques en
Java, retirer une capacité difficile, déplacer seulement les fichiers, créer un
framework par façade ou ajouter un terminal factice/UNSUPPORTED pour basculer une
fabrique. Corriger un manque natif observé avec sources et tests ciblés.

Sources primaires indépendantes, appliquées aux contrats précis :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durées de vie), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et politiques de propriété),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(lecture des déclarations). L'architecture dans le périmètre convenu est déléguée ;
aucune approbation par étape. Ces sources motivent les contrats, pas leur validation.

#### Validation et critères de fin

Avant exécution, fixer la famille modifiée et ses régressions directes exactes
dans [tools/test/DEVELOPMENT.md](tools/test/DEVELOPMENT.md). Trois à cinq catégories
significatives : composition/consommateurs réels, contrats/compatibilité,
ownership/scopes/causes, ressources exactes et réduites, mutations/refus avant
effet et règlement des reçus. Tests publics avec le vrai produit Windows/Linux,
JDK25 et -Xcheck:jni ; aucune campagne générale par défaut.

Réutiliser arbres/objets/bibliothèques/classes/outils ; javac -h seulement pour les
déclarations natives modifiées, cibles natives explicitement nécessaires. Formatter
C++ write/check et naming ciblé avec bases existantes, non-parsés explicites ; Java
format/tokens/imports/idempotence. Aucun SDK, rapport/cache répété ou artefact
runtime implicite. Préserver steering.txt, foxglove, licences, FlameGraph, Studio
et les modifications utilisateur.

P46 n'est fini que lorsque façades, fabriques et chaînage public entier composent
réellement les mêmes owners JNI, préservent toutes leurs opérations et que les
anciens chemins C/FFM devenus inutiles sont retirés après inspection de leurs
consommateurs. Une bascule partielle ne clôture pas cette tâche. Archiver contexte,
décisions, sources, résultats et limites dans docs/, commit/push par unités
cohérentes ; remplacer ce bloc seulement lorsque P46 entier est accompli.
Le backlog global et l'objectif restent actifs jusqu'à qualification complète.
