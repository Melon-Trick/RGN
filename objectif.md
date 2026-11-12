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
