# Objectif RGN

Conduire la refonte définie dans le [cahier des charges](cahier_des_charges.md),
avec un petit noyau, des sous-projets Gradle et une première tranche verticale
dont le contenu et les critères seront définis avec l’utilisateur.
L’objectif Codex pointe vers ce fichier ; il ne contient pas une seconde roadmap.

## Tâche courante — T02 : proposer l’organisation C++ et Gradle pour revue

### Contexte

L’ancien moteur est retiré. Le pilotage est documenté dans
[docs/developpement.md](docs/developpement.md). L’utilisateur préfère les
sous-projets Gradle et demande une comparaison C++/Rust, puis une proposition
d’organisation qu’il doit revoir avant toute réalisation. Il exclut les
dépendances de production à des projets GitHub ; l’intégration de code revu
reste possible sous sa licence. Le dépôt distant est privé.

### Statut et autorisation

**Proposition R1 soumise à revue, pas une architecture approuvée.** Aucun dossier
de produit, fichier C++, contrat, ABI ou build nouveau n’est créé. Les choix
P-L/P-O/P-S/P-B ci-dessous sont des recommandations à corriger avec l’utilisateur.
Le protocole de pilotage est acquis ; il n’autorise pas à réaliser ces choix.

### P-L — Recommandation de langage : C++ pour le noyau

**Pourquoi.** Le kernel et ses modèles/builder natifs étaient déjà envisagés
en C++. Recast/Detour et RVO2 offrent des références C++ directement lisibles,
dont des parties pourraient être revues et adaptées localement. Cette raison
reste valable après suppression de notre ancien moteur ; elle ne justifie pas
de conserver son code ni d’ajouter une dépendance à ces bibliothèques.

**Alternative réelle.** Rust apporte des vérifications d’ownership à la compilation,
sans ramasse-miettes. C++ ne fournit pas la même garantie ; il demande ownership
explicite, RAII et vérifications adaptées. Rust pourrait convenir à un kernel
entièrement réécrit. Réutiliser des éléments C++ dans cette option introduirait
une frontière supplémentaire ou un effort de portage à maintenir et qualifier.
Le faible pic mémoire et les performances des algorithmes restent à mesurer
dans les deux langages : aucun gain automatique n’est affirmé.

**Compromis proposé.** Un seul langage de kernel, C++, sans mélange Rust/C++
dans cette première tranche. Standard C++, compilateurs et options à arrêter
après revue de l’organisation et inspection des plateformes nécessaires.
Fondements : **S18, S19, S21, S22** ; frontière de l’alternative : **S20, S23**.

### P-O — Trois produits Gradle, responsabilités dans le noyau

Arborescence cible indicative ; créer un dossier seulement avec du contenu utile :

```text
settings.gradle.kts
build.gradle.kts
modules/
  rgn-kernel/
    build.gradle.kts
    CMakeLists.txt
    include/rgn/                 API C++ réellement publique
    src/
      support/                   mécanismes techniques partagés
      world/
        ground/
        volume/
        surface/
        streaming/
      movement/                  capacités et modèles de mouvements exécutables
      planning/
        search/
        incremental/
        hierarchy/
      motion/
        smoothing/
        steering/
        avoidance/
      navigation/                composition et suivi des agents
    tests/
  rgn-java/
    build.gradle.kts
    src/main/java/               package Java à définir
    src/main/cpp/                seulement si le transport choisi l’exige
      transport/
      support/
    src/test/java/
  rgn-studio/
    build.gradle.kts             consommateur natif du kernel
    src/
    tests/
docs/                            réalisations, décisions et sources
tools/
  profiling/
  visualization/
  test/
test/fixtures/                   corpus réutilisables, hors produits
reference/studio/                matériau existant, retiré après portage utile
```

**Pourquoi.** Trois frontières de livraison, sans sous-projet Gradle par algorithme,
helper ou mécanisme support. Une API publique limitée ; les headers privés
restent près des `.cpp`, sans troisième arborescence `internal/` miroir.
Les six zones `src/` sont des propriétaires de responsabilités, pas six frameworks
ni six bibliothèques à reconstruire indépendamment. La première tranche ne doit
pas créer des modules Java/Studio vides pour faire apparaître trois produits.
Les sous-dossiers détaillent les familles déjà proposées, sans sélectionner
d’algorithmes ni imposer des domaines implémentés immédiatement. Le nom du
package Java et les sous-packages de son API seront revus avec les bindings.
Les dossiers `transport`/`support` natifs Java sont conditionnels au transport ;
ils ne justifient pas un pont JNI si FFM est finalement choisi. Cette précision
d’organisation reprend les mêmes fondements **S18, S21, S03**, sans créer de code.

**Frontières.** `movement` décrit et valide les possibilités physiques ;
`planning` choisit une suite de possibilités, sans exécuter l’hôte ; `motion`
prépare/suit ce trajet avec ses stratégies ; `navigation` observe, compose,
publie les commandes et suit leur résultat. L’hôte garde l’exécution physique.
Les implémentations ne rappellent pas le propriétaire de navigation pour obtenir
leurs dépendances. Les types de résultats sont partagés par contrat, sans cycle
entre recherche et steering. Le graphe d’objets précis reste à définir avec l’API.

