# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une validation ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U07/U14/U25. L'utilisateur demande une architecture professionnelle et
autorise la refonte des bindings. [JNI direct est retenu](docs/architecture.md#jni-binding-refoundation).
Le DSL, les modèles, résolutions et algorithmes restent C++ ; Java donne le même
contrôle sur configurations, quotas, callbacks, diagnostics, requêtes et exécution.
La parité publique complète reste le résultat requis, pas un ensemble de probes
internes. Garder le produit unifié et supprimer les anciens chemins après leurs
derniers consommateurs, sans publication d'un SDK partiel comme produit achevé.

Le [support JNI commun](docs/architecture.md#jni-common-support), les
[valeurs publiques/chargeur](docs/build.md#jni-public-values), les
[modèles/préparations](docs/build.md#jni-movement-owners), le
[catalogue](docs/build.md#jni-catalogue-owner), la
[sélection](docs/build.md#jni-selection-owner), les
[choix de steering](docs/build.md#jni-steering-choice-owner) et les
[profils](docs/build.md#jni-profile-owner) sont disponibles dans leur périmètre.
Le profil possède les vraies configurations/requêtes C++ et capture les mêmes
modèles/variants ; sa qualification interne ne ferme ni les contextes ni le DSL.
Le [volume sparse JNI](docs/build.md#jni-volume-owner) possède maintenant le
vrai shared_ptr<const Volume> et ses requêtes, avec callbacks synchrones et quotas.
Sa factory publique reste à porter. Ce propriétaire est la
dépendance à utiliser dans NavigationBuilder::volume ; ne pas recréer sa géométrie.
La [politique externe du profil](docs/architecture.md#native-profile-request-policy) est
native. Les [types de collections](docs/architecture.md#jni-erased-input-types)
sont vérifiés avant opérations JNI spécialisées, sans coercition.

JNI2/C25 dans l'unique bibliothèque ; les autres familles restent FFM pendant
leur migration. Aucun backend de production sélectionnable ou mux FFM/JNI.
L'essai ABI26 non qualifié reste au stash b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ;
provenance dans docs/build.md. Ne pas le réappliquer aveuglément.

#### Étape active — contextes JNI et raccord du graphe public

Le [raccord JNI Volume/profil/contexte/requête/plan statique](docs/build.md#jni-context-plan-owners)
utilise maintenant NavigationBuilder::capture et les vrais propriétaires C++,
avec grant/PMR possédés par le plan et séquences physiques copiées. Ses 30/30
catégories ciblées ne qualifient pas les terminaux publics ou l'admission.

Le [raccord Ground JNI](docs/build.md#jni-ground-owners) ajoute les vrais mesh
raster/import/reuse/pages et GroundSampling multi-états/vue topologique empruntée
au même NativeContext et aux mêmes requêtes/plans. 34/34 catégories ciblées passent,
avec refus work/scratch, frames WORLD et durées de vie. Le
[dispatch technique](docs/build.md#jni-common-callback-dispatch) est partagé avec
les modèles ; aucune autorité ou factory publique complète n'est prétendue.

La [composition JNI Ground/Volume](docs/build.md#jni-source-composition) capture
maintenant ports/transferts/placements et acquiert GroundSampling par corps dans
la même chaîne ; 34/34 catégories ciblées passent avec ses régressions directes.
Le [refus mémoire du sink Ground](docs/build.md#jni-ground-sink-refusal) conserve
son statut natif, tandis que la vraie cause hôte reste identique.

Le [Volume externe JNI](docs/build.md#jni-external-volume) utilise maintenant le
même contrat Volume C++ et les mêmes contextes/plans que le sparse intégré,
avec IDs hôtes et callbacks possédés, contrôles séparés et 60/60 catégories ciblées
passant sur les deux OS avec leurs régressions directes. Le
[support des causes imbriquées](docs/build.md#jni-nested-exception-owner) est commun.

La [source physique hôte JNI](docs/build.md#jni-movement-source) partage maintenant
le catalogue natif dans les mêmes contextes/requests/plans : 40/40 catégories
ciblées passent sur les deux OS, physique imbriquée et causes hôtes comprises.
presence/incoming sont portés ; leur consumer incrémental reste à qualifier.

**Prochaine action concrète : raccorder la vraie NavigationSession C++** depuis
NativeAgentRequest, pour qualifier la réparation avec Ground/Volume/source hôte
et les capabilities optionnelles de cette dernière. Auditer navigation.h/session.cpp,
les consumers C/Java et les vrais owners de grants/worlds/graphes ; documenter
ownership/quotas/rapports et trois sources avant code. Même NativeOwner/Call,
QueryScope/CallbackDispatch, aucune session parallèle ou capacité C empruntée.
Conserver le contrat approuvé : planning et au plus une autorité existante,
jamais renouvelée ou remplacée implicitement. Porter aussi registres custom,
admission/suivi/smoothing et DSL jusqu'à parité publique.
Les registres intégrés JNI existent mais leurs extensions custom restent à migrer ;
aucune factory isolée ne doit emprunter une capacité C temporaire.

Les inputs des contextes capturent les snapshots C++ par le protocole commun,
avec owned geometry/model/profile/registry et callbacks auprès de leurs vrais
objets natifs. Aucun owner ne conserve une façade fermable source ou une liste
de racines par consumer. Planning/current world restent distincts ; la réparation
ne remplace pas une exécution engagée ni son grant. Admission, commandes et reçus
réels doivent conserver le même propriétaire du mouvement.

L'entrée atomique de NativeProfile n'est pas un builder fluent qualifié. Le DSL
public doit capturer à chaque mutation, utiliser le builder C++ existant et son
grant explicite, conserver premier refus/fermeture/seal. Ne pas garder les façades
sources jusqu'à build. Le sampler indépendant doit être réellement sélectionnable
dans le builder commun lors du basculement public ; les checks physiques riches
historiques restent dans l'audit de parité. Aucune section silencieusement ignorée,
méthode factice, interface publique à opérations non implémentées ou succès de
substitution. Les réglages/algorithmes ne sont pas réimplémentés en Java.

Documenter ici AVANT code chaque nouveau contrat local : propriété, publication,
conversions, mémoire/travail/concurrence, rapports, consumers, alternatives,
limites et trois sources indépendantes pertinentes. L'architecture est déléguée :
implémenter sans nouvelle revue à chaque étape ; demander seulement une intention
produit manquante ou un vrai changement de périmètre. Les sources ne prouvent pas
le code ; qualifier les vrais chemins et capacités explicitement.

Fondements à relire pour les détails nouveaux : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Plusieurs pages Oracle ne constituent pas trois travaux indépendants.

#### Décision active — sessions JNI et réparation physique

La source physique hôte expose désormais les callbacks optionnels, mais les plans
statiques ne consomment pas presence/incoming. Le raccord du vrai terminal
NavigationSession est donc la prochaine dépendance pour les qualifier et avancer
vers la parité, avant de prétendre une factory publique complète.

Auditer navigation/navigation.h, navigation/session.cpp, MovementSearchGraph,
les consumers C et navigation/session/NavigationSession.java. Réutiliser les
NativeContext/Profile/AgentRequest/World/Registries et l'ordre de destruction de
PlanPeer : objets natifs avant PMR/grants/inputs. Les révisions source/graph/request
et les mondes planning/live doivent rester distincts ; l'update accepté conserve
son vrai grant, même si la préparation échoue ensuite. Source topologique partagée,
progression et quotas isolés ; pas de graphe ou algorithme Java.

Le contrat d'autorité est déjà approuvé. Le même owner doit conserver la session
et au plus une MovementExecution existante ; planifier/réparer n'actue rien et
ne remplace ni ne renouvelle une autorité engagée. Une tranche interne de planning
ne doit pas implémenter une interface publique de session avec commandes factices.
Identifier le chemin de raccord à l'admission et aux reçus, sans dupliquer leurs
machines d'état. Les registres custom et le DSL public restent aussi requis.

Avant code : décision locale sourcée (au moins trois travaux indépendants),
alternatives/limites, ownership et quotas de conversion/contrôle/payload, erreurs,
versions et publication via le support commun. Puis noms exacts et trois à cinq
catégories dans tools/test/DEVELOPMENT.md : vrais terminaux et réparations sous
quotas avec Ground/Volume/source hôte, capacités absentes refusées honnêtement,
captures/fermetures et échecs, plus régressions directes seulement. Réutiliser
arbres/objets/libs/classes, javac -h séquentiel, aucun SDK copie ou campagne globale.

Audit effectué : AgentPlanRequest::planning/openSession compose les snapshots
séparés et le vrai NavigationSession. update/reanchor indiquent committed, même
en cas d'échec post-adoption ; le grant référencé doit rester vivant. Le natif
possède déjà sa seule MovementExecution, aucun contrôleur Java n'est nécessaire.

- NativeChanges possède le vrai SearchChangeSet immuable. Factory native sous
  caps input/work/PMR/peer, copie d'IDs uint64 par blocs fixes, tri/dédoublonnage
  uniquement par le builder C++. Partages et captures O(1), pas de batch reconstruit
  par agent. Pages copiées bornées explicites, aucune racine ou prêt C.
- NativeAgentRequest.planning capture immédiatement un vrai World possédé,
  distinct de in/live. NativeSession possède requête/config/context, live/snapshot,
  grant courant et PMR avant son unique session C++ dans l'ordre de destruction.
  Le grant de remplacement est préparé avant update/reanchor puis adopté si et
  seulement si committed, avant publication Java ; l'ancien n'est jamais remboursé.
- Le lot porte report/advance/cancel, update/reanchor, path/ports et séquence
  préparée réels. NativeSession reste un owner JNI interne, pas une implémentation
  factice de l'interface publique NavigationSession. La même instance C++ recevra
  ensuite admission/reçus/smoothing/suivi ; aucun owner d'exécution concurrent.
  Fermeture devra refuser une autorité non résolue avant tout futur raccord.
- Rapports copiés : statuts d'opération/disposition/committed séparés du snapshot
  courant, source/graph/request, épisode, métriques réelles, planning/live distincts.
  Les changements complets restent une obligation du publisher, pas une inférence.
  Source presence/incoming exercés par les vrais solveurs ; UNSUPPORTED conservé.
- QuotaResource garde ses flags latched. Pour un owner persistant, un petit
  adaptateur PMR local observe la cause de la dernière opération sans réinitialiser
  le quota, ses compteurs ou les grants. Sinon un refus de préflight temporaire
  pourrait polluer les rapports suivants. Il délègue chaque allocation/libération
  au même quota, conserve le type LimitExceeded vs bad_alloc, O(1) contrôle, aucune
  table d'allocations ou nouvelle politique d'allocation. Refus terminal mémorisé
  seulement si le vrai terminal est failed ; une update refusée garde l'ancien état.
- Même NativeOwner/readPeer/Call/publishPeer et convertisseurs mouvement/plan,
  World/QueryScope existants. Les sources ne sont pas clonées. Premier refus/cause,
  fermeture/reentrance/Thread et budgets explicites, aucun callback au nettoyage.

Alternatives écartées : tableaux Java de deltas par session, grant sur stack ou
libéré après commit, snapshot assimilé au live, nouvelle machine d'état Java,
inspection qui renouvelle le budget, fake interface publique partielle, reset des
flags du quota pour masquer un refus. Le lot de planning ne qualifie pas encore
commandes/autorité ou DSL public ; ces obligations restent dans le même P46.

Trois travaux indépendants relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/threads/publication), [draft ISO shared_ptr et memory_resource](https://eel.is/c++draft/util.smartptr.shared)
(partage et upstream ; section mem.res.public consultée pour la délégation),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durée de vie et responsabilité). Aucun nouvel algorithme : LPA*/D* Lite/D* et
leurs limites sont ceux du kernel déjà qualifié. Fixer scope exact avant tests.

#### Contrats de migration à appliquer

- NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
  communs. Copier le vrai owner natif avant fin d'emprunt. Aucun begin/end ou prêt
  par famille ; rollback jusqu'au graphe résultat Java entièrement construit.
- Call/invoke protège les opérations propriétaires ; invokeValue laisse les
  valeurs pures utilisables dans un callback. Préserver première cause hôte et
  premier refus ; acquitter une cause seulement après publication vérifiée.
  Ne jamais assimiler une erreur hôte à notre exception technique de quota.
- Réutiliser UTF-8 exact et mappings d'issues. QueryContext conserve les accès
  MemorySegment/Arena vérifiés, avec le vrai budget/scratch et sans Linker/stub
  FFM ou JNI par octet. Fermer les vues avant libération du stockage C++.
- Captures de modèles et pose samplers utilisent les mêmes propriétaires C++ et
  ressources possédées. JavaVM est conservée, JNIEnv obtenu par appel/thread ;
  aucune dépendance à un environnement JNI expiré, aucun callback lors du cleanup.
- Une inspection retourne des valeurs ; une capture de capacité est explicite,
  avec quota et fermeture. Révisions et permissions restent leurs valeurs natives,
  sans relâchement physique ou renouvellement de budget/autorité implicite.
- Conserver politique de setup/réparation externe dans NavigationProfile, pas un
  masque Java/JNI dupliqué. Un owner partagé ne prouve pas la sûreté concurrente
  de ses extensions hôtes ou l'admission d'un mouvement.

#### Qualification et fin de tâche

Fixer les noms exacts et scopes dans tools/test/DEVELOPMENT.md AVANT exécution.
Trois à cinq catégories significatives par comportement, composant modifié et
régressions directes seulement. Exercices sur vrais owners et consumers, callbacks,
quotas/versions/captures et reçus ; pas seulement des signatures ou snapshots.
Une tranche interne ne qualifie pas le terminal public avant son raccord cohérent.

Windows puis Linux, -Xcheck:jni, javac -h et versions. Java compilé séquentiellement
entre OS ; si main/headers sont inchangés, réutiliser classes/JAR et compiler les
seuls tests modifiés. Construire buildProduct/targets choisis, jamais buildNative
ou ancienne campagne complète par défaut. Format C++ épinglé write/check, naming
sur bases finales avec non-parsés explicites ; Java tokens/idempotence/imports.

Puis porter recherche/incrémental, smoothing/steering/avoidance, coordination,
DSL et tous leurs consumers jusqu'à parité. Auditer builds/CI/scripts/tests/docs
avant suppression FFM/C obsolète, retirer leurs dernières racines et fixtures
techniques doublonnantes. Aucun alias mort, retry caché ou chemin concurrent.
P46 et le total 17/22 restent ouverts tant que le résultat global manque.

À chaque unité validée : contexte/décisions/preuves/limites en docs/, commit/push
cohérents et segmentés, puis remplacer son contexte actif. objectif.md ne devient
pas un journal des lots clos. Aucune revendication CPU/RSS sans mesure comparable.

#### Ressources et fichiers préservés

Réutiliser arbres, objets/libs, classes et outils ; aucun SDK copié par tentative,
archive brute ou writer runtime implicite. Garder FlameGraph, Studio/fixtures
utiles et licences/provenances. Ne pas modifier/stager docs/edgn/steering.txt ni
modifier test/integrations/foxglove. Retirer seulement les sorties inactives
possédées après jobs terminés et vérification canonique/non liée/non suivie ;
jamais les autres builds, worktrees, sauvegardes ou fichiers utilisateur.
