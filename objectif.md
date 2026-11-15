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
SearchQuery.open est raccordé ; IncrementalQuery/SearchChanges et plusieurs
fabriques globales restent sur FFM. Garde actuelle **JNI35/C25** ; classes et
bibliothèques sont construites ensemble.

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

Raccorder le dernier terminal de préparation encore C25 : la recherche finie
sampled. Comparer son contrat effectif et ses rapports, modèles/sources, sampling
et admission avec les owners C++/JNI actuels. La source de graphe historique dans
transport/declared_search.cpp contient une responsabilité native réutilisable :
placer cette responsabilité dans sa famille C++, puis adapter les entrées Java
sans recopier le graphe ni réimplémenter A*. Conserver l'ordre des arêtes, les
états complets, les contrôles topologiques, les modèles partagés et les plafonds.
Sélectionner et sourcer précisément cette extraction après inspection des
consommateurs ; ne pas créer une ABI C générique ou un framework de graphe parallèle.
Fixer ses cinq catégories et régressions directes dans le scope avant modification.

La [source native commune](docs/architecture.md#declared-movement-source) est
maintenant la dépendance de ce raccord ; son consommateur C25 reste actif jusqu'à
la migration de la fabrique. Adapter SampledSearchRequest à ses vrais spans sous
quotas, réutiliser createSampledModel et le même grant de conversion/construction/
recherche/préparation. Les listes et ticks doivent rester bornés avant copie ;
les callbacks monde doivent garder leurs scopes et première cause. Composer
NavigationBuilder avec les vrais start/goal, stratégie, configuration, source et
registre, et publier son NavigationPlan dans PlanPeer existant. Inspecter les
quotas simultanés du plan historique avant de dériver sa racine ; ne pas inventer
un plafond, un profil, une recherche ou une seconde autorité. Fixer les cinq
catégories JNI et leurs régressions directes avant modification. Les limitations
incrémentales et la portée des IDs de la source sont archivées dans docs/.

Réutiliser le [raccord déclaré](docs/architecture.md#jni-declared-preparation)
et sa conversion de modèles déjà partagée avec les profils.
Réutiliser [NativePreparation et le plan commun](docs/architecture.md#jni-generic-preparation)
pour la vraie MovementSequence et son unique slot MovementExecution ; les
Goal/Endpoint/Query génériques sont qualifiés dans ce périmètre. Réutiliser
[BoundPrepared](docs/architecture.md#jni-public-prepared) pour le candidat isolé.
Ne pas fabriquer de profil/recherche pour une simple séquence ; une vraie
recherche finie doit garder son vrai graphe, ses modèles partagés et ses quotas.
Conserver le grant original, les racines monde/modèles/allocateurs, les plafonds
distincts et les refus physiques. MovementPreparation.load doit migrer avec ses
quatre terminaux, puis supprimer ses anciens writers/owners devenus inutiles.
Les captures publiques du catalogue réutilisent BoundModel.adopt, sans nouveau
handle ni partage supplémentaire. Les restrictions de rôles des plans directs
et leurs métriques sont archivées dans docs/, pas à réinterpréter côté Java.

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