**Extensibilité.** Les familles recherche/incrémental/smoothing/steering/évitement
ont chacune un contrat propriétaire et un registre de stratégies. Une stratégie
possède son fichier ; ses calculs communs ne sont pas dupliqués. Les modèles
hôtes sont enregistrés via un contrat de mouvement, pas copiés dans chaque moteur
de recherche. Aucun enum géant ni orchestrateur avec une branche par algorithme.

**Longue distance.** Résidence et révisions dans `world`, navigation globale
hiérarchique et réparation dans `planning`, détail utile seulement autour du
parcours exécutable. Représentation, précision et quotas restent à discuter.
Le multi-agent compose ces services et les observations locales ; aucun dossier
CBS ou nouvelle stratégie de coordination exacte n’est créé par anticipation.

**Alternative écartée dans la proposition.** Modules Gradle par fonctionnalité
ou trois arbres publics/privés/implémentation miroirs : davantage de frontières
à maintenir sans besoin de livraison indépendant démontré.
Fondements : **S18, S21, S03** ; pipeline/locomotion : **S01, S02, S03**.

### P-S — Support technique distinct du support de binding

`rgn-kernel/src/support` ne contient que les mécanismes techniques effectivement
partagés : ressources, identités, diagnostics ou calculs communs justifiés.
Préférer la bibliothèque standard ; ne pas recréer conteneurs, allocateur, bus
d’événements ou scheduler sans besoin démontré. Les budgets et réglages métier
gardent leur propriétaire public, pas des constantes cachées dans le support.

Les utilitaires JNI/FFM, conversions, buffers et callbacks vivent du côté du
transport. L’inspection locale de RFUI montre justement de nombreux helpers JNI
dans son support natif : retenir cette cohésion, pas placer du JNI dans notre
kernel. Aucun support n’héberge du pathfinding ou du steering.

**Bindings encore ouverts.** JNI et FFM/génération seront comparés selon JDK,
durées de vie, callbacks, batching, erreurs et coût mesuré. Une éventuelle façade
C générique reste indépendante de Java ; les helpers propres à JNI appartiennent
à l’adaptateur Java. Aucune ABI ou signature n’est arrêtée dans cette tâche.
Alternative écartée : une grosse bibliothèque `support` publique imposée à tous
ou une seconde implémentation des algorithmes en Java.
Fondements : **S18, S03, S24** ; alternatives transport : **S18, S24, S25**.

### P-B — Gradle compose, CMake possède la compilation native

Un point d’entrée Gradle avec sous-projets ; CMake décrit une seule fois les
sources/cibles C++, et Gradle pilote ce graphe pour kernel/Studio. Java et sa
publication restent du côté Gradle. Le kernel pourrait aussi être compilé et
consommé par CMake sans obliger un utilisateur C++ à installer Gradle.

**Pourquoi.** Garder l’ergonomie demandée tout en évitant deux graphes natifs
concurrents. Réutiliser les outils et arbres configurés ; pas de copie du SDK
par essai. Le backend, les versions et les conventions de sortie/clean seront
qualifiés dans la tâche de build ; aucun changement de toolchain n’est présumé.

**Alternative.** Le plugin `cpp-library` de Gradle est une option réelle de build
C++ direct. Il évite un adaptateur CMake, mais ferait porter à Gradle le graphe
natif et demanderait une autre solution si l’on conserve aussi un SDK CMake.
Ne pas déduire de cette comparaison une performance de compilation mesurée.
Fondements distincts : **S15, S16, S17** ; alternative documentée : **S29**.

### Contraintes déjà décidées par l’utilisateur

- Le code de production ne dépend pas d’un projet GitHub distant. Pas de
  sous-module ou de récupération de sources pendant son build/runtime.
- Une reprise locale de code demande revue, provenance, révision, modifications
  et licence conservées. Les sources documentaires ci-dessus ne sont pas des
  dépendances ; aucun code tiers nouveau n’est intégré dans cette proposition.
- Phase closed source ; ouverture future non décidée. Le dépôt est privé.
  Les licences existantes restent intactes ; celle du nouveau code doit être
  définie avant sa première réalisation. Textes pertinents : **S26, S27, S28**.
- FlameGraph, fixtures et matériaux Studio restent conservés. Profilage CPU
  et mémoire ciblé lorsque les exécutables nouveaux existent.

Les sources **S01–S29** et leurs limites figurent dans le
[dossier de recherche](docs/research/refoundation_sources.md). Les groupes
de références motivent une synthèse ; ils ne prouvent pas que cet arbre serait
universellement optimal. RFUI est une observation locale complémentaire, sans
copie de code ni ajout de dépendance.

### Validation de la proposition et prochaine action

Relire responsabilités, dépendances et absence de code créé ; contrôler les
liens et l’identité des matériaux conservés. Les contrôles documentaires ne
qualifient ni cette architecture en exécution, ni un SDK ou une performance.

Présenter R1 à l’utilisateur et intégrer sa revue. Points ouverts : noms et
découpage des six propriétaires C++, place exacte du transport C, choix JNI/FFM,
première tranche, garanties de mouvement et modèle de concurrence. Aucune
implémentation de cette architecture avant retour utilisateur.

### Critères de sortie

- Proposition sourcée et relue par l’utilisateur.
- Corrections demandées intégrées, points ouverts identifiés.
- Approbation utilisateur avant tâche d’implémentation ; résultat approuvé
  documenté dans `docs/` avant remplacement de cette tâche.
