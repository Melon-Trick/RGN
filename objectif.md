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

Décision locale avant code, après audit (13 novembre) : un NativeSmoothingRegistry
possède directement le vrai SmoothingRegistry mutable et ses limites/counters de
setup. Les passes intégrées restent celles du noyau ; add capture un CallbackDispatch
par extension, sans liste parallèle de racines. Setup borne N stratégies custom,
K octets UTF-8 et payload logique string/function/dispatch ; contrôles fixes,
conversion temporaire, arbres/allocateur/VM/hôte sont explicitement distingués.
Pas de remplacement de clé. La fermeture suit NativeOwner et aucun callback de
cleanup. Les clés utilisent le codec commun ; les échecs ne comptent pas comme
insertion mais le travail déjà consommé reste consommé.

Le callback utilise l'identité QueryScope existante : vue SmoothingPass locale,
Thread réel et fermeture Java avant fin de scope C++. Les méthodes invokeValue
vérifient ce même token actif ; aucun registre d'adresses ou begin/end propriétaire.
La vue expose phases/cursor/settings/keep/shortcut/reshape, avec les mêmes
contraintes de courbe. Les conversions et snapshots consomment le vrai crédit et
scratch ; le premier refus de conversion est latché même si le callback l'ignore.
Les trials physiques masquent le parent QueryScope pendant leurs callbacks enfants,
sans nouveau grant. Le travail déclaré par Strategy.Result ne compte que le calcul
Java extérieur aux opérations de la passe et se déduit à son retour. La cause hôte
originale est publiée par Call ; exception/refus ne publient pas une séquence partielle.

Les terminaux smooth partagent une conversion des permissions : IDs de phases
sélectionnent leurs vrais modèles natifs, jamais des copies Java ; frontières et
séquence d'entrée restent exactes. Un grant temporaire de préparation est permis
car le noyau ne le conserve pas ; les grants planning/exécution restent inchangés.
Le résultat copie status/refusal/committed, révisions, coûts et toutes statistiques,
cause comprise. Publier committed sans rollback fictif si un guard ultérieur échoue.
Les deux owners utilisent le même convertisseur et le vrai smoothPrepared, pas un
chemin de préparation JNI distinct. Les permissions sont empruntées pendant l'appel.

Alternatives écartées : réutiliser les prêts C/FFM, garder les façades jusqu'au
terminal, remplacer un callback par nom de comportement, calculer les courbes ou
la physique dans Java, donner un nouveau budget à chaque trial, assimiler changed
à committed, ajouter un autre owner d'exécution. Les trois sources ci-dessus ont
été reconsultées : JNI pour références/threads/exceptions, ISO pour ownership et
RAII pour scopes/ressources. Aucun calcul d'algorithme n'est changé par ce raccord.

Observation des premiers tests : une exception callback empêche les guards de
revérifier les révisions ; la session native devient périmée sans publication.
Préserver cette décision, pas de reset/retry du même owner. Qualifier la cause
originale retenue puis une nouvelle tentative de planning explicite utilisant le
même registre. Le cap Input Java préflight déjà les indices Long ; tester le
refus natif avec un cap acceptant ces indices mais inférieur aux shared_ptr réels.
Conserver aussi la cause mémoire du PMR agrégé : si le noyau rapporte une
allocationFailure et que le quota du propriétaire atteste memoryLimit, exposer
memoryLimit ; un véritable échec allocateur reste allocationFailure. La session
utilise son observateur par opération, jamais une remise à zéro de son quota.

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
