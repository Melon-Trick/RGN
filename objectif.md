# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T169 — Surcharges de mouvements des requêtes

### Contexte et exigences

U03/U04/U07/U25 et le contrat T13 approuvé imposent une sélection explicite,
des objectifs séparés des permissions physiques, des versions immuables et
un partage borné. Le [tableau de couverture](docs/build.md#binding-contract-coverage)
identifie le manque : le résolveur C++ possède déjà `MovementRequestOverrides`
et `MovementRequestPolicy`, absents du binding commun. Le [raccord T168](docs/build.md#java-request-configuration)
expose les ressources de recherche/chemin, pas les mouvements. La case globale
bindings reste ouverte ; ne pas annoncer une parité complète.

### Travail et décisions à établir

Auditer dans `movement_configuration.cpp` les règles exactes de sélection,
objectif, génération, révision, capacité, erreurs et quotas. Conserver leur
résolution native, le partage des entrées inchangées et le refus des définitions
physiques non autorisées. Une requête ne gagne aucune permission, n'ajoute pas
une clé hors du profil et ne relâche pas les contrôles du modèle de mouvement.
Une sélection explicitement vide doit conserver sa sémantique native ; ne pas
la transformer en héritage ou en activation du catalogue complet.

Définir ensuite une extension additive du transport et des valeurs Java qui
raccorde sélection, objectifs et génération au même profil/snapshot commun.
Documenter l'ABI, les limites des entrées/sorties, les durées de vie, les erreurs,
le coût et les alternatives avant de coder. Les profils statiques/incrémentaux
et orientés doivent conserver les mêmes surcharges, des révisions explicites
et un budget cumulé. Garder l'interdiction native des bases déjà requêtes,
sans copier les modèles, retenir une chaîne de parents ou créer une nouvelle
autorité. Les anciennes fonctions gardent leur comportement.

Comparaison nécessaire : protocole commun de résolution contre surcharge de
chaque ouverture ; partage natif contre reconstruction du catalogue en Java ;
DTO additifs contre changement de disposition des DTO existants. Ne choisir
ni inventer une réponse avant la lecture des propriétaires et consommateurs.

### Décisions après audit natif

Le natif exige une permission même pour une sélection identique ; une sélection
vide reste explicite. Un objectif remplace le bloc coût/priorité avec une nouvelle
révision du modèle fournie par l'hôte, sans changer sa physique. Une génération
ne peut augmenter distance, durées ni multiplicité : ses durées sont un
sous-multiensemble de celles du profil. Clés inconnues, doublons, collisions de
révision et capacités supplémentaires sont refusés. Un modèle opaque refuse
un objectif non interprétable. Les tests profile-* couvrent ces invariants ;
leur binding reste à prouver.

Ajouter des DTO C et fonctions dédiés, sans changer les dispositions T168.
Les anciennes fonctions délèguent aux mêmes helpers avec permissions refusées
et aucun patch ; le même chemin résout aussi les ressources T168. Les données
sont empruntées jusqu'au retour, puis les résultats possèdent leurs valeurs.
Les entrées inchangées restent partagées. Java transmet des records FFM sans
résolveur parallèle. Rapports natifs : provenance, compteurs et erreurs typées.

La conversion possède ses vecteurs sous un quota inputBytes. Un seul budget
couvre conversion et deux résolutions. Les snapshots statique/incrémental
partent de la racine originale, sans base déjà requête. Plafond commun de
payload B : première résolution sous B ; seconde sous B moins le résident
nouveau de la première. Le pic combiné max(pic1, résident1 + pic2) reste <= B.
Contrôles de quota, navigation, tables héritées, allocateurs et hôte sont
séparés. Aucun PMR local ne sert d'upstream à des allocations retenues.
Les mouvements modifiés peuvent créer deux tables/modèles pour un profil
réparable : coût borné explicite, sans promesse de partage des nouveaux
payloads entre snapshots. Les entrées inchangées restent communes.

La copie Java du catalogue perd permissions/provenance ; des overrides par
domaine dupliquent le protocole ; dériver du snapshot statique viole la règle
native. Un PMR temporaire englobant les deux snapshots ne survivrait pas aux
plans après fermeture du profil. Deux résolutions bornées sur l'upstream global
évitent ce défaut. Les trois sources ci-dessous sont revérifiées pour interfaces,
ABI/durées de vie et compatibilité ; AIP-180 ne rend pas un DTO C extensible.
Le [draft C++, memory_resource](https://eel.is/c++draft/mem.res.class) précise
allocate/deallocate et l'égalité des ressources, sans prouver notre comptabilité.

La création reste dans navigation_profile.cpp ; le protocole commun de
requêtes T168/T169 est regroupé dans navigation_request.cpp, sans nouvel owner
et sans fichier par mode. Les conversions de statuts/clés sont partagées par
leur en-tête privé, jamais copiées en Java.

### Génération FFM : commande Windows trop longue

Avec la sélection T169, la commande mesurée atteint 33 101 unités UTF-16,
au-delà de la limite CreateProcessW (32 767, zéro terminal compris). Le lancement
jextract échoue avant la génération. Utiliser le mécanisme standard @argfile
du lanceur Java sur les deux OS, avec échappement des arguments, plutôt que
réduire la couverture ou déplacer le SDK à chaque tentative. Un fichier par
plateforme, réécrit sous le temporaire existant du produit, UTF-8 et limité par
la propriété publique rgn.jextractArgumentBytes (défaut 64 Kio). Vérifier les
chemins possédés, refuser les redirections et laisser remonter les échecs IO.
Aucun mécanisme de production ni nouveau téléchargement de build n'en découle.

Sources indépendantes revérifiées :
[Java 25, fichiers d'arguments](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html#java-command-line-argument-files),
[Microsoft, CreateProcessW](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createprocessw),
[Gradle Exec](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.Exec.html).
Apports : grammaire/échappement du lanceur, limite système et lancement explicite
dans le task existant. La page Gradle courante concerne 9.9 ; vérifier le script
avec le wrapper épinglé 9.7.1, pas déduire la compatibilité de cette page.
Valider le refus sous plafond réduit, la vraie génération >32 K et les clients
FFM sur Windows/Linux. Les sélections ne sont pas amputées.

### Raccord Java et résultat de qualification

MovementRequest possède des listes immuables et conserve la distinction entre
sélection absente et explicitement vide. Le builder commun expose trois
permissions refusées par défaut ; forRequest délègue aux DTO FFM et au même
résolveur C++. Les rapports natifs sont indépendants du handle. Le
PlanningException existant porte un rapport de mouvements optionnel ; refus
wire Java et réentrance ne fabriquent pas de rapport natif. Les deux surcharges
de requête partagent publication et nettoyage du handle. Quotas Java wire,
conversion native et nouvelles tables restent séparés des contrôles fixes,
des tables héritées et du RSS total.

Les cinq catégories Java, le paquet installé et les six régressions directes
passent sur Windows/Linux x64 ; les trois solveurs incrémentaux conservent le
nouveau modèle et le coût après fermeture des profils, sur blocage/réouverture.
Le planning et la publication du monde courant sont explicitement distincts.
Le [résultat complet](docs/build.md#java-movement-request) archive contexte,
sources, limites et qualification. Les autres blocs natifs, les extensions
des registres et le DSL général restent ouverts.

### Sources et qualification

Revérifier les sources primaires, avec au moins trois travaux indépendants
pertinents au contrat choisi. Points de départ :
[C++ Core Guidelines, interfaces et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker, ABI et durées de vie](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180, compatibilité](https://google.aip.dev/180), et les décisions
T13 dans [les contrats](docs/navigation.md). AIP-180 traite de protobuf/JSON,
pas de la disposition binaire C. Les sources motivent les choix, les tests
prouvent seulement leur périmètre réel.

Qualifier trois à cinq catégories : sélection/héritage/vide et clés inconnues ;
objectifs sous permissions sans modification physique ; génération et quotas ;
révisions/erreurs et partage/durée de vie ; raccord statique/incrémental/orienté
sur les domaines concernés. Régénérer FFM, tester Java et paquet installé sur
Windows/Linux, avec seulement les régressions directes. Tenir à jour l'audit,
archiver le résultat dans docs/ puis commit/push des unités cohérentes.

### Prochaine action

Vérifier les documents et le diff, puis commit/push du raccord Java qualifié.
Le résultat est archivé dans docs/build.md ; remplacer ensuite tout ce bloc
par la tâche des sections typées encore absentes de NavigationRequest.
Le backlog global et l'objectif restent ouverts.
