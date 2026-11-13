# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. L'utilisateur demande des bindings professionnels
avec le même contrôle que le C++, et autorise leur refonte. [JNI direct est retenu](docs/architecture.md#jni-binding-refoundation).
Le DSL, les modèles, résolutions et algorithmes restent natifs. Java doit composer
leurs configurations, quotas, callbacks, diagnostics, requêtes et exécution.
La parité publique complète est le résultat requis ; les probes internes ne sont
pas un SDK achevé. Retirer les anciens chemins après leurs derniers consommateurs.

Les [propriétaires et mécanismes JNI communs](docs/architecture.md#jni-common-support),
les modèles/catalogues/profils, la géométrie, les contextes et les plans sont
raccordés dans leur périmètre. La [session physique](docs/build.md#jni-physical-session),
son [autorité d'exécution](docs/build.md#jni-execution-authority) et la
[reprise après arrêt observé](docs/build.md#jni-stop-recovery) utilisent les vrais
builders/owners C++, leurs grants et leurs observations. Ces archives portent
contexte, décisions, sources, résultats et limites ; ne pas refaire ce journal ici.

JNI2/C25 dans l'unique bibliothèque. Les autres familles restent FFM pendant
leur migration ; aucun backend de production sélectionnable ou mux FFM/JNI.
L'essai ABI26 non qualifié reste au stash b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c :
ne pas le réappliquer. Les constructeurs JNI2 existants restent compatibles ; une
vraie rupture publique requiert son garde de compatibilité.

#### Étape active — capacités du monde et suivi physique JNI

Le [registre de steering JNI](docs/build.md#jni-steering-registry) partage le vrai
service, ses extensions/validateurs et quotas, et utilise le même NavigationBuilder
pour les profils/choix natifs. Les snapshots sont complets ; diagnostics et
statistiques natives restent distincts des compteurs wrapper. Contexte, décisions,
sources, preuves et limites sont archivés en docs/ ; ne pas les répéter ici.
Ce service produit une préférence, pas une autorisation ou une preuve physique.

**Prochaine action concrète : auditer l'ownership/capacité World et les consumers
follow existants, puis inscrire la décision locale avant code.** World JNI est
actuellement final et implémente MovementWorld ; NativeContext/Request/Plan/Session
possèdent des shared_ptr vers ce type concret et utilisent ses observers/reset.
Le suivi orienté exige SteeringMovementWorld/SteeringFollowingWorld et parfois
PathSteeringProgramSource. Ne pas déclarer ces interfaces avec des observations
ou vérifications factices pour restaurer une compilation.

Lire steering_execution.h, path_following.h, les implémentations du suivi et de
NavigationPlan::follow / NavigationSession::follow, le World JNI/support commun,
les consumers transport, les contrats hôtes Java existants et leurs tests. Préparer
un raccord polymorphe avec une seule propriété des callbacks/ressources et les
capacités explicitement fournies par l'hôte, compatible avec le monde de planning
et le monde courant distincts. Les snapshots/peers existants doivent conserver
leurs durées de vie, première cause et observations de quotas ; pas d'adaptateur
physique parallèle, downcast permissif ou hiérarchie offrant de fausses capacités.

Raccorder réellement les contrats nécessaires : frame et observation de steering,
endpoint/guide, physique complète orientée/contacts, pose/forecast, et variantes
coasting/boundary uniquement sous capacités correspondantes. Le contrôle de
translation simple ne remplace pas un sweep orienté continu. Une observation
Java ou une préférence ne fabrique pas de preuve ; les checks gardent leurs
révisions, corps, crédit/scratch et refus natifs. Aucun effet hôte dans ces queries.

Puis composer le suivi dans les mêmes builders/plans/sessions : partager le
RegistryState natif déjà possédé (alias shared_ptr standard), les choix et modèles
réels, les permissions liées à l'exacte séquence et l'unique MovementExecution.
Auditer quel grant est conservé par chaque terminal avant de choisir sa durée de
vie ; ne pas présumer que follow emprunte seulement son budget comme smooth.
Adopter sur committed avant publication Java, sans renouveler/remplacer une
ancienne autorité ou perdre une commande en attente. Préparation, admission,
commande et reçu doivent garder leurs responsabilités existantes.

Les programmes acquièrent uniquement la branche choisie, via les vrais bind et
sources synchrones ; raccorder les observations différées hôtes avec les mêmes
mécanismes JNI et quotas, sans conversion des branches inactives ou fallback.
Les settings/permissions du profil restent la source native, pas un masque ou
algorithme Java. Statistiques, causes, refus et scopes expirés restent inspectables.

Avant chaque nouveau contrat, documenter ici propriété/conversions/quotas/
publication/erreurs/concurrence, raisons, alternatives et limites. Reconsulter
au moins trois travaux primaires indépendants :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared)
(ownership/ressources), [C++ Core Guidelines RAII et interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durées de vie/capacités). Les contrats physiques et calculs restent ceux du noyau
existant ; consulter leurs travaux primaires si un calcul devait changer.
Architecture déléguée : pas de nouvelle validation étape par étape dans ce périmètre.

La parité publique demeure requise, dont contrôle WorkContext complet des
extensions et basculement cohérent factories/DSL/consumers. Cette étape ne ferme
ni l'évitement/coordination JNI ni les registres de recherche custom.

#### Contrats communs à appliquer

NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
uniques. Copier le vrai owner natif avant fin d'emprunt ; rollback jusqu'au graphe
résultat Java entièrement construit pour un nouveau peer. Une mutation native
déjà commise conserve son ownership même si la publication Java échoue ; ne pas
simuler un rollback ou libérer un grant adopté. Pas de begin/end ou prêt par famille.
Call/invoke protège les opérations propriétaires ; invokeValue autorise les
valeurs pures dans un callback. Première cause hôte et premier refus conservés,
acquittement seulement après publication vérifiée. Ne pas confondre cause hôte
et exception technique de quota. QueryContext expose le vrai crédit/scratch via
ses vues vérifiées, fermées avant libération ; aucun Linker/stub FFM ou JNI par octet.

Les objets capturent les vrais snapshots/modèles/configurations immédiatement,
sans garder les façades sources jusqu'à build ou une liste de racines par consumer.
Planning/current world distincts ; réparation/smoothing ne remplacent pas une
exécution engagée ou son grant. Un owner partagé ne prouve pas la sûreté concurrente
d'une extension. Permissions, coûts, révisions et capacités restent ceux du noyau.

#### Qualification et suite

Fixer les tâches exactes dans tools/test/DEVELOPMENT.md AVANT exécution : trois à
cinq catégories significatives par comportement, composants changés et régressions
directes seulement. Vrais owners/callbacks, compositions intégrées et custom, physique,
quotas/versions, captures fermées, premier refus/cause, parcours statique/session.
Windows puis Linux, JDK25/-Xcheck:jni ; javac -h séquentiel entre OS. Réutiliser
arbres/objets/libs/classes ; rgn_java seul, jamais buildNative ou campagne globale
par défaut. Si main est inchangé, compiler les seuls tests modifiés.
CPP formatter épinglé write/check et naming sur commandes finales avec modifiés
non parsés explicites ; Java tokens/idempotence/imports. Aucun chiffre CPU/RSS
sans mesure comparable. La qualification du lot ne ferme pas P46 ou le total17/22.

Ensuite recherche/incrémental custom, suivi/steering/avoidance, coordination,
DSL public et tous leurs consumers jusqu'à parité. Le sampler indépendant doit
être réellement sélectionnable dans le builder commun ; aucune section ignorée,
interface à opérations factices ou succès de substitution. Auditer builds/CI/scripts/
tests/docs avant suppression des derniers chemins FFM/C devenus sans consumer.

À chaque unité validée : archiver contexte/décisions/sources/preuves/limites dans
les documents existants de docs/, commit/push cohérents et segmentés, puis remplacer
son bloc actif ici. Pas de journal des lots clos ni Markdown parallèle de suivi.

#### Ressources et fichiers préservés

Aucun SDK copié par tentative, archive brute ou writer runtime implicite. Garder
FlameGraph, Studio/fixtures utiles, licences/provenances, worktrees et sauvegardes.
Ne pas modifier/stager docs/edgn/steering.txt ni modifier test/integrations/foxglove.
Retirer seulement les sorties inactives possédées après fin des jobs et vérification
canonique/non liée/non suivie. Préserver les ressources réutilisables et les fichiers
utilisateur ; le stockage est un budget explicite.
