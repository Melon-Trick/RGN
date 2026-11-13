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
Le DSL, les modèles, résolutions et algorithmes restent natifs. Java compose leurs
configurations, quotas, callbacks, diagnostics, requêtes et exécution. La parité
publique complète est le résultat requis ; les probes internes ne sont pas un
SDK achevé. Retirer les anciens chemins après leurs derniers consommateurs.

Les contrats, décisions, sources et qualifications des propriétaires JNI déjà
raccordés sont archivés dans docs/architecture.md et docs/build.md. Le
[monde capable et le suivi de session](docs/architecture.md#jni-following-world)
utilisent désormais les vrais rôles, registre, modèles, politique et autorité ;
leurs [preuves et limites](docs/build.md#jni-following-world) ne ferment pas P46.
Ne pas recopier leur journal dans ce fichier.

JNI2/C25 dans l'unique bibliothèque. Les autres familles restent FFM pendant
leur migration ; aucun backend de production sélectionnable ou mux FFM/JNI.
L'essai ABI26 non qualifié reste au stash b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c :
ne pas le réappliquer. Les constructeurs JNI2 existants restent compatibles ; une
vraie rupture publique requiert son garde de compatibilité.

#### Étape active — génération des bindings depuis les contrats C++

L'utilisateur demande maintenant une méthode réellement maintenable pour plusieurs
langages, en prenant RFUI comme référence. Cette priorité remplace l'ajout de
registration JNI manuscrite ; la registration physique et les autres terminaux
restent requis en P46. Le début manuel non qualifié a été retiré, pas livré ni
compté comme validation. Les [inputs coordonnés déjà qualifiés](docs/build.md#jni-coordinated-inputs)
restent acquis. Aucun contrat du produit ou critère de parité n'est réduit.

**Prochaine action concrète : qualifier une génération depuis les headers C++
sur des valeurs, un propriétaire non copiable et un callback à contexte emprunté,
avant de reprendre des exports opération par opération.** Comparer la quantité
réelle de glue écrite/retirée, les garanties conservées et les types refusés.
Les résultats et choix doivent rejoindre docs/architecture.md et docs/build.md,
pas un nouveau document de stratégie parallèle.

Frontière retenue pour cette étude : un contrat public C++ faisant autorité,
une surface exportable et des politiques de binding communes (valeur copiée,
owner unique, partage immuable, vue à scope, callback synchrone), puis un backend
par langage. Les algorithmes et règles métier restent dans leurs propriétaires
natifs. Une façade n'est admissible que pour représenter une forme C++ non
traduisible ; elle appelle les contrats réels sans recréer leur automate.
Les signatures viennent des headers ; la configuration du générateur ajoute
seulement sélection/noms/politiques, pas une deuxième définition des champs/API.
Une forme non supportée doit échouer explicitement, jamais disparaître du binding.

RFUI génère JNI via gdx-jnigen à partir de déclarations Java et fragments C++ ;
son packaging, ses contrôles et le retrait des sorties obsolètes sont utiles,
mais ce mécanisme seul n'est ni une génération depuis C++ ni un backend Rust.
Le reproduire entièrement serait contraire à la source de vérité native U25.
Le transport C/FFM existant n'est pas promu API universelle ; ses consommateurs
seront migrés puis son code/registrations retirés. Ne pas créer un nouveau mux.

Évaluer d'abord SWIG pour Java/JNI depuis les headers, avec politiques communes
confinement/close vérifié/erreurs/borrows ; ses proxies par défaut ne sont pas
une preuve de sûreté pour une autorité physique. Rust devra consommer le même
contrat via un backend adapté, pas JNI : comparer CXX/autocxx et une surface C
générée. Le backend C SWIG consulté est documenté en développement ; ne pas
le déclarer viable pour Rust sans preuve. Aucun module Rust vide, nouveau
runtime de transport, générateur maison généraliste ou dépendance de production
à un projet GitHub sur la seule base de cette étude.

Sources indépendantes à consulter pour chaque choix et ses limites :
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[gdx-jnigen](https://github.com/libgdx/gdx-jnigen),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[CXX](https://cxx.rs/), [autocxx](https://google.github.io/autocxx/),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html).
Ces sources décrivent des mécanismes, pas la parité de RGN. Distinguer exigences
utilisateur, recommandation sourcée et outil réellement qualifié.

Décisions préalables au prototype : SWIG 4.5.1 est essayé comme outil de
développement, distribution officielle Windows (archive SHA256
6a8662c063ba4d1e72beaecef24da4af3d631d73ffdde958fb42aa50fdefb962),
32 Mio maximum téléchargés et 64 Mio maximum extraits, uniquement exécutable,
Lib et notices, sans Docs/Examples. Installation explicite hors runtime sous
build/tools ; archive retirée après extraction vérifiée. Aucun outil choisi
définitivement avant résultat des contrats.

Le banc reste dans platform-test/bindings-generation, hors produits core.
Partir des vrais headers pour les valeurs, WorkBudget non copiable et
MovementContingency/WorkContext emprunté. Les adaptations de forme du banc
consomment le vrai kernel et ne contiennent ni JNI ni algorithme de navigation.
SWIG génère signatures et dispatch ; seules les politiques de type/scopes/
publication sont écrites. Mesurer aussi le code de politique nécessaire : ne
pas compter du glue simplement déplacé comme du code supprimé. Garder le
prototype explicitement hors SDK/assemble, avec cinq catégories ciblées.

Première preuve bornée : WorkBudget est exporté directement depuis son header,
sans signature miroir. Une politique SWIG d'owner réutilise NativeOwner plutôt
qu'un second automate Java ; une politique uint64 utilise long au niveau JNI
et BigInteger vérifié au niveau Java pour préserver tous les bits sans troncature.
Les types inconnus et warnings sont refusés. Cette première preuve ne clôt pas
les callbacks/borrows, qui restent obligatoires avant adoption du générateur.

Pour réutiliser le vrai Call/QueryScope dans le banc sans copier leurs sources,
factoriser leurs trois unités techniques en cible statique privée rgn_java_support,
liée au même rgn_java produit et consommée comme artefact préconstruit par le banc.
Pas de module Gradle supplémentaire, nouvel ABI public ou bibliothèque runtime
à charger en production. Chaque processus du banc charge son seul DLL expérimental,
hors SDK, et n'utilise pas deux copies de Call dans un même parcours. Le basculement
produit futur devra rester dans l'unique rgn_java. Rejouer les régressions directes
de Call/QueryScope/owners après ce changement de liaison.
Les points d'entrée JNI de QueryContext restent objets directs de rgn_java ;
seuls leurs mécanismes sont dans l'archive privée, pour conserver leurs exports
malgré --exclude-libs,ALL sous Linux. Séparation mécanique, pas de calcul modifié.

Sources indépendantes reconsultées pour ce choix : documentation SWIG Java
(typemaps/directors), Oracle JNI design (threads/références/exceptions) et draft
ISO shared_ptr (propriété/destruction). Les réglages par défaut du générateur
restent à confronter aux garanties de RGN ; un refus ou surcoût est une preuve,
pas un motif pour affaiblir ces garanties.

Avant essai, fixer les tâches et trois à cinq catégories ciblées dans
tools/test/DEVELOPMENT.md : génération/dérive, représentations (double/uint64/
optional/collections), owner/close, callbacks/scopes/causes et consumers réels.
Un test de scalaires seul ne qualifie pas les autres familles. Préserver
NativeOwner/Call, les vrais grants/PMR et captures tant qu'un remplacement n'est
pas démontré. Aucun contrôle supprimé pour faciliter la génération.

Utiliser les outils déjà installés en priorité. Toute installation de développement
est explicite, épinglée, vérifiée, bornée et hors runtime ; sorties sous build,
sans SDK par essai ni archives brutes. Ne pas intégrer un prototype non qualifié
dans le produit, ni laisser un lanceur utiliser les artefacts du lot manuel retiré.
Tester seulement le composant et ses régressions directes, Windows puis Linux ;
main inchangé : javac/JVM directs et bibliothèque dont la liaison est terminée.
Sources custom, recherche/incrémental custom, sampler, coordination complète,
factories/DSL et retrait FFM/C restent requis, backlog 17/22 et objectif actifs.

#### Contrats communs et parité restante

NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
uniques. Copier le vrai owner natif avant fin d'emprunt ; rollback jusqu'au graphe
résultat entièrement construit pour un nouveau peer. Une mutation commise
conserve son ownership même si la publication échoue. Pas de prêt/registre de
racines par famille, JNIEnv retenu ou callback au cleanup. Un partage d'owner
ne prouve pas la sûreté concurrente d'une extension.

QueryContext/ModelScope/TrajectoryScope fournissent le vrai crédit/scratch,
latche des dépassements ignorés et scopes expirés. Les vues Java se ferment avant
libération native ; masquer le parent pendant les queries enfants. Première cause
hôte distincte du refus technique ; acquitter seulement après publication vérifiée.
Les snapshots copiés ne deviennent pas des certificats ou effets hôtes.

La parité publique reste requise : recherche/incrémental custom, steering/suivi/
avoidance, coordination, terminaux avancés et basculement cohérent factories/DSL/
consumers. WorkContext complet pour extensions, sampler indépendant réellement
sélectionnable par le builder commun. Aucune section ignorée ou opération factice.
Auditer builds/CI/scripts/tests/docs avant suppression des derniers chemins FFM/C
devenus sans consumer. Ne pas présenter un raccord interne comme le produit fini.

#### Qualification et cycle

Fixer les tâches exactes dans tools/test/DEVELOPMENT.md AVANT exécution : trois à
cinq catégories significatives par comportement, composant modifié et régressions
directes seulement. Vrais owners/callbacks, compositions intégrées/custom, physique,
versions, quotas, captures fermées, première cause/refus et scopes expirés.
Windows puis Linux, JDK25/-Xcheck:jni ; javac -h séquentiel. Réutiliser arbres/
objets/libs/classes, rgn_java seul, jamais campagne globale/buildNative par défaut.
Si main est inchangé, compiler seulement les tests modifiés.

CPP formatter épinglé write/check et naming sur commandes finales, avec modifiés
non parsés explicites ; Java tokens/idempotence/imports. Aucun chiffre CPU/RSS
sans mesure comparable. Un lot qualifié ne ferme pas P46 ou le total 17/22.
À chaque unité validée : archiver contexte/décisions/sources/preuves/limites dans
les documents existants de docs/, commit/push cohérents et segmentés, puis remplacer
le bloc actif ici. Pas de journal des tâches closes ou autre Markdown de suivi.

Le stockage est un budget : aucun SDK copié par tentative, archive brute ou writer
runtime implicite. Conserver ressources réutilisables, FlameGraph, Studio/fixtures
utiles, licences/provenances, worktrees et sauvegardes. Ne pas modifier/stager
docs/edgn/steering.txt ni modifier test/integrations/foxglove. Retirer seulement les
sorties inactives possédées après vérification canonique/non liée/non suivie.
