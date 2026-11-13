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

#### Étape active — smoothing natif et raccord aux plans/sessions JNI

Les profils possèdent déjà les vraies configurations de smoothing, mais leurs
consumers JNI ne l'appliquent pas encore. Porter le registre et ses stratégies
intégrées/custom avec les vrais services, puis NavigationPlan::smooth et
NavigationSession::smooth. Le but est une proposition physique transformée sous
permissions et quotas, utilisable par la même autorité ; aucun nouvel algorithme
Java/JNI ni changement de l'ancien mouvement engagé.

**Prochaine action concrète : auditer le contrat complet et inscrire sa décision
locale avant code.** Lire motion/smoothing.h, la préparation commune et les
implémentations de smooth des plans/sessions, leurs consumers transport et les
façades/callbacks Java existants. Distinguer ownership setup du registre, emprunt
local SmoothingPass/WorkContext, permissions liées à l'exacte séquence et modèle,
work/scratch/output, publication atomique, causes hôtes et diagnostic de refus.
Ne pas recopier le protocole de prêt C ou les anciens tableaux de racines Java.

Définir explicitement avant implémentation :

- Capture native du registre et des callbacks avec NativeOwner/Call/CallbackDispatch ;
  aucun JNIEnv conservé, callback lors du cleanup ou owner par preset intégré.
- Configuration/permissions et modèles capturés ou empruntés selon leur vraie
  durée de vie ; fixedJunctions et input revision restent liés à une séquence.
- Vue callback SmoothingPass valide seulement pendant l'appel : keep, shortcut,
  reshape et contraintes de courbe existants, réglages et samples complets, crédits
  cumulés. Pas d'algorithme ou de vérification physique réimplémentés dans Java.
- Conversions bornées, types effacés vérifiés, caps setup/conversion/retained
  distingués ; coût des données hôtes/VM/allocateur explicitement exclu si besoin.
- Résultat tout ou rien selon committed et règles natives ; grant de préparation
  et ancienne autorité distincts, aucune croissance implicite ou effet hôte.
- Consumers statique et réparable utilisant la même configuration, les mêmes
  séquences et la même admission ; chaînes de passes et échecs custom honnêtes.

Reconsulter au moins trois travaux primaires indépendants pour les choix locaux :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads et exceptions), [draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared)
(propriété et ressources), [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(ressources possédées). Pour un changement de calcul, consulter aussi les travaux
primaires propres à l'algorithme ; le binding ne doit pas le modifier tacitement.
Documenter raisons, alternatives et limites ici avant code. Architecture déléguée :
pas de nouvelle validation à chaque étape dans le périmètre déjà autorisé.

#### Contrats communs à appliquer

NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
uniques. Copier le vrai owner natif avant fin d'emprunt ; rollback jusqu'au graphe
résultat Java entièrement construit. Pas de begin/end ou prêt spécifique par famille.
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
directes seulement. Vrais owners/callbacks, chaînes intégrées et custom, physique,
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
