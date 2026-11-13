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

#### Étape active — autorité JNI et raccord du graphe public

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
Les [sessions physiques JNI](docs/build.md#jni-physical-session) qualifient désormais
ce consumer incrémental et les réparations Ground/Volume/source hôte, 40/40
catégories ciblées Windows/Linux avec régressions directes. Admission/reçus/suivi
et le basculement public restent requis.

**Prochaine action concrète : prolonger NativeSession par la vraie autorité C++**.
Auditer admit/follow/execution/engagement/propose/acknowledge/interruption/pending,
les consumers C/Java et les grants/PMR retenus par MovementExecution. La session
possède déjà le planning et au plus une autorité native ; aucune classe Java
ne doit recréer sa machine d'état. Documenter ownership, conversions, quotas,
causes, publication et trois sources avant code. Même NativeOwner/Call,
QueryScope/CallbackDispatch ; aucune capacité C empruntée. Qualifier commandes
et reçus réels avant d'annoncer une session publique complète. Porter aussi
registres custom, smoothing/suivi et DSL jusqu'à parité publique.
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

#### Action active — admission et autorité d'exécution JNI

U03/U04/U07/U14/U25. Le planning/réparation et les changements immuables sont
raccordés au même noyau ; [contexte, décisions, sources, résultats et limites](docs/architecture.md#jni-physical-session)
sont archivés avec leurs [preuves ciblées](docs/build.md#jni-physical-session).
La prochaine dépendance est l'admission et les commandes de cette même session.
Ne pas revenir à un wrapper C, reconstruire le profil ou copier une séquence
pour produire une seconde autorité.

Auditer navigation/navigation.h, navigation/execution.h, navigation/session.cpp,
les consumers transport/incremental_navigation.cpp et Java NavigationSession /
MovementExecution. Le contrat approuvé reste : planifier/réparer ne remplace ni
ne renouvelle une autorité engagée ; la fermeture refuse les effets ou commandes
non résolus. Les grants référencés doivent rester possédés même après un échec
post-commit ; la publication du graphe résultat Java n'est pas une autorisation
d'effet hôte. Ne pas libérer un grant sur un simple statut terminal.

Décider et documenter avant code le stockage des grants/PMR d'admission/suivi,
les conversions observations/commandes/reçus/engagement et leur comptabilité,
les accès empruntés pendant callback, les tableaux copiés et la première cause.
Réutiliser les convertisseurs mouvement/plan et les mécanismes de support réels ;
aucune liste de racines Java par consumer, aucun JNIEnv durable, aucun retry ou
réémission implicite d'une commande incertaine. Conserver les unités et IDs exacts.
Le nouveau portage doit exposer chaque refus/capacité honnêtement, sans interface
publique aux méthodes factices ou accès à un owner C temporaire.

Fondements primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(dernier propriétaire), [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durée de vie et responsabilité). Ces trois travaux motivent le support ; préciser
les décisions locales et leurs alternatives/limites après audit avant réalisation.
Pas de nouvelle revue utilisateur pour ce raccord déjà autorisé.

Décision locale après audit, avant code :

- NativeSession conserve un unique grant d'exécution séparé du grant de planning,
  avant le membre session pour sa destruction. admit prépare un grant possédé,
  ne l'adopte que si committed, avant publication Java, même en cas de refus
  post-commit. Contrôle fixe explicitement borné ; même PMR agrégée de session.
  Identités d'exécution nulles refusées avant transfert, comme la frontière C.
  Controls conserve son constructeur à trois longs ; admissionBytes lit le
  contrôle natif par méthode additive. Ne pas casser le producteur/consumer
  JNI2 pour exposer une taille (signature JNI exacte, [compatibilité des records
  JLS](https://docs.oracle.com/javase/specs/jls/se25/html/jls-13.html#jls-13.4.27),
  sizeof/ownership selon ISO et Core Guidelines cités plus bas).
- Les méthodes execution/propose/acknowledge/interruption/pending délèguent à
  cette même session C++. Aucun nouvel owner MovementExecution, état Java,
  resoumission ou effet hôte automatique. Report/event/authority/issue et
  MovementStatus/Refusal complets sont copiés. NativeExecution ne contient que
  des valeurs : l'ancien DTO public de reçu/report perd des détails natifs ;
  ne pas convertir par son Status appauvri ou annoncer une parité publique.
- Les commandes copient candidate complet et stamps/flags exacts ; la session
  conserve le modèle de la commande en attente. samplePending utilise le vrai
  sampleMovement, sous grant d'inspection indépendant et scratch borné, sur la
  commande ADVANCE du bon numéro et du monde courant. Aucun crédit d'exécution
  renouvelé. Deux samples complets (contact/accélération compris), pas de courbe
  Java. L'hôte applique atomiquement puis transmet son vrai reçu.
- Engagement et stop sont des captures natives explicites à contrôle borné :
  vrai MovementEngagement (modèle partagé, bounds sous quotas), vrai NavigationStop
  scellé par le natif. Ni plan, monde ou grant retenu par ces preuves. Copie O(1),
  métadonnées VM/allocateur et payload hôte exclus. Pas de reconstruction depuis
  une observation Java forgeable. Le stop reste absent sans interruption appliquée.
- Convertisseurs observation/révision/refus communs, optional effacés vérifiés,
  IDs uint64 conservés. NativeOwner/Call/readPeer/publishPeer/QueryScope existants,
  premier Throwable après résultat complet, Thread Java réelle, pas de JNIEnv
  durable ni callbacks au nettoyage. Les valeurs pures ne créent aucune autorité.

Alternatives écartées : wrapper C, mouvement appliqué depuis JNI, grant sur stack
ou repris sur un statut plutôt que committed, seconde machine d'état Java,
commande assimilée à un reçu, conversion via les DTO publics moins précis,
preuve de stop reconstruite, capture conservant tous les inputs du plan.
Follow/smoothing/avoidance/coordination et les registres qui les composent doivent
encore rejoindre ce même owner ; ne pas créer de méthode factice en leur absence.

Les trois sources primaires ci-dessus ont été reconsultées : Oracle pour les
références/threads et la publication des exceptions, ISO pour les captures
shared_ptr et leur dernier propriétaire, Core Guidelines pour RAII et grants
possédés. Le protocole commande/reçu et les limites viennent du contrat C++
existant, pas d'un nouvel algorithme proposé par le binding.

Fixer avant exécution trois à cinq catégories explicites dans tools/test/DEVELOPMENT.md :
admission sans effet, commandes/reçus exacts et interruption, planning/réparation
pendant autorité existante sans remplacement, refus/causes/quotas/lifetimes et
propriétaire/thread/fermeture. Choisir les régressions directement affectées par
les convertisseurs réutilisés ; pas de campagne globale. Réutiliser arbres,
libs/objets/classes/outils, javac -h séquentiel, aucun SDK ou profil brut nouveau.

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
