# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. Le DSL et les services restent C++ ; les bindings
permettent la même composition sans résolution ou algorithme dupliqué en Java.
Les headers font autorité. Les choix d'architecture dans le produit sont délégués :
documenter raisons, alternatives, limites et trois sources indépendantes pertinentes,
puis réaliser sans nouvelle validation étape par étape.

La [comparaison concrète RFUI](docs/architecture.md#rfui-binding-review) retient
les frontières produit natif/binding/application, la génération et ses contrôles ;
son entrée Java/C++ gdx-jnigen n'est pas l'autorité de RGN. La chaîne RGN reste
contrats C++ → sélection/politiques explicites → backend → même kernel.
Les [factories statiques internes](docs/build.md#generated-search-factories)
sont la dépendance qualifiée de cette étape. JNI3/C25 coexistent ; la migration
publique complète, les autres familles et le retrait C/FFM restent requis.

#### Étape active — factories incrémentales et mutations réelles

**Prochaine action concrète : raccorder IncrementalSearchFactory et ses sessions
custom au vrai registre JNI et aux consommateurs NavigationSession. Réutiliser
les lecteurs/codecs et mécanismes éprouvés ; ne pas repartir dans une nouvelle
étude du frontend ou un prototype scalaire.**

Inspecter ensemble IncrementalSearchSession/Factory, IncrementalAlgorithm, le
transport encore consommé, NativeSession et NativeChanges avant de fixer la
projection. Le contrat natif inclut update, reanchor et refresh ; les deux dernières
capacités peuvent exiger un restart. Ne pas les faire disparaître parce que le
binding statique ne les possédait pas. Le public doit conserver ses possibilités.
Fixer les décisions précises dans ce bloc avant code, avec leurs sources.

#### Décisions du raccord en cours

- Réutiliser le même RegistryState JNI, son cycle de vie et son quota de slots
  pour les deux familles ; aucune racine incrémentale parallèle. Extraire le
  storage/retirement commun du lifecycle, garder les états statique/incrémental
  typés et leurs vues dans leurs familles. Le [storage commun](docs/build.md#binding-factory-storage)
  est maintenant qualifié dans la vraie query statique. CallbackMemory reste un mécanisme
  commun ; aucun programme de recherche n'entre dans le support.
- La projection incrémentale dérive les valeurs et opérations des vrais headers,
  avec le même émetteur de codecs que la famille statique. Les records purement
  techniques de rapport n'inventent pas de chiffres de transport : les champs
  sans équivalent dans cette vue empruntée sont explicitement non applicables.
- Chaque callback de mutation porte le graphe/requête/grant candidats et le batch
  partagé, sans copie complète. Un descendant adopté devient irréversible ; un
  refus contradictoire du parent devient un épisode accepté mais terminal en
  erreur. Les descendants non adoptés sont retirés avant que l'ancien grant
  puisse disparaître. Refus préalable sans adoption garde les données existantes.
- Conserver les capacités movingStart/refresh, les bornes de changedState et les
  identités de délégation ; source/arcs/consommateurs utilisent les scopes communs.
  Aucun handle C25 ou code d'algorithme Java ne participe à cette chaîne.

Justification : propriété/grants de IncrementalSearchSession et contraintes JNI
relues ; PMR impose la survie de l'upstream, les références JVM imposent la
séparation borrow/owner, SWIG ne déduit pas une transaction opaque. Sources
indépendantes : [ISO PMR](https://eel.is/c++draft/mem.res),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html).
Alternatives écartées : rollback fictif après adoption d'enfant, duplication
complète du générateur et du lifecycle, réutilisation du transport C comme backend
JNI. Ces décisions ne valent pas qualification ; les cinq catégories restent dues.

#### Contraintes et décisions déjà applicables

- Réutiliser ValueGraph/CppCallables et les émetteurs JNI communs ; pas de second
  inventaire de champs/signatures, parseur C++ maison, codec complet copié par
  famille ou IR universelle sans consommateurs. La sélection décrit les rôles et
  politiques. Une forme non classée refuse la génération et le build vérifie ses
  sorties. Génération explicite, aucun téléchargement/build implicite en production.
- Garder C++ autonome, règles JVM dans le backend Java. Le futur Rust part des
  contrats et mécanismes natifs indépendants, jamais du header de projection JNI
  ou du transport C25. Aucun module de langage vide ou nouvel ABI universel.
- Réutiliser NativeOwner/Call/CallbackDispatch, PMR et grants. Pas de nouvelle table
  de pointeurs. État distinct par session, captures de graphe immuables, contexte
  de callback distinct du workspace conservé et du scratch expirant. Pas de JNIEnv
  conservé ou transfert de borrow/thread silencieux.
- Le cleanup d'un State retourné avant exception reste obligatoire même si Call
  a déjà une cause. Une première erreur ne doit pas désactiver son retirement.
  Échec secondaire contenu et observable, fermeture une fois, aucune levée après
  destruction d'un peer laissant NativeOwner conserver une adresse libérée.
- Les mutations restent des transactions du propriétaire incrémental existant.
  Refus préalable conserve les données, sans prétendre les valides dans un nouveau
  monde. Adoption acceptée invalide l'ancienne publication ; un échec ultérieur
  ne fabrique pas de rollback d'état hôte opaque. Un grant d'épisode nouveau est
  explicite ; ni no-op, callback, update ignoré ni délégation ne le renouvellent.
- Conserver identités stables, révisions graphe/requête, coût scalaire exact et
  règles des vrais LPA*/D* Lite/D*. Remesh sans correspondance = restart explicite.
  Ne pas copier les algorithmes dans Java/support, ni ajouter un cas par fixture.
- Graphes/changements partagés, pagination et capacités relèvent des propriétaires
  existants. Ne jamais convertir un handle C25 en peer JNI. Basculer les consumers
  ensemble ; retirer glue/déclarations/registrations remplacés seulement après
  migration réelle. La coexistence actuelle n'est pas l'architecture finale.
- Les enfants partagent caps/grants/mémoire et ledger borné ; pas de graphe copié
  par agent, résultat partiel admis, retry ou croissance implicite de budget.
  Une recherche ne publie ni mouvement ni autorité à elle seule.

Alternatives écartées : fournir seulement les builtins, recopier l'adaptation
C/FFM en JNI, changer l'algorithme pour contourner un binding manquant, remplacer
les opérations typées par un transport opaque JSON.

Sources primaires à confronter aux formes concrètes :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO function](https://eel.is/c++draft/func.wrap.func) et
[memory_resource](https://eel.is/c++draft/mem.res).
Compléter avec les sources algorithmiques des [contrats incrémentaux](docs/kernel.md#incremental-family)
si le raccord révèle un problème de sémantique du solveur. Deux pages ISO ne
comptent pas comme deux travaux indépendants ; aucune source ne prouve le code RGN.

#### Qualification attendue

Définir les commandes exactes et régressions directes dans tools/test/DEVELOPMENT.md
avant exécution. Seulement famille modifiée et consommateurs directs, vrai
rgn_java, Windows/Linux JDK25/-Xcheck:jni. Cinq catégories :

1. Génération/dérive : DTO/opérations depuis C++, valeurs/exports inconnus refusés,
   retrait possédé, compilations réelles et garde de compatibilité.
2. Composition : factories custom et builtins, vraies sessions physiques et captures
   partagées après fermetures autorisées, sans algorithme Java.
3. Ownership/scopes : états distincts, fermeture partielle/exception, première cause,
   workspaces/scratch/consommateurs expirants, thread/réentrance refusés.
4. Ressources/délégation : caps nuls/exacts, mêmes crédits et octets, scopes de
   mutation et enfants sous quotas ; refus ignoré reste un refus.
5. Mutations : update/reanchor/refresh, capacités non supportées, changements
   immuables partagés, refus avant adoption et échec après adoption, budgets
   d'épisode explicites et résultat physique réparé.

Ne pas qualifier l'incrémental avec la seule preuve statique. Pas de campagne
complète, nouveau SDK, exécutable natif hors scope ou faux audit global.
Formatter C++ write/check et naming des unités touchées avec bases existantes ;
fichiers modifiés non parsés explicites. Java format/tokens/imports/idempotence.
Réutiliser arbres/objets/bibliothèques/classes/outils ; retirer seulement stages
et preuves brutes inutiles après contrôle canonique. Préserver FlameGraph,
Studio, licences, worktrees, docs/edgn/steering.txt et test/integrations/foxglove.

Après cette famille : autres collections/sous-chaînes, sources custom/sampler,
registration physique des permis et autres terminaux coordonnés, puis queries,
factories et DSL publics. Retrait FFM/C après leurs derniers consumers ; ne pas
réappliquer le stash ABI26 non qualifié ou les anciens lots manuels retirés.
Après unité validée : archiver contexte/décisions/preuves/limites dans docs,
commit/push segmentés, puis remplacer ce bloc courant entier. Aucun journal clos
ici, ni réduction de P46 ou du backlog 17/22 à une qualification partielle.
