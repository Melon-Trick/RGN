# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44e — Façade Java du candidat individuel

#### Contexte et résultat requis

U03/U04/U19/U25 : préparer et échantillonner les vrais modèles C++ avant admission,
avec monde live, validation physique riche, statistiques/provenance et quotas.
Le [transport C individuel](docs/build.md#prepared-movement-transport) et ses
[choix sourcés](docs/architecture.md#prepared-movement-transport) sont archivés,
socle **c0ed9eb88**, ABI **23**. La génération locale fournit **462 Java par OS**,
argfile **52 602** octets, cap **65 536** inchangé. Ne pas reconstruire le natif,
relinker les exes ou régénérer pour un changement Java seul.

Le [modèle commun Java](docs/build.md#java-generic-movement-preparation) et ses
owners existent ; le [candidat C](docs/kernel.md#movement-binding-parity) possède
modèle/candidat et descripteurs hôtes, sans plan ni autorité. Ses exports
Prepare/Inspect/Sample/BorrowCallbacks/Destroy appellent les services natifs.
La façade Java doit exposer ces mêmes contrats ; séquence et samplePending ne
remplacent pas une préparation individuelle. Backlog global **17/22** inchangé.

#### Prochaine action — audit Java et contrat avant code

Auditer MovementPreparation, NativeMovementModel/HostMovementModel, NativePlan,
HostCallbacks, MovementTrajectory/TrajectoryCall, SearchCallback/QueryContext,
MovementWire et le sampler de pose existant. Définir le candidat individuel et
le monde physique sous la famille movement, en composant les owners/scopes
existants. Réutiliser les records/codes communs ; si un nom imbriqué hôte empêche
leur usage générique, extraire le contrat commun et migrer ses consommateurs,
sans alias obsolète ou seconde représentation physique.

Le monde expose metadata revision/gravity live, validation retournant le check
complet detail/refusal/coverage/source et pose optionnelle existante. Le callback
reçoit le vrai candidat et l'emprunt de trajectoire/work/scratch. Les outputs C
sont des pointeurs de stack empruntés à écrire immédiatement, pas un nouveau slot
persistant par lecture. Copier toutes les valeurs avant de rappeler l'hôte.
Préserver les causes d'exception et les latched failures ; ne pas projeter la
validation riche sur Status ni inventer wholeMovement. Un sample ne revalide pas
le corps et n'autorise aucune commande.

Le propriétaire Java conserve son arena/stubs et la capsule initiale du modèle
sélectionnée via le prêt commun ; pas uniquement le wrapper qui vide sa racine à
close. Un modèle initial hôte refuse close tant que le candidat natif le retient ;
une capture ordinaire se ferme indépendamment. Publication atomique et nettoyage
sur refus, thread/non-réentrance, scopes expirés. Inspect rend les facts immuables
copiés ; sample a des grants explicites et une cause par tentative, sans retry.
Toutes les tailles wire/callback/native fixes/scratch et le travail restent publics,
avec coûts hôte/VM/modèles partagés séparés.

#### Décisions et qualification

L'utilisateur délègue l'architecture dans le produit. Écrire ici les choix avant
code avec raisons, alternatives, limites et trois sources indépendantes pertinentes,
puis implémenter sans validation intermédiaire. Références à recontrôler selon
les choix : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Aucun de ces textes ne prouve nos quotas/lifetimes ; les tests doivent les exercer.

Fixer le scope exact dans tools/test/DEVELOPMENT.md : cinq catégories Java
valeurs/contrats/ressources/ownership/consommateurs et seules régressions directes,
Windows/Linux. Vérifier refus/coverage/source complets, monde muté, métadonnées et
validation en erreur, caps exacts/réduits, erreurs ignorées, roots après fermeture,
pose fournie/absente et vrais parcours natifs jusqu'aux commandes/reçus. Respecter
les traces discrètes : UNSUPPORTED entre ticks, pas d'interpolation ajoutée.
Ne pas supposer un contact prédit ni oublier les crédits propres du modèle.

Aucune campagne générale Kernel/Studio/Paper. Java : formateur épinglé,
tokens/idempotence, types package-qualified uniquement dans imports. Compiler
Windows puis Linux séquentiellement (tmp Java partagé). Après compilation
explicite inchangée, exclure les deux compile tasks au seul lancement de tests.
C++ modifié seulement si nécessaire : format write/check, naming ciblé et non-parsés
explicites, preuves adaptées ; toute ABI modifiée coordonne probes/génération.

Les autres écarts de l'audit restent dans la même obligation : insertion de
MovementModel commun (Hosted/HostedMove demandent HostMovementModel ; ne pas élargir
sans capturer la vraie capsule), WorkContext/scratch et sampleInWorld avancés,
sampler indépendant MovementBuilder.build, et généralisation du check riche aux
consommateurs historiques. Ne pas les déclarer facultatifs ou fermer la famille
avec la seule façade individuelle.

Stockage de départ : **3 674 197 493 octets logiques (3,67 Go)**. Réutiliser objets,
bibliothèques, classes, outils et générations ; aucun SDK copié ou archive brute.
Les exes de ce lot C ont été retirés après validation ; leurs objets restent.
Ne pas les recréer comme effet d'un correctif Java. Garder probes nécessaires,
FlameGraph, fixtures utiles, licences, steering.txt utilisateur et foxglove.
Nettoyer les seuls temporaires inactifs après jobs terminés et contrôle canonique.
PYTHONDONTWRITEBYTECODE=1 pour contrôles techniques.

À qualification, archiver contexte/décisions/résultats/limites dans docs/, mettre
à jour audit/backlog uniquement sur preuves, commit/push segmentés, puis remplacer
entièrement cette action. L'objectif global reste actif jusqu'à réalisation complète.


#### Décisions avant code — façade individuelle Java

L'audit constate Request/Candidate/Sample sous HostMovementModel et un Sample
identique sous MovementTrajectory. Les déplacer sous MovementModel, migrer imports
et consommateurs, supprimer les anciens records. MovementCoverage devient le
catalogue fermé commun à trajectoire et monde, comme MovementRefusal. Codec unique
dans MovementWire pour ces valeurs, sans ordinal/alias et sans calcul physique.
HostMovementModel conserve ses callbacks/programme/capacités, non une hiérarchie
concurrente de données physiques.

MovementWorld expose Metadata(source, gravity), validation riche Check(detail,
refusal, coverage, source) sur Candidate + MovementTrajectory, et poseSampler
optionnel existant. PreparedMovement sous movement/preparation expose Request,
Checks(pos/vel), Limits(handle/wire/callback/scratch/work), rapport complet,
inspection bornée, sampling borné et close. MovementPreparation ajoute le terminal
individuel ; NativeMovementPreparation délègue au propriétaire correspondant.
Ne pas imposer les réglages d'exécution temps/step à une simple préparation.

NativePreparedMovement possède un seul handle C et son arena de stubs, sous
confinement/non-réentrance, avec capsule initiale sélectionnée par le prêt commun.
Le C est propriétaire du candidat et du modèle partagé. Les wire buffers sont
locaux à l'appel et plafonnés ; l'arena persistante ne contient pas une nouvelle
allocation à chaque metadata/sample. La factory et chaque opération nettoient
leurs ressources sur refus/erreur. Les rapports copiés ne retiennent pas l'owner.
Taille native fixe, wire/callback, scratch et travail sont séparés ; modèle partagé,
VM et captures hôtes exclus. Coût propre O(1) objets/refs/slots par appel, hors
modèles/physique/allocations ; aucun graphe/plan dupliqué ni autorité créée.

Le callback world écrit immédiatement les outputs de stack C. Il réutilise
TrajectoryCall/QueryContext ; ajouter un constructeur à cap explicite tout en
conservant le constructeur historique à son cap structurel exact. Scope expiré,
erreurs ignorées latched, couverture/refus/source copiés et metadata live. Pose
réutilise OrientedFollowingWire. Inspect garde les facts du C ; sampling ne
revalide pas le corps et ne publie pas de commande. Un problème de wire avant
l'appel donne UNAVAILABLE avec statistiques nulles, sans inventer un résultat natif.

Les callbacks physiques HostMovementModel capturaient leurs exceptions sans cause.
Leur ajouter un HostCallbacks diagnostic borné à une cause, avec enter/leave dans
predict/sample/bounds. Le propriétaire individuel compose ses callbacks avec ce
sink via les hooks existants, qui retiennent le diagnostic seul ; la capsule de
stubs est conservée séparément et explicitement. Reset seulement avant une nouvelle
opération publique inactive, jamais pendant un callback ; copier la cause dans le
résultat. Les capacités optionnelles gardent leur sémantique de déclin. Pas de
ThreadLocal/registry de dernière erreur ou historique non borné.

Sources primaires indépendantes relues avant code : Oracle Linker 25 (stubs/arena,
exceptions et layouts), draft C++ shared_ptr (partage/dernier propriétaire) et
Arrow C Data Interface (producteur/release), liens ci-dessus. Elles motivent les
frontières, sans reprendre leur code ni qualifier nos lifetimes. Alternatives
écartées : DTO sous type hôte pour un service générique, copies Sample distinctes,
statut seul sans check, nouvel owner de modèle ou trajectoire, wrapper vidé comme
seule racine, metadata allouée à chaque lecture et calcul de mouvement Java.
Limites restantes de l'audit inchangées : modèles avancés, insertion commune,
sampler indépendant et raccord riche des consommateurs historiques.

Scope avant tests : JVM PreparedMovement cinq catégories ; Trajectory cinq et
GenericPreparation cinq (valeurs/codecs communs) ; EngagementOwnership,
MovementCatalogueOwnership, SourceCompositionChain et NativeAbi. 19 tâches par OS,
aucun CTest/rebuild/relink/génération. Compiler puis tester Windows et Linux de
façon séquentielle ; conserver les mêmes arbres, sans archive brute.


#### Correction nécessaire révélée par le test Java de cause

Le test METADATA_THROW reçoit la cause de l'assertion du validateur plutôt que
l'exception metadata originale : l'adaptateur C renvoie une révision vide latched,
mais le noyau capture cette même valeur vide puis peut encore appeler validate.
Le monde hôte voit alors un candidat sans provenance valide et lève une seconde
exception. Le statut final reste refusé ; la cause initiale est cependant perdue.

Avant exposition Java, refuser une metadata initiale invalide à la frontière C,
puis empêcher validate/samplePose de rappeler l'hôte quand le diagnostic metadata
est déjà latched. Cela préserve les contrats noexcept du noyau sans lui faire
inventer une révision valide ni modifier les budgets. Même adaptateur, aucune ABI
ou génération modifiée ; pas de changement de l'algorithme de préparation.
Les sources de propriété/callback déjà relues ci-dessus restent pertinentes.
L'alternative d'ignorer l'assertion du validateur ou de masquer seulement la cause
est rejetée : le callback ne doit pas être appelé sur cette provenance invalide.

Scope supplémentaire précis : les cinq C prepared-movement, régression metadata
sans appel au validateur, Windows/Linux ; seuls rgn_java et ce contrat relinkés.
Nommer/formatter le seul prepared.cpp retouché et le contrat associé avec bases
existantes. Garder le scope Java 19 tâches par OS. Aucun ancien exécutable hors
scope recréé, ni SDK copié. Le test vérifie aussi la cause Java originale.


#### Revue finale — sélection du sampler avant encodage

world.poseSampler est une sélection hôte effectuée avant le downcall. La déplacer
hors du catch de quota wire : sinon une PlanningException hôte peut être classée
comme un refus de mémoire d'encodage et perdre sa cause. Copier le sampler choisi,
puis encoder ses stubs. Une exception de sélection rend CALLBACK_FAILURE avec
UNAVAILABLE/compteurs natifs nuls et cause originale, sans owner partiel. Même
finally de nettoyage et racines ; ni nouveau protocole ni ABI. Alternatives :
propager les erreurs ordinaires mais absorber celles de type PlanningException,
ou inventer des statistiques de préparation, rejetées pour incohérence.
Cette correction Java ne touche que le propriétaire individuel et son encodeur ;
rejouer leurs cinq catégories par OS après compilation, conserver les autres
14 catégories déjà qualifiées sans nouvelle modification de leurs composants.
