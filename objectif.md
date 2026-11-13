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

#### Étape active — registre de steering JNI et dépendances du suivi

Le [smoothing natif](docs/build.md#jni-smoothing) rejoint les mêmes plans/sessions,
avec registre intégré/custom et publication physique. Contexte, décisions,
sources, résultats et limites sont archivés dans docs/ ; ne pas les répéter ici.
La parité publique reste ouverte, notamment le contrôle WorkContext complet des
extensions Java, à vérifier lors du basculement cohérent des contrats publics.

Le suivi exige un vrai shared_ptr<const SteeringRegistry>, des permissions liées
à la séquence, puis les capacités physiques/orientées du monde courant et, si
configuré, PathSteeringProgramSource. Les profils et NativeChoice possèdent déjà
réglages/recettes/programmes natifs. Il manque le registre de calcul JNI et le
raccord du suivi à ces propriétaires ; ne pas réimplémenter les modes en Java.

**Prochaine action concrète : auditer SteeringRegistry et ses consumers existants,
puis inscrire la décision locale avant code.** Lire motion/steering.h, les
implémentations de registre/évaluation/composition/validation, les consumers
transport/Java, NavigationBuilder::steer/composeSteering et les contrats
NavigationFollowingInput/PathFollowingBuilder. Identifier l'ownership mutable du
setup et celui capturé par le suivi, les validateurs par stratégie, les axes,
poids, révisions, grants, causes et limites de partage/concurrence.

Définir et implémenter le vrai propriétaire du registre, ses extensions et
évaluations natives sous quotas, puis son raccord au même builder/owner. Les
choix NativeChoice existants doivent rester capturés immédiatement ; aucune table
de racines, façades différées, registre factice ou calcul de steering Java.
Partager les convertisseurs de réglages déjà possédés et QueryScope/CallbackDispatch.
Un résultat de vitesse est une préférence, pas une autorisation de mouvement.

Auditer les capacités du World avant le suivi orienté : le World JNI courant
implémente MovementWorld, pas SteeringFollowingWorld. Ne pas déclarer une interface
plus forte avec des opérations factices ni inventer une observation/cible. Le
raccord doit transmettre les capacités réelles de l'hôte et conserver l'unique
autorité de NativeSession. Une ancienne commande engagée ne peut pas disparaître
lors d'une nouvelle préparation. Évitement/coordination gardent leurs dépendances
et contrats explicites ; aucun fallback vers le transport C temporaire.

Avant chaque nouveau contrat, documenter ici propriété/conversions/quotas/
publication/erreurs/concurrence, raisons, alternatives et limites. Reconsulter au
moins trois travaux primaires indépendants :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared)
(ownership/ressources), [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durées de vie). Pour tout calcul changé, utiliser aussi les travaux propres à
l'algorithme ; cette migration doit réutiliser les calculs natifs existants.
Architecture déléguée : aucune nouvelle validation étape par étape dans ce périmètre.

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
