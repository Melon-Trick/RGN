# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une validation ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

L'utilisateur autorise à refaire le binding et demande une architecture propre
et complète. JNI direct est [retenu et sourcé](docs/architecture.md#jni-binding-refoundation).
U03/U07/U14/U25 : le DSL, les modèles et les algorithmes restent C++. Java expose
les mêmes choix, réglages, quotas, callbacks, pilotage et diagnostics.

Le [support commun](docs/architecture.md#jni-common-support) possède appels/erreurs,
références, confinement et QueryContext réel. Les [valeurs publiques et le chargeur](docs/build.md#jni-public-values)
sont raccordés à l'unique bibliothèque JNI1/C25 ; les autres familles y restent
FFM pendant la reconstruction, sans backend de production sélectionnable.
Leurs contrats restent l'oracle. Sampler indépendant PUBLIC et checks physiques
riches restent ouverts. L'essai ABI26 non qualifié est dans le stash local
b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ; provenance dans docs/build.md.
Ne pas le réappliquer aveuglément.

#### Étape active — modèles et fermeture des propriétaires publics

L'[audit des prêts/racines](docs/architecture.md#jni-common-support) identifie onze
consommateurs directs et leur fermeture : modèles/candidats, catalogues/profils,
contextes/agents, plans/sessions, engagements et suivi. Le callback d'un vrai
modèle C++ doit posséder sa référence Java auprès de sa capture native partagée.
La fermeture de la façade source ne doit pas invalider les captures survivantes.
Pas de listes de racines Java par consumer, prêt RgnMovementModel transitoire,
registre global extensible ou doublon de kernel. Retirer le protocole remplacé
avec ses derniers consommateurs, sans supprimer un codec encore actif.

**Prochaine action.** Implémenter les adaptateurs JNI de modèles et leur vraie
fermeture de propriétaires, avec les conversions typées et publication atomique
des peers. Compléter les lectures des méthodes concernées au fil du portage,
sans relancer un audit général ni une autre couche de support parallèle.
Le [contrat d'allocation C++ possédée](docs/kernel.md#owned-movement-allocation)
est disponible et [qualifié](docs/build.md#owned-movement-allocation) : l'utiliser
pour le sampler et le modèle. Il ne constitue pas leur raccord public Java.

Préserver MovementModel/HostMovementModel, candidats/préparation, capture de
catalogue et profils/contextes/agents/plans/sessions/engagements comme fermeture
commune. Le sampler indépendant Java est une vraie extension de MovementBuilder,
jamais un HostMovementModel déguisé. Mettre les données de déclaration dans leur
famille commune si elles sont réutilisées hors catalogue ; garder les sélections
explicites, versions, physiques et quotas C++. Ne pas recréer un moteur Java.

Écrire ici avant code les décisions concrètes de conversions, publication, quotas,
statuts et fermeture. Sources indépendantes, alternatives et limites, puis
implémentation sans nouvelle porte d'approbation. Choisir les vraies méthodes
publiques et leurs régressions dans tools/test/DEVELOPMENT.md avant exécution.
Ne pas créer une étape factice limitée au constructeur d'un handle ou une
passerelle de modèle C temporaire pour éviter la migration des consommateurs.

#### Décisions de portage — adaptateurs de modèles et publication

Implémenter dans jni/movement les adaptateurs réels MovementModel hôte et
MovementPoseSampler, leurs conversions de records, et le contexte physique
emprunté. La capture C++ retient callbacks/capacités et classe de dispatch via
GlobalReference ; elle ne retient jamais la façade NativeOwner Java. Les objets
adaptateurs utilisent SharedResourceAllocator et la ressource possédée du modèle.
Les identités 64 bits sont copiées bit à bit ; enums explicitement nommées, aucune
ordinal comme ABI. Les coûts/maths/validation restent C++, les callbacks Java
fournissent uniquement leur extension réelle. Refuser une réponse mal formée.

Les appels avec crédits/scratch composent QueryScope/LocalFrame/Call existants,
avec une frame bornée par les records fixes ; aucun protocole parallèle. Le
contexte physique du modèle utilise un scope local au thread, valide seulement
pendant sampleInWorld, avec révisions avant/après query. Les erreurs ignorées par
l'hôte restent mémorisées, la première exception conserve son identité. Une query
imbriquée suspend le scope parent en partageant ses vrais crédits. Les capacités
pures noexcept retournent absence/refus après capture de leur exception, sans
laisser une exception C++ traverser JNI ou le contrat virtuel.

La publication d'un peer garde son unique_ptr jusqu'à construction Java complète
et résultat vérifié, puis seulement transfère l'ownership. Vérifier le rollback
avec une exception de constructeur de fixture, sans hook dans le produit. Le banc
consomme ces vrais adaptateurs, les types publics et le support du main ; retirer
son ancien Pose/dispatch et son protocole create-long-puis-new. Il ne devient pas
un deuxième backend public : les terminaux modèles/captures/catalogues/profils/
contextes/plans/sessions doivent ensuite migrer ensemble. Aucun prêt C temporaire.

Le source set isolé du banc dépend du main Java compilé, sans recopier les classes
support ; son seul DLL de test compile les sources JNI réelles requises. Headers
main et fixture viennent de javac -h, pas d'un protocole d'offsets. Ne pas construire
les transporteurs C, les autres exécutables ou un nouveau SDK pour ce banc.

Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html)
(références/frames, exceptions, construction et appels typés),
[ISO allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create)
(ressource/contrôle possédés et publication sans effet sous exception),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html)
(propriété séparée de l'objet natif et du callback, threads/exceptions).
Alternatives rejetées : garder les racines Java par consumer, envelopper le C,
réutiliser les DTO C, créer un HostMovementModel pour simuler un sampler, stocker
JNIEnv, ou dupliquer les contextes dans la fixture. Aucun runtime tiers ajouté.
Limites : allocation JVM/host exclue du cap natif ; callbacks synchrones/confinés ;
le banc ne qualifie pas à lui seul le raccord de tous les propriétaires publics.

Revue de confinement : le propriétaire du contrat Java est Thread.currentThread,
pas std::thread::id du carrier. La documentation Thread et OpenJDK Loom confirment que le même thread virtuel peut
changer de carrier entre deux appels. Retenir une référence Java Thread dans
Dispatch et vérifier son identité dans le dispatch Java ; JNIEnv reste obtenu
depuis le Call courant. Cela n'autorise aucune concurrence ni callback métier
sur un worker arbitraire. La libération de GlobalReference garde son mécanisme
JavaVM existant. Vérifier aussi un thread virtuel qui se suspend entre ses steps.
Sources : [OpenJDK Loom/JVMLS2023](https://cr.openjdk.org/~alanb/jvmls2023/loom-jvmls2023.pdf),
[Oracle JNI/Thread](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Thread.html),
[SWIG directors/threading](https://www.swig.org/Doc4.4/Java.html#Java_directors_threading).
Alternatives : refuser tous les threads virtuels ou confondre leur identité avec
un thread natif. Elles ne respectent pas le confinement du NativeOwner Java.

Scope : cinq catégories JNI values/ownership/errors/resources/scopes enrichies
avec vrais callbacks hôtes, sampler typé, monde courant et publication atomique,
Windows puis Linux sous -Xcheck:jni. Valider les vraies données Request/Candidate/
Sample/Program, refus, partage après fermeture, quotas et causes conservées.
Conserver le scope global complet P46 et finir ses propriétaires après ce lot.

#### Contrats à appliquer

Organisation : support JNI commun ; adaptateurs par famille ; valeurs et DSL
Java ; kernel inchangé sauf besoin public démontré. Call/invoke protège les
opérations propriétaires ; invokeValue permet les valeurs pures dans un callback.
Ne pas appliquer la barrière propriétaire à toutes les fonctions JNI.
Les calculs passent par les contrats C++, jamais leurs DTO C ni une copie Java.
Les enums sont explicitement mappées, les champs/signatures typés et vérifiés.

QueryContext conserve MemorySegment/Arena pour les accès mémoire vérifiés, sans
Linker/stub FFM et sans JNI par octet. L'arena ferme les vues avant libération
C++. Un refus natif reste mémorisé même si l'hôte l'intercepte. La première
exception hôte conserve son identité après PopLocalFrame ; ne pas la confondre
avec notre exception technique de quota. Aucun crédit renouvelé implicitement.

Les captures natives retiennent les callbacks auprès de leurs vrais objets
partagés ; aucune liste de racines Java par consumer. JavaVM est conservée,
JNIEnv obtenu par thread/appel. La VM survit aux références ; le nettoyage peut
attacher/détacher temporairement son thread, sans callback métier. Résoudre
cycles, quotas de création/capture et statistiques dans les propriétaires réels ;
mémoire JVM et contrôle d'allocateur restent distincts.

La factory privée de fixture retournant un entier avant new Model n'est pas un
modèle de publication. La factory publique conserve le propriétaire C++ jusqu'à
construction/publication Java réussie, y compris en cas d'OOM. Régler les quotas
réels du sampler/peer et utiliser le build à ressource possédée ; ne pas fabriquer
une limite depuis un sizeof inconnu ni déguiser le sampler en HostMovementModel. Préserver les conventions/capacités de l'API C++.

Fondements indépendants : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft C++ shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Invocation API, MemorySegment/Arena et javac -h complètent Oracle, sans constituer
trois autres travaux. Recontrôler les sources primaires pertinentes avant les
choix nouveaux, expliquer alternatives/limites. Aucun framework ajouté par défaut.

#### Qualification et fin de tâche

Définir les noms exacts de tests dans tools/test/DEVELOPMENT.md avant exécution :
composant modifié et régressions directes seulement, trois à cinq catégories par
comportement, Windows puis Linux. Exercer les vraies façades publiques et leurs
consommateurs, callbacks/captures et reçus ; pas uniquement des signatures.

-Xcheck:jni, headers javac -h et version ; formatter C++ épinglé write/check,
naming sur DB ciblées APRÈS génération terminée, non-parsés explicites. Java
formatter/tokens/idempotence/imports. Compilation Java Windows/Linux séquentielle.
Les tâches courantes construisent buildProduct kernel/binding et les probes
explicitement nécessaires, jamais buildNative par défaut. Réutiliser les objets,
libs, classes et outils ; pas de relink des anciens tests hors scope ou SDK copié.

Puis poursuivre search/incremental, smoothing/steering/avoidance, coordination,
DSL et consommateurs jusqu'à parité. Auditer builds/CI/scripts/tests/docs avant
suppression FFM/C. Adapter puis retirer la fixture technique doublonnante.
Aucun alias mort, fonction factice, retry caché ou faux succès.

À chaque unité validée : contexte/décisions/résultats/limites dans docs/,
commit/push segmentés, puis remplacer le contexte courant. Le backlog ne bouge
que sur les obligations closes. Aucun gain CPU/RSS supposé ni qualification
produit globale ; mesurer des parcours comparables pour toute revendication perf.

#### Ressources

Réutiliser les arbres configurés et la petite vue de compilation naming, sans
archive brute ni nouvelle copie SDK. Garder FlameGraph et fixtures. Préserver
steering.txt utilisateur et foxglove. Retirer seulement les sorties inactives
après jobs terminés et vérification canonique/non liée/non suivie. Pas d'IO
runtime implicite ni nettoyage des autres arbres/worktrees.
