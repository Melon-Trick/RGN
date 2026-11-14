# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Queries JNI brutes et sources hôtes

#### Contexte et résultat requis

U03/U04/U05/U07/U14/U25. Le DSL et les algorithmes restent natifs ; Java compose
les mêmes services. Les [factories générées et leurs sessions physiques](docs/build.md#generated-incremental-factories)
constituent la dépendance de cette étape. La [frontière multilangue](docs/architecture.md#generated-language-bindings)
et la [comparaison RFUI](docs/architecture.md#rfui-binding-review) restent applicables.
La migration publique et le retrait C/FFM ne sont pas achevés.

Les façades SearchQuery/SearchRegistry/IncrementalQuery/IncrementalRegistry
consomment encore NativeSearchQuery/NativeSearchRegistry/NativeIncrementalSession/
NativeIncrementalRegistry du runtime FFM. Elles ne peuvent pas recevoir un peer
JNI déguisé en handle C25. Les contextes physiques JNI consomment déjà les mêmes
registries natifs internes ; ne pas reconstruire des registres par terminal.

**Prochaine action concrète : raccorder les queries JNI brutes aux vrais
SearchSpace/RevisableSearchGraph hôtes, puis aux registres intégrés/custom déjà
qualifiés. Livrer des recherches et réparations réelles avant de basculer les
façades/DSL publics et retirer leurs derniers consumers FFM.**

#### Décisions et vérifications de la tranche

- Inspecter ensemble les interfaces publiques Java, les propriétaires C/FFM encore
  consommés, les headers planning/search.h, search_graph.h, incremental_search.h,
  les peers JNI existants et leurs scripts/tests. Conserver les capacités de
  source, reports, copies, mutation et diagnostics ; pas de réduction au prototype.
- Adapter SearchSpace et RevisableSearchGraph par leurs contrats C++ réels.
  Réutiliser Call/CallbackDispatch/QueryScope, budgets et conversions déjà possédés,
  sans recopier leurs lifecycle, inventaire de champs ou générateur. Les upcalls
  hôtes ont leurs politiques de borrow/propriété explicites ; les records/codecs
  partent des déclarations via les lecteurs/émetteurs communs.
- Chaque query possède source/captures, grant, ressource et vrai query/session
  dans un ordre de destruction vérifié. Un snapshot révisable est partagé,
  jamais copié entièrement par agent. Le scope de callback expire, le workspace
  conservé reste distinct. Pas de JNIEnv conservé ni appel sur un worker arbitraire.
- Les sources exposent leurs révisions, complétude et erreurs. Une énumération
  refusée/tronquée ne devient pas NO_PATH. Identités uint64 intactes ; compteurs
  longs bornés ; coûts exacts, capacités et règles natives conservés. La query
  ne confère aucune admission ou autorité de mouvement.
- Garder la publication complète ou vide sous caps de sortie et même crédit,
  sans retry, renouvellement implicite de grant, résultat partiel ou fallback.
  Les mutations gardent candidat/ancien état et les règles d'adoption irréversible.
- Basculer les consommateurs d'un owner ensemble, après preuve réelle. Retirer
  glue/déclarations/registrations remplacés avec leurs build/tests/docs, sans
  supprimer les exports C25 encore utilisés. Ne pas réappliquer l'ancien stash
  ABI26 ou inventer un nouveau transport universel préalable.

Raisons : les sources hôtes et le propriétaire de la query doivent survivre aux
façades créatrices ; un générateur ne déduit pas cette politique. Une seule
chaîne native évite des algorithmes et protocoles divergents entre bindings.
Alternatives écartées : wrappers autour de handles C25 pour simuler JNI,
réécriture d'algorithmes en Java, sérialisation JSON des appels ou duplication
complète de l'adaptation par famille. Le futur Rust repart des contrats/lecteurs
natifs, pas de la projection JNI ni d'un module vide créé maintenant.

Sources indépendantes à confronter aux formes concrètes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions, threads),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps et limites des callbacks/directors),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations communes) et
[ISO PMR](https://eel.is/c++draft/mem.res)
(durée de vie des ressources). Aucune de ces sources ne prouve le runtime RGN.
Consulter les sources algorithmiques de [docs/kernel.md](docs/kernel.md#incremental-family)
si la tranche révèle une question de sémantique du solveur.

#### Projection concrète retenue

Les nouveaux terminaux utilisent un peer JNI de query possédant le vrai
SearchQuery ou IncrementalSearchSession (exclusifs), les références de source/
registre, le grant courant et, si une exception rend l'adoption incertaine,
le grant candidat conservé jusqu'à destruction. Le rapport de chaque famille
reste typé. RawValues/les codecs viennent des headers ; SWIG émet les signatures
techniques, avec rôles de résultat/owner explicites. Les publications d'owners,
causes et listes restent des politiques JNI : construction entière sous le même
Call, puis transfert de la cause seulement après réussite du résultat Java.
Aucun nouveau protocole Call/NativeOwner, schéma C ou algorithme.
Le même producteur émet aussi les callbacks hôtes et leurs descripteurs depuis
les rôles Source/Graph vérifiés. Le runtime conserve seulement les MethodIds
sélectionnés ; pas de seconde liste de signatures JNI manuelles dans Host.

Les deux adaptateurs de source partagent leur metadata, dispatch et scopes.
Chaque émission est suspendue pendant le sink natif ; les refus du sink et des
ressources restent latched. La limite callback couvre ensemble visites et scratch.
La copie complète reste bornée séparément des données du solveur, comme le contrat
public actuel. Les grants candidats ne deviennent courants qu'après adoption ;
ils survivent aux enfants déjà adoptés même en cas d'exception opaque.
Les contrôles publiés donnent les tailles fixes nécessaires à des caps réalistes.
Une mutation réserve aussi le contrôle du grant candidat et du nouvel adaptateur
avant allocation. Une erreur du candidat avant adoption conserve le snapshot et
le grant précédents, avec cause historique observable ; elle ne marque pas
artificiellement terminal un solveur encore valide dans son ancien graphe.
Après adoption, une erreur interdit la publication du nouveau résultat.
Les sources JNI/Clang/SWIG citées plus haut motivent ces politiques ; alternatives
écartées : changer Call commun, garder un Call éteint pendant le marshalling,
copier le graphe ou compter sur le GC pour détruire l'état natif.

#### Qualification et fin de tranche

Avant exécution, fixer les commandes exactes dans tools/test/DEVELOPMENT.md.
Seulement la famille modifiée et ses régressions directes, vrai rgn_java,
Windows/Linux JDK25/-Xcheck:jni ; trois à cinq catégories significatives :

1. Génération/compatibilité : champs et signatures issus des headers, formes
   inconnues refusées, sorties possédées et gardes Gradle/CMake/chargeur.
2. Composition réelle : statique puis incrémentale, intégrés/custom, graphes
   hôtes et copies réelles ; aucune copie d'algorithme Java.
3. Ownership/scopes : captures après fermeture autorisée, exceptions/null,
   première cause et cleanup une fois ; thread/réentrance/borrow expirant.
4. Ressources : caps zéro/exacts, budget cumulatif, mémoire/sortie bornées,
   source incomplète et énumération interrompue sans faux succès.
5. Réparations : update/reanchor/refresh et refus de capacités, graphe partagé,
   révisions stables, refus préalable et échec après adoption, aucune route périmée.

Réutiliser les arbres/objets/bibliothèques/classes/outils. javac -h seulement pour
les nouvelles déclarations natives ; cmake --build --target rgn_java uniquement,
liaison terminée avant JVM. Pas de campagne kernel/Studio, nouveau SDK par essai
ou archive brute. Formatter C++ write/check, naming ciblé avec bases existantes,
fichiers modifiés non parsés explicites ; Java tokens/imports/idempotence.
Préserver licences, FlameGraph, Studio, worktrees, docs/edgn/steering.txt et
test/integrations/foxglove. Supprimer seulement les stages/preuves possédés inutiles.

Après qualification : archiver contexte/résultats/limites dans docs/, commit/push
cohérent, puis remplacer ce bloc. Autres collections/sous-chaînes, sources custom/
sampler, registration physique des permis, terminaux coordonnés, façades/DSL
publics et retrait C/FFM restent requis. Ne pas déclarer P46 ou l'objectif complet
à la seule livraison de ces queries.
