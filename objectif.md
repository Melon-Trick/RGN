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

**Prochaine action.** Lire les interfaces publiques MovementModel/HostMovementModel,
le sampler indépendant et les builders C++, puis les onze adaptateurs et leurs
captures transitives. Relever tous les accès/fermetures et les tâches exactes de
régression. Définir dans ce bloc AVANT code les conversions et la publication
atomique des peers, rétention/quota, statuts et chemin de fermeture du graphe.
Les décisions d'architecture sont déléguées : sources indépendantes, alternatives,
limites puis implémentation, sans nouvelle porte d'approbation dans ce périmètre.
Ne pas créer une étape factice limitée au constructeur d'un handle.

#### Décision préalable — allocation possédée des déclarations et samplers

L'audit trouve MovementBuilder::build(revision, sampler) en make_shared sans
ressource fournie, alors que catalogue/profil ont déjà allocateDeclaration et
SharedResourceAllocator. Il manque donc une entrée native capable de partager
la même ressource possédée pour le modèle, son contrôle partagé et le sampler
JNI, sans exposer la taille privée de PoseInterpreter au binding.

Ajouter build(revision, sampler, shared_ptr<pmr::memory_resource>) au builder
existant. Une ressource absente est invalidSettings ; un QuotaResource fourni
compte les allocations réelles et son LimitExceeded donne memoryLimit, distinct
de l'échec upstream allocationFailure. L'allocateur standard conserve le
propriétaire de ressource jusqu'à la dernière référence faible. Aucun quota
chiffré/default, nouvelle hiérarchie d'algorithmes ou seconde création de modèle.
L'appelant peut allouer son sampler avec la même ressource : sa mémoire et celle
du modèle partagent alors le cap. Pour rendre ce contrat utilisable aussi par le
binding consommateur du SDK, promouvoir le SharedResourceAllocator existant dans
rgn/support, sans seconde implémentation. Ses quinze consommateurs internes
changent seulement d'include/qualification. Installer ce header avec le support.
Un simple polymorphic_allocator ne retient pas la ressource jusqu'à la dernière
référence faible ; garder une référence dans le sampler seul ne suffit donc pas. Un sampler déjà alloué reste une dépendance
partagée, exclue du coût de création du modèle seul ; sa taille n'est pas devinée.
La ressource amont empruntée doit survivre aux allocations, comme QuotaResource
le documente déjà. Ne pas appeler le sampler pendant la création.

Factoriser les allocations Interpreter/PoseInterpreter dans le même mécanisme
que les build existants et allocateDeclaration catalogue/profil, en conservant
leurs contrats. Alternatives : sizeof privé exposé, borne fabriquée dans JNI,
PMR local pointé après retour, stockage global du quota ou deuxième interpréteur.
Elles perdent soit la mesure réelle, soit la durée de vie, soit l'autorité unique.

Trois travaux indépendants relus :
[ISO allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create)
(allocateur rebondi, publication sans effet en cas d'exception),
[Boost.SmartPtr](https://www.boost.org/doc/libs/latest/libs/smart_ptr/doc/html/smart_ptr.html)
(propriété partagée/faible et allocation contrôlée),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html)
(captures natives et distinction de propriété entre proxy et callbacks).
Pas de bibliothèque Boost/SWIG ajoutée. Limites : aucune gestion de mémoire JVM,
ni synchronisation du PMR ; aucun gain CPU/RSS annoncé.

Qualification : cinq catégories C++ composition/resources/lifetime/failures/
consumers avec les modèles et callbacks réels ; préparation physique et partage
catalogue après fermeture du builder/sampler d'entrée. Régressions directes
movement-validity, movement-world-pose, catalogue-resources et profile-resources.
Seuls quatre exécutables concernés, Windows puis Linux ; nommage/formatter ciblés.
La migration publique complète du graphe reste le résultat requis après ce
prérequis, sans façade JNI factice ou prêt C transitoire.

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
réels MovementBuilder/sampler indépendant avant le terminal public ; ne pas
fabriquer une limite depuis un sizeof inconnu ni déguiser le sampler en
HostMovementModel. Préserver les conventions/capacités de l'API C++.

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
