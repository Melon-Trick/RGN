# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Basculement public complet et retrait C/FFM

#### Contexte

U03/U04/U05/U07/U14/U25. Le DSL, ses algorithmes et la résolution des configurations
restent C++. Les façades Java composent les mêmes propriétaires. Les APIs internes
JNI qualifiées ne constituent pas encore un SDK public complet. Les fabriques de
queries/registres, profils/contextes et leurs descendants doivent basculer ensemble
pour ne pas mélanger owners JNI et C25. SearchQuery.open est déjà raccordé ;
IncrementalQuery/SearchChanges et plusieurs fabriques publiques restent sur FFM.

La [frontière de génération](docs/architecture.md#generated-language-bindings),
la [comparaison RFUI](docs/architecture.md#rfui-binding-review) et les résultats
archivés dans [docs/build.md](docs/build.md) restent les dépendances qualifiées.
La [configuration physique locale](docs/architecture.md#standalone-steering-configuration)
et son [raccord JNI](docs/architecture.md#jni-standalone-steering) ne rendent pas
les façades SteeringRecipe/SteeringProgram/SteeringPhase entièrement migrées.
Garde actuelle JNI31/C25 ; classes et bibliothèques construites ensemble.

#### Prochaine action concrète

Raccorder le builder public entier à NativeProfile et à la
[façade BoundProfile](docs/architecture.md#jni-profile-facade). Comparer les deux
entrées actuelles du builder, leur composition commune/profil, les catalogues,
sélections, choix de steering et politiques aux captures natives existantes.
Réutiliser create/createSetup et les rapports natifs de composition ; transmettre
le vrai rapport à BoundProfile, sans inspection reconstruisant les tables.
Les contrôles/valeurs dérivés de C++ et les scopes existants restent la frontière.
Ne pas recopier ProfileCompositionWire ni créer un deuxième résolveur Java.
Préserver chaque méthode du builder et les limites/erreurs/captures des deux formes.
Les fabriques globales basculent avec leur fermeture de dépendances complète ;
aucun nouveau terminal factice ou refus ajouté pour contourner cette parité.
Sources et alternatives du raccord de profil sont dans
[docs/architecture.md](docs/architecture.md#jni-profile-facade), ses validations
dans [docs/build.md](docs/build.md#jni-profile-facade). Réutiliser les terminaux
Ground/Volume/mixtes, sessions et préparations de steering de cette façade.

Réutiliser les façades entières BoundRecipe/BoundProgram/BoundPhase pour raccorder
les fabriques et captures du profil public entier, puis ses contextes, demandes,
plans/sessions et DSL. Conserver leur composition, partage et préparation réels.
Réutiliser la [session entière BoundSession](docs/architecture.md#jni-public-session)
et ses véritables mondes RequestWorld capturés lors de la création des demandes.
Les fabriques de profils/contextes/demandes doivent consommer cette façade plutôt
que créer un autre propriétaire ou conserver un descendant C25.
Le [chaînage de demande entier](docs/architecture.md#jni-public-agent-request)
consomme maintenant plans/sessions et les vrais mondes, rapports d'arrêt et caps
publics agrégés. Raccorder la façade de profil entière au rôle NativeProfile.Binding
et les fabriques de contextes à BoundAgentRequest.create, sans autre automate ou
façade partielle. Les caps finis doivent rester explicites et jamais ignorés ;
retirer le garde C25 temporaire avec son dernier consommateur, pas avant.
La façade entière doit réutiliser les quatre formes de demandes qualifiées :
NavigationRequest seul, avec MovementRequest, avec NavigationSections ou avec
les deux. Ne pas reconstruire une sélection/catalogue depuis l'inspection.
Conserver résolutions atomiques, rapports complets et caps du résolveur existant.
Ne pas repartir dans une étude du frontend ni prolonger un lot de projections
comme substitut à ces consommateurs utilisables par l'application.

Réutiliser [BoundPlan et BoundExecution](docs/architecture.md#jni-public-plan-execution)
avec PhaseWorld/ExecutionValues pour les façades de choix/phase, puis les autres
propriétaires complets. Les plans statiques/régionaux et la vue d'exécution
consomment commandes/reçus/rapports, sampling, captures, suivi, smoothing,
évitement/coordination et opérations régionales. La préparation générique et les
fabriques de sessions restent à migrer. Examiner les contrats effectifs du
kernel et des façades C25 avant toute adaptation : une opération JNI absente ne
justifie ni un terminal factice ni un refus UNSUPPORTED ajouté pour contourner
la parité. Les règles de fermeture et l'autorité restent dans les owners natifs.
Le [raccord de proposition avec évitement](docs/architecture.md#jni-avoiding-execution)
est qualifié sur plan/session avec une vraie politique de suivi. Réutiliser
NativeExecution.Owner.propose et son Attempt : statut de conversion distinct de
l'outcome physique, crédits visités non remboursés. Une phase directe sans
politique refuse cet input nativement ; la façade garde cette restriction.
Préserver les limites et métriques publiques des permis, dont les pairs désignent
une autorité appliquée, sans fabriquer un owner JNI pour satisfaire un cast.
Les [snapshots publics](docs/architecture.md#jni-public-execution-snapshots) sont
raccordés via Owner.engagement/stopped avec leurs limites publiques ; commitment
coordonnée et afterStop consomment les vraies captures. Les réutiliser dans la
vue, sans dupliquer query/close ni recréer une preuve depuis Info.
Réutiliser le [raccord régional réel](docs/architecture.md#jni-regional-plan) :
NativeRegionalWorld charge les sources hôtes et NativePlan possède résidence,
frontière, stage et continuation ; les allocateurs transférés restent protégés.
Raccorder ces opérations à la vue publique sans reconstruire leurs owners.
Le [guide natif qualifié](docs/architecture.md#jni-regional-guide) fournit maintenant
les métadonnées authentiques topologie/destination à regionalStop. Réutiliser sa
capture unique depuis la vraie recherche et son arrêt appliqué, sans projection
Java du chemin ni recopie par fenêtre. Les consommateurs de route/réparation
régionale publics restent dans le périmètre de P46.
Conserver les plafonds de chargement/agrégat, le budget cumulé et les captures.
Puis raccorder les choix/phase/registres et profils consommateurs avec toutes
leurs méthodes. Conserver captures de modèles/monde, causes et publication de
révision. Ne pas recréer leurs automates ni retirer une méthode publique. Un
nouvel ajout au transport doit répondre à un manque observé de ces consommateurs,
pas devenir une tranche interne détachée de leur raccord. Éviter une nouvelle
étude du générateur ; la [comparaison RFUI](docs/architecture.md#rfui-binding-review)
confirme la frontière, elle ne remplace pas cette réalisation.

Avant modification, confronter les méthodes de SteeringRecipe/SteeringProgram,
SteeringPhase et NativeSteeringPhase aux vrais owners NativeChoice/NativeRegistry/
NativeSteeringExecution. L'inspection relève des capacités précises à conserver :

- NextPhase.usingRegistry emprunte le registre propre à la continuation ;
  continuePhase(recipe, ...) accepte une recette propre à cette tentative.
  Leur [raccord par tentative](docs/architecture.md#jni-steering-attempt-inputs) est
  qualifié : le réutiliser sous le grant initial, sans clone de maps, ignorance
  de paramètre ou bypass des permissions des profils. La façade doit sélectionner
  explicitement les intégrés lorsque son contrat public absent-registre le demande.
- Préparation directe/selected/guarded/acquired, modèles cubic/sampled et sources
  hôtes, body/frame/world, frontière, ORCA/coasting, publication de révision,
  frontier observation/frame et quota restant doivent conserver leurs contrats.
- Les commandes, reçus, interruption, engagement, arrêt et confirmations restent
  dans l'autorité existante ; les valeurs et diagnostics publics sont traduits,
  sans second automate Java ni nouvel owner pour satisfaire un cast.
- Création/partage/inspection/fermeture et toutes les opérations du profil public
  doivent utiliser les mêmes captures JNI ; aucun terminal factice pour basculer
  seulement la fabrique. Les deux rôles des registres statique/incrémental gardent
  leurs sélections explicites dans les contextes.

Corriger les contrats natifs insuffisants avec sources et tests ciblés, puis
basculer les fabriques avec leurs consommateurs et supprimer effectivement leurs
anciennes chaînes après le dernier usage. Ne pas réappliquer le stash ABI26,
restaurer un ancien moteur ou promouvoir C25 comme contrat universel.

#### Décisions, raisons, alternatives et limites

Réutiliser [BoundAgentRequest](docs/architecture.md#jni-public-agent-request),
ses contrôles générés depuis C++, les snapshots RequestWorld et les vrais owners
de plans/sessions. afterStop conserve le rapport natif et son modèle sélectionné
sous grant cumulé ; le lookup est commun au steering. Les caps publics de PMR
ne sont pas déduits du wire. Le constructeur historique reste explicitement sans
cap agrégé ; le chemin C25 refuse les caps finis avant allocation. La composition
interne qualifiée ne bascule pas les fabriques globales ni le profil public entier.
[Preuves, sources, alternatives et limites](docs/build.md#jni-public-agent-request).

Réutiliser le [raccord NavigationSections](docs/architecture.md#jni-public-sections-request) :
sections/mouvements sont résolus atomiquement sous le même grant. Les rapports
complets sont précontrôlés nativement sur les deux snapshots avant copie ;
Info/BoundChoices conservent les valeurs et choix réellement capturés, les tailles
natives et le travail séparé d'inspection. Un refus de publication ferme le child.
Les quatre formes de demandes doivent maintenant être consommées par la façade
entière de profil et ses fabriques, sans ancienne chaîne C25 ou owner reconstruit.
[Preuves, alternatives et limites](docs/build.md#jni-public-sections-request).

Réutiliser le [raccord MovementRequest](docs/architecture.md#jni-public-movement-request) :
sélection, objectif et génération vont directement au résolveur natif, sans peer
intermédiaire. Le décodeur de patches partagé conserve les définitions physiques
dans le catalogue. Conversion/résolution partagent leur grant ; les rapports
fixes conservent provenance, partage et métriques natives. Absence, sélection
vide, permissions, refus de types effacés et modèles révisés sont qualifiés dans
ce périmètre. La façade entière et ses fabriques restent à raccorder.
[Preuves et limites](docs/build.md#jni-public-movement-request).

Réutiliser le [raccord NavigationRequest](docs/architecture.md#jni-public-profile-request)
et ses rapports fixes : provenance/search/path/partage viennent du snapshot natif,
sans inspection des tables ou clés. ProfileRequests applique le grant et les caps
du contrat existant, ferme le child sur publication échouée et conserve les refus
natifs de permissions/révisions. La façade NavigationProfile entière doit
consommer les surcharges qualifiées et leurs rapports complets.
[Preuves et limites](docs/build.md#jni-public-profile-request).

Réutiliser la [session et les mondes communs](docs/architecture.md#jni-public-session) :
BoundExecution désigne l'unique autorité ; planning et live gardent leurs mondes
distincts. Les révisions et épisodes restent explicites, les conversions gardent
leur débit dans le grant de mutation retenu et les tableaux restent intacts sur
refus. WorldValues réemploie les scopes natifs pour pose et suivi orienté ; aucun
interpréteur de garde, propriétaire ou automate concurrent. Les préflights de
binding ne remplacent pas les décisions natives. [Périmètre qualifié](docs/build.md#jni-public-session).

Réutiliser les [captures du profil et phases communes](docs/architecture.md#jni-profile-choice-phase) :
adoption du vrai choix, métadonnées itératives sous le plafond cumulé, modèle
explicitement sélectionné et caps physiques lus dans le profil natif sans clone
ou nouveau grant. Un refus d'adoption ferme le nouveau handle. Ne pas remplacer
le profil public entier par une façade partielle ; raccorder ses fabriques et
consommateurs avec les mêmes captures. [Preuves ciblées](docs/build.md#jni-profile-choice-phase).

Réutiliser les [façades de choix](docs/architecture.md#jni-public-choice) : captures
natives dès when/otherwise, snapshots réellement publiés, rapports historiques,
share O(1), acquisition native unique, composition intégrée/registre et phases
physiques. Le cap de setup borne données logiques et handles capturés, sous les
crédits restants ; conversions et payloads restent distincts. Pas de recette
recréée depuis ses axes, de registre Java temporaire, de garde évaluée en Java
ou de nouveau grant physique. Les captures du profil devront préserver ces
capacités complètes sur leurs véritables owners. [Preuves et limites](docs/build.md#jni-public-choice).

Comparaison RFUI renouvelée le 15 novembre :
[constats précis et limites de génération](docs/architecture.md#rfui-binding-review).
Conserver ses frontières produit/binding/application et la génération du glue.
Les projections contenant JNIEnv/jobject restent propres au backend Java ; elles
ne sont pas une API multilangue. Supprimer les ressaisies effectives avec les
outils existants lors du raccord des familles publiques, sans nouveau générateur
par façade ni promesse d'une parité encore absente. Sources indépendantes :
[gdx-jnigen](https://github.com/libgdx/gdx-jnigen),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).
Cette inspection ne constitue pas une qualification du runtime.

Réutiliser le [raccord de phase publique](docs/architecture.md#jni-public-phase)
avec ses modèles cubic/sampled convertis sous le grant conservé, son registre
par tentative et sa vue BoundExecution. La clé d'un profil se résout dans sa
configuration native capturée ; frontier lit le budget restant réel de l'owner.
Modèle, conditions/gardes et observations partagent le cap logique d'entrée ;
conversion, modèle retenu et scratch physique restent distincts. Pas de peer de
modèle temporaire, grant neuf, clone de registry ou singleton mutable. Les refus
physiques et révisions de permis restent natifs. Les façades entières de choix,
leur acquisition de programme et les fabriques/profils consommateurs restent
requis avant bascule globale. [Périmètre vérifié](docs/build.md#jni-public-phase).

Les [vues publiques de plan/exécution](docs/architecture.md#jni-public-plan-execution)
et le registre adopté BoundSteeringRegistry sont qualifiés dans leur périmètre.
Réutiliser leurs owners, listes empruntées, métadonnées et grants distincts pour
les façades de steering. NativeChoice.Binding désigne les vrais choix des façades
complètes, dont la préparation physique ; réutiliser ces captures dans le profil. Garder les
réponses de composition de la seule observation sélectionnée pour la préférence
publique et requireCompatible pour les politiques physiques. Ne pas recréer
d'autorité/fermeture Java ou de copie anticipée des branches/peers.
[Preuves et limites](docs/build.md#jni-public-plan-execution).

Le [raccord régional commun](docs/architecture.md#jni-common-regional-execution)
et la lecture du plafond de sampling natif sont qualifiés sous JNI20/C25.
Les réutiliser dans la vue publique complète, sans nouveau dispatch par façade,
état d'autorité, plafond Java ou table de handles. Les rôles conservent les
capacités et refus effectifs ; les deux racines d'allocateur protègent les
transferts. [Preuves et limites](docs/build.md#jni-common-regional-execution).
Cela ne remplace pas le raccord des consommateurs et fabriques restant ci-dessous.
Lot courant : consommer les vues qualifiées dans les façades de steering entières.
Report/proposal/
receipt/samples réutilisent ExecutionValues ; engagement/stopped réutilisent les
captures publiques existantes ; l'évitement désigne les populations réelles et les
peers publics leurs autorités effectives. Confronter les opérations régionales
des plans, sessions et phases aux capacités effectives du kernel et de C25 ;
aucun refus UNSUPPORTED ou terminal factice pour contourner une méthode absente.
Préserver les limites et refus applicables ; une vue n'acquiert ni état d'autorité,
ni grant, ni fermeture indépendante. Les consommateurs publics NavigationPlan et
AvoidanceSnapshot doivent partager leurs vrais owners, pas un pointeur C25 ou une
reconstruction depuis leurs valeurs. La fermeture des dépendances doit basculer
fabriques et consommateurs ensemble. Sources Oracle/SWIG/ISO ci-dessous.

Le [registre public de smoothing](docs/architecture.md#jni-public-smoothing-registry)
est maintenant un consommateur qualifié des plans/sessions JNI. Réutiliser
BoundSmoothingRegistry et leurs surcharges typées dans NavigationPlan public,
avec toutes les opérations de smoothing ; ne pas reconstruire registre/callbacks
ou garder un handle C25. La fabrique globale attend la fermeture des consommateurs.
BoundPlan consomme ces méthodes sur les plans statiques/régionaux. La bascule des
fabriques attend les autres propriétaires et leurs consommateurs complets.

Les [trois formes de smoothing](docs/architecture.md#jni-smoothing-forms) sont
qualifiées sur les owners JNI ; réutiliser smooth(input), smooth(input, host),
le registre public et SmoothingValues pour toutes les méthodes du plan public.
Ne pas créer de registre Java temporaire, nouveau grant ou copie du catalogue.
BoundPlan raccorde aussi followingGuide/follow avec le même owner et registre ;
réutiliser ce raccord lors de la fermeture des fabriques/consommateurs.

Le [guide et les observations publiques de suivi](docs/architecture.md#jni-public-following-inputs)
sont qualifiés sur plan/session. Réutiliser followingGuide, l'entrée depuis les
permissions publiques, le défaut intégré et PathFollowing.ProgramSource avec son
RecipeView paresseux. Le registre adopté est maintenant BoundSteeringRegistry ;
les choix doivent encore disposer de façades complètes sur les captures natives.
Ne pas remplacer un choix explicite par les intégrés ou reconstruire ses axes.
Réutiliser BoundPlan/BoundExecution pour les fabriques et consommateurs publics
restants. Pas de seconde identité
de prêt, grant ajouté ou pont de pointeur C25.

Réutiliser le [raccord des peers appliqués et limites de conversion](docs/architecture.md#jni-applied-peer-conversion)
pour composer les permis publics : extraire leurs propriétaires effectifs de la
vue publique, garder les métriques conversion/physique distinctes et ne pas
reconstruire de snapshot depuis Info. BoundExecution consomme ce raccord ; les
fabriques de steering/profil restent à migrer avec leurs consommateurs.

Réutiliser les [opérations communes d'exécution](docs/architecture.md#jni-common-execution)
consommées par BoundExecution ; aucun nouveau dispatch ou owner par
façade. La conversion des permis publics doit garder leurs métriques et désigner
les véritables autorités appliquées. Le raccord régional commun est qualifié ;
sa consommation publique est maintenant dans BoundPlan/BoundExecution. Les autres
exigences de P46 restent dans cette tâche.

- Une seule définition typée des opérations/valeurs en C++, sélection d'exports
  et politiques explicites ; les lecteurs/émetteurs communs dérivent les formes
  répétitives, sans ressaisir champs/signatures. Les politiques JVM restent au
  backend Java ; un backend Rust n'est pas annoncé comme déjà disponible.
- Réutiliser NativeOwner/Call, QueryScope, PMR/grants, codecs/rapports générés et
  les véritables captures. Un objet garde un seul propriétaire natif ; aucune
  table JNI/C25, configuration de recherche factice ou nouvelle autorité.
- Conserver copies/partages/emprunts, révisions/IDs, quotas, threading/réentrance,
  première cause et cleanup une fois. Distinguer statut d'opération, phase et
  diagnostic historique ; une recherche brute n'accorde ni admission ni validité
  physique. Un refus ne rend pas le monde courant compatible par hypothèse.
- Les tailles fixes viennent des contrôles C++ publiés, les métriques des vrais
  propriétaires. Documenter les champs sans équivalent ; ne pas inventer une
  mesure ou assimiler mémoire JVM, ancien wire et mémoire native. Les nouvelles
  déclarations gardent leurs bornes explicites, sans retry/renouvellement implicite.

Raisons : plusieurs schémas/owners parallèles multiplient la maintenance ; la
parité interne seule ne fournit pas les builders publics demandés. Alternatives
écartées : recopier le transport C/FFM, reconstruire les algorithmes ou politiques
en Java, retirer une capacité difficile, déplacer simplement les fichiers ou
créer un framework/générateur par façade. Les formes non représentables refusent
la génération ; les politiques de lifetime/sûreté ne se déduisent pas d'un pointeur.

Sources primaires indépendantes à appliquer aux contrats précis :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[ISO basic.life](https://eel.is/c++draft/basic.life),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html).
RFUI est une référence locale d'organisation, pas une qualification de notre code.
L'architecture dans le périmètre convenu est déléguée ; aucune approbation par étape.

#### Validation et critères de fin

Avant exécution, fixer la famille modifiée et les régressions directes exactes
dans [tools/test/DEVELOPMENT.md](tools/test/DEVELOPMENT.md). Trois à cinq catégories
significatives : composition/consommateurs réels, contrats/compatibilité,
ownership/scopes/causes, ressources exactes et réduites, mutations/refus avant
effet et règlement des reçus. Tests publics avec le vrai produit Windows/Linux,
JDK25 et -Xcheck:jni ; aucune campagne générale par défaut.

Réutiliser arbres/objets/bibliothèques/classes/outils ; javac -h seulement pour les
déclarations natives modifiées, cibles natives explicitement nécessaires. Formatter
C++ write/check, nommage ciblé avec bases existantes et non-parsés explicites ; Java
format/tokens/imports/idempotence. Pas de copie SDK, rapports/caches répétés ou
artefacts runtime implicites. Préserver steering.txt, foxglove, licences, FlameGraph,
Studio et modifications utilisateur.

P46 n'est fini que lorsque les façades/fabriques et le chaînage public complet
composent réellement les mêmes owners JNI, préservent toutes leurs opérations,
et que les anciens exports/writers/imports/tests/scripts/registrations C/FFM devenus
inutiles sont retirés après inspection de build/CI/intégrations. Aucune bascule
partielle ou préférence seule ne clôture cette tâche. Samplers, registration physique
des permis et terminaux coordonnés restent requis dans la fermeture publique,
avec source/repair/provenance, capacités update/reanchor/refresh et quotas existants.
Archiver contexte, décisions,
résultats/limites dans docs/, commit/push par unités cohérentes, puis remplacer
ce bloc seulement lorsque la tâche entière est accomplie. Le backlog global
et l'objectif restent actifs jusqu'à leur qualification complète.
