# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T168 — Couverture C++ / C / Java / DSL

### Contexte et exigences

U25 demande une API fluide issue du C++ et un binding Java donnant accès aux
contrats natifs. U03/U04/U07 imposent les mouvements hôtes, la configuration,
les ressources et les erreurs explicites. Les lots jusqu'à
[T167](docs/build.md#java-shared-destination-field) qualifient des services ;
leur succession ne prouve pas que toute l'API utile est accessible.
Le [point bindings](remaining.md) reste ouvert.

### Décision et méthode

Auditer les propriétaires existants par contrat : entrées, résultats,
révisions, unités, capacités, quotas, erreurs, callbacks, propriété,
concurrence et opérations d'exécution. Relier chaque capacité publique utile
aux déclarations C, à la sélection jextract, à la façade Java, aux chaînes DSL
et aux tests consommateurs réels sur chaque OS. Séparer les fonctions absentes
du noyau des fonctions natives présentes mais non exposées ou non qualifiées.

Conserver le tableau factuel dans docs/build.md, avec références au code,
preuves et limites. Pas de document de dettes parallèle. Un comptage de
méthodes ou une génération FFM réussie ne prouve pas la parité sémantique.
Ne pas ajouter de fonctionnalités de jeu, de solveur Java ou de propriétaire
concurrent pour masquer un manque. Les corrections doivent garder un seul
noyau et les mêmes contrats de mouvement/admission/autorité.

L'audit précède le choix du prochain correctif ; ajouter encore une famille
sans vue de couverture entretiendrait les écarts. Une réécriture globale
détruirait des preuves existantes ; une campagne complète ne localiserait pas
les contrats manquants. La lecture statique établit les chemins accessibles,
sans qualifier leur comportement ni l'ensemble du produit.
[C++ Core Guidelines I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit) ·
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) ·
[Google AIP-180](https://google.aip.dev/180).
Ces sources motivent les interfaces explicites, le respect de l'ABI et la
compatibilité de comportement. AIP-180 traite surtout de protobuf/JSON :
ses règles d'extension ne s'appliquent pas directement à une structure ABI C.

### Critères de fin et prochaine action

Établir la couverture et les écarts réels, reliés aux exigences et aux tests.
Prioriser les manques bloquant le contrôle demandé à Java et aux chaînes.
Choisir et corriger un écart prouvé dans son propriétaire existant, en
documentant alternatives, limites et trois sources pertinentes pour ce choix.
Qualifier trois à cinq catégories significatives et les régressions directes,
avec paquets installés si le contrat traverse le binding. Committer/pousser
les unités validées. Ne fermer le point global que si sa couverture entière
est étayée ; l'audit seul ne ferme aucun algorithme ni contrat.

Commencer par les en-têtes publics du noyau, navigation.h, les sélections FFM,
la façade rgn et rgn/dsl ; utiliser les builds et corpus existants.
