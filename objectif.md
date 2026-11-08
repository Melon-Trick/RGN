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

### Correctif choisi après lecture des propriétaires

L'[audit contractuel](docs/build.md#binding-contract-coverage) distingue services
Java directs, chaînes et écarts natifs non exposés. Raccorder les surcharges
recherche/chemin de `NavigationOverrides` au profil commun. Permission explicite
par le créateur, refus par défaut ; aucune permission élargie par une requête.
Absence = héritage ; section recherche atomique ; zéro explicite conservé.
Aucune mutation physique, de modèle ou d'autorité.

Ajouter fonctions/DTO C sans modifier les dispositions existantes. La requête
produit un nouveau `RgnNavigationProfile`, consommé par les mêmes ouvertures et
chaînes trois domaines. Le résolveur C++ décide, partage les tables et fournit
origines/provenance/statistiques. Une configuration issue d'une requête ne peut
pas devenir base de requête. Avec réparation, résoudre les deux snapshots depuis
la racine statique originale, avec deux nouvelles révisions distinctes fournies
par l'appelant : statique puis incrémental, mêmes surcharges et choix de réparation
existant. Un seul budget cumulé ; pas d'ancêtres, révision générée ou renouvellement
caché. Fermer le parent ne doit pas invalider les fils ni leurs plans.

Bornes de résolution publiques : travail, clés, mouvements/durées, candidats de
suivi. Aucune nouvelle table de mouvements/suivi ; les valeurs/clés de navigation,
contrôles partagés et allocations hôtes restent des coûts distincts. Les autres
blocs natifs non exposés demeurent des écarts, sans interprétation partielle.

Alternatives : recopier les modèles en Java perd provenance/partage ; ajouter
des overrides à chaque ouverture duplique le protocole ; dériver du snapshot
incrémental existant viole l'interdiction native des bases déjà requêtes. Les deux
résolutions directes dans le propriétaire commun évitent ces défauts. Les trois
sources ci-dessus motivent interfaces/ownership explicites, ABI/FFM exacts et
compatibilité sémantique ; elles ne prouvent pas notre code.

Validation : héritage/quotas effectifs, permissions/refus, partage/durée de vie,
profils statiques/incrémentaux/orientés, budget cumulé et confinement, puis clients
Java et paquet installé. Le tableau de couverture ne vaut pas parité complète.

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
