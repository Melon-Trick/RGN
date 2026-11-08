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

Lire les chemins de résolution des requêtes et leurs tests natifs ; relever
les contrats déjà prouvés avant de définir les DTO. Réutiliser les propriétaires,
les builds et les fixtures, sans campagne générale ni nouveaux adaptateurs.
