# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Basculement Java, paquet C commun et retrait du transport historique

#### Contexte

U03/U04/U05/U07/U14/U25. Le DSL, ses algorithmes et la résolution des configurations
restent C++. Java compose les mêmes propriétaires. Les APIs internes JNI et leurs
façades qualifiées ne constituent pas encore un SDK public entièrement migré.
Les [fabriques du DSL Java](docs/build.md#jni-public-factory-cutover) utilisent
JNI, y compris la recherche incrémentale, les contextes, les programmes et les
ouvertures Ground/Volume avec suivi orienté et évitement. Le [retrait
C28](docs/build.md#avoiding-sampled-c-abi-retirement) enlève les quatre ouvertures
avec évitement et la recherche échantillonnée. Le [retrait
C29](docs/build.md#preparation-c-abi-retirement) enlève les sept exports de
préparation générique et leurs projections. Le [retrait
C30](docs/build.md#specialized-ground-c-abi-retirement) enlève les trois exports
du profil Ground spécialisé. Le JAR et la bibliothèque Java vérifient la
[révision JNI85](docs/build.md#jni-coordination-replay). Les bancs C/FFM
vérifient leur propre révision C35. Le [lot C35](docs/build.md#binding-advanced-parity-c35)
retire sept exports sans consommateur et qualifie les propriétaires avancés
sur le paquet JNI installé.
Le [profil Ground spécialisé](docs/build.md#jni-specialized-ground-profile)
résout et ouvre maintenant ses plans avec les propriétaires JNI communs.
Le [profil sur source physique](docs/build.md#jni-source-managed-profile)
retrouve son inspection fixe et compose la demande publique JNI jusqu'aux
reçus d'arrivée.
Les [anciens adaptateurs Java FFM des profils](docs/build.md#java-ffm-profile-adapters-retired)
et le [banc C/FFM direct](docs/build.md#legacy-c-ffm-retired) sont retirés.
Les [contrats Java de propriétaires et de captures](docs/build.md#jni-owner-snapshot-contracts)
exercent désormais le chemin JNI public.
Le [retrait C31](docs/build.md#profile-openings-c-abi-retirement) enlève six
ouvertures C de profils sans consommateur et leur sélection jextract.
Le [retrait C32](docs/build.md#steering-recipe-phase-c-abi-retirement) enlève
quatre terminaux C par recette couverts dans le produit Java par JNI.
Le [retrait des propriétaires Java FFM](docs/build.md#java-ffm-plan-owners-retired)
enlève les anciens adaptateurs de plan, d'exécution et du registre de steering.
Les preuves de groupe utilisent le vérificateur JNI.
Le [pilote SearchChangeSet Java/Rust](docs/build.md#search-change-java-rust-probe)
valide la lecture bornée commune, les propriétaires partagés et la régénération
sur changement d'un champ natif. Son ABI C sert au banc de développement.
Le [pilote d'état hôte Rust](docs/build.md#search-rust-query-state-probe)
raccorde les quatre opérations d'une requête à un état Rust qui pilote le
solveur natif. Il qualifie le refus de publication après copie préparée.
Le [retrait C33](docs/build.md#plan-execution-c-abi-retirement) enlève douze
anciennes entrées C de plan, de session, de suivi et d'exécution.
Le [retrait C34](docs/build.md#permit-protection-c-abi-retirement) enlève
l'ancien propriétaire C des protections de permis et ses projections FFM.
Le [retrait Java des populations FFM](docs/build.md#java-ffm-population-retirement)
fait passer les consommateurs de snapshots partagés directement par JNI.
Le [registre de steering intégré commun](docs/build.md#steering-builtin-registry)
est utilisé par le transport C et les recettes et programmes JNI. Le nouveau
contrat ciblé fixe les seuils de référence des termes avant le raccord public.
Les [deux surcharges pondérées](docs/build.md#jni-weighted-steering) utilisent
le terminal JNI du même registre. L'admission wire conserve les largeurs
de référence et précède l'évaluation native. Les appels Java FFM orphelins
sont retirés et les bancs C consomment encore leurs points d'entrée.
Les [compositions directes](docs/build.md#jni-direct-steering) passent par le
terminal JNI commun. Les deux projections FFM directes sont retirées.
Les [sélections et gardes autonomes](docs/build.md#jni-steering-selection)
utilisent le noyau C++ depuis JNI. La façade `Steering` est libérée de FFM.
La [table générique de destination](docs/build.md#jni-destination-table)
partage le résultat natif immuable sous des alias JNI confinés.
Les [préférences de champ](docs/build.md#jni-field-steering) utilisent JNI.
Leurs observations et préférences partagent les conversions des champs
Ground/Volume et leurs anciennes projections FFM sont retirées.
Les [préférences latérales et de section](docs/build.md#jni-steering-guide)
partagent l'admission fixe des champs et la projection de cible de la formation.
Les [cibles fixes et la pose](docs/build.md#jni-fixed-steering-targets) utilisent
JNI, avec la lecture du mouvement daté partagée par les compositions.
Les [collections et l'échantillonnage](docs/build.md#jni-steering-target-collections)
complètent le raccord JNI du service de cibles et retirent `TargetWire`.
La [fabrique publique du registre de lissage](docs/build.md#jni-smoothing-registry-public-factory)
utilise le propriétaire JNI emprunté par les plans et sessions. Ses anciennes
projections Java FFM sont retirées, avec les points d'entrée C des bancs conservés.
La [capture publique de modèle](docs/build.md#jni-catalogue-model-owner) appartient
au propriétaire du catalogue. Les deux bancs FFM créent leurs propriétaires
via le protocole C qu'ils exercent.
Le [JAR de production JNI](docs/build.md#legacy-c-ffm-retired) et ses
contrôles se construisent sans jextract ni source set FFM.

Les dépendances qualifiées et leurs limitations sont archivées dans
[docs/build.md](docs/build.md) et [docs/architecture.md](docs/architecture.md) :
[builders des deux formes](docs/architecture.md#jni-profile-builder),
[profil entier](docs/architecture.md#jni-profile-facade),
[contexte](docs/architecture.md#jni-public-context),
[demande](docs/architecture.md#jni-public-agent-request),
[session](docs/architecture.md#jni-public-session),
[plan/exécution](docs/architecture.md#jni-public-plan-execution),
[choix](docs/architecture.md#jni-public-choice) et
[phase](docs/architecture.md#jni-public-phase). Leur réutilisation est obligatoire ;
ce fichier ne conserve pas leur journal de réalisation.

#### Prochaine action concrète

Le [paquet JNI et les bancs C](docs/build.md#binding-separate-native-products)
ont des cibles distinctes. Reprendre la [matrice de parité](docs/build.md#binding-contract-coverage)
sur le vrai paquet JNI85 et rattacher chaque capacité C++ publique à sa chaîne
Java, à son entrée directe ou à un écart explicite. Le [précontrôle de sélection](docs/build.md#jni-public-source-selection)
expose les modes statique et réparable sur le propriétaire de profil.
Le [secours coordonné](docs/build.md#jni-public-contingency) rattache la
branche et la fenêtre du permis public au reçu appliqué du vrai pair.
Le [voisinage JNI82](docs/build.md#jni-public-neighbor-snapshot) expose les
lectures sous quotas et partage l'index entre les deux propriétaires publics.
L'[index de voisinage hôte](docs/build.md#jni-host-neighbor-index) utilise
le même propriétaire, le même grant de lecture et la publication atomique.
Le [calendrier JNI84](docs/build.md#jni-coordination-schedule) conserve les
routes déclarées et le chemin sélectionné. Le [rejeu JNI85](docs/build.md#jni-coordination-replay)
contrôle les débuts en attente et règle les reçus sur les mêmes autorités
physiques, avec un prêt par opération et une identité distincte des adresses.
Le [banc Java/Rust](docs/build.md#coordination-replay-java-rust) vérifie le
même rejeu et la propagation d'une largeur de membre depuis l'en-tête C++
jusqu'au contrôle de types Rust. La projection C du banc est privée.
Les trois bancs Rust [partagent l'émetteur des valeurs C](docs/build.md#shared-c-binding-values).
Cette extraction préserve les déclarations C/Rust et les exports des trois ponts.

Les [trois familles contexte/Volume](docs/build.md#jni-context-volume-package)
se vérifient sur le paquet JNI. La comparaison avec un vrai propriétaire C
est une tâche distincte.

Les [diagnostics de visite et de fournisseur](docs/build.md#external-volume-c-abi-retirement)
et la géométrie partagée sont vérifiés sur JNI. C36 retire le fournisseur
Volume externe C après le raccord de ses derniers scénarios utiles.

Le [lot C37](docs/build.md#geometry-query-c-abi-retirement) raccorde
`GeometryValues` et `GroundImport` au paquet JNI, corrige le statut de
perte de précision et retire l'import Ground et la consultation Volume C.

Le [lot C38](docs/build.md#ground-query-c-abi-retirement) retire les quatre
consultations Ground avec leurs projections. Le paquet JNI qualifie les
pages des trois types et la fermeture confinée. Le banc natif garde le
témoin de partage de topologie et son test de durée de vie.

Le [lot C39](docs/build.md#resident-geometry-c-abi-retirement) retire les
fabriques et ouvertures C résidentes. Les captures JNI partagées, les quotas,
les refus de publication et les trajets réparables ont été qualifiés.

Le [lot C40](docs/build.md#context-registry-c-abi-consolidation) regroupe les
ouvertures par défaut et celles avec registre de recherche dans
`WithRegistries`. Le descripteur et les sélections par profil gardent leur
contrat. La qualification conserve les refus, rappels et trajets des bancs.

Le [lot C41](docs/build.md#host-movement-source-c-abi-retirement) retire les
trois exports C de la source de mouvement hôte et de son profil. Les contrats
publics de source et de profil passent par le paquet JNI sans projection C.

Le [lot C42](docs/build.md#destination-fields-c-abi-retirement) retire les
neuf exports C de destination. Les contrôles du paquet JNI préservent les
quotas, les révisions et le partage des tables et des champs physiques.

Le [lot C48](docs/build.md#standalone-steering-c-abi-retirement) retire sept
entrées de steering autonome et leur banc C. Les bancs de recette et
de programme conservent des résultats attendus propres aux scénarios.

Le [lot C49](docs/build.md#steering-program-observation-c-abi-retirement)
retire les cinq exports de programme à cardinalité déclarée et leurs
enregistrements CTest. Les bancs restants partagent le rappel par source.

Le [lot C50](docs/build.md#steering-program-phase-c-abi-retirement)
retire les huit entrées C de phase par programme et par registre. Les phases
C directes conservent leurs consommateurs et leurs tests.

Le [lot C51](docs/build.md#steering-program-owner-c-abi-retirement) retire le
propriétaire C des programmes et leurs projections de composition, de profil
et de suivi. Les bancs restants utilisent les phases, recettes fixes et
signatures de recherche et de réparation qu'ils exercent encore.

Le [lot C52](docs/build.md#group-proof-c-abi-retirement) retire les six exports
C de preuve de groupe et son banc. Les tests des preuves directes ou partagées
s'exécutent sur le paquet JNI.

Le [raccord commun des bancs Rust](docs/build.md#rust-binding-probe-build) réunit
la génération, la compilation et le lancement des trois consommateurs. Le
[modèle RFUI](docs/architecture.md#binding-maintenance-rule) sert à isoler
le packaging et les conversions par langage. Le contrat natif reste l'entrée
commune. Le [pilote SearchChangeSet](docs/build.md#change-probe-native-signatures)
tire les types de lecture, de construction et d'inspection des déclarations
natives sélectionnées. Le pilotage des handles et des tampons relève du pont.

Le [lot C53](docs/build.md#steering-phase-c-abi-retirement) retire les phases
C, leur snapshot et leurs propositions et reçus avec permis. Les parcours
JNI vérifient notamment le refus d'une transition sous permis et le reçu
d'arrêt de l'autorité précédente. Le suivi orienté C garde les callbacks
et les prêts de trajectoire qu'il exerce.

Le [lot C54](docs/build.md#trajectory-borrow-c-consolidation) raccorde les
bancs C de suivi orienté au prêt générique et retire ses deux adaptateurs.
Les cinq contrats Java de trajectoire utilisent le paquet JNI et les
projections FFM sans appelant sont retirées.

Le [lot C55](docs/build.md#standalone-oriented-c-abi-retirement) retire les
deux ouvertures C de suivi orienté autonome, leur enveloppe et leur sampler.
Les six parcours de contexte sont accessibles sur le paquet JNI.

Le [lot C56](docs/build.md#oriented-world-c-abi-retirement) retire la liaison de
pose historique. Le paquet JNI couvre les mondes de planning et d'exécution
des contextes et des sessions mixtes. Les mondes C simples gardent leurs bancs.

Le [banc d'exécution Java/Rust](docs/build.md#generated-execution-rust-parity)
qualifie le refus de fermeture, la réconciliation du reçu et la dérive
d'un champ depuis les mêmes déclarations C++.

Le [lot C57](docs/build.md#trajectory-c-abi-retirement) retire les quatre
entrées C de prêt de trajectoire. Le paquet JNI prouve l'expiration, la
reprise des crédits après un rappel imbriqué et la validation physique.

Le [lot C58](docs/build.md#smoothing-registry-c-abi-retirement) retire le
registre et les passes hôtes C après comparaison avec le paquet JNI. Les
bancs du registre et les deux arrivées Volume couvrent ce périmètre.

Le [lot C59](docs/build.md#integrated-smoothing-c-abi-retirement) transfère le
lissage intégré au paquet JNI. Volume couvre réparation, changement d'épisode
et règlement du reçu précédent. Mixte protège transferts et jonctions dans
trois repères. Les sections appliquent leurs deux passes après fermeture des
profils et conduisent jusqu'à l'arrivée observée.

Les [dispositions wire partagées](docs/build.md#binding-shared-wire-layout)
retirent la dépendance de compilation du paquet JNI au header de test C.
Les dimensions restent calculées depuis les mêmes déclarations et les seuils
de quota sont vérifiés sans déplacer de propriétaire.
Les ponts C générés sous `platform-test/` servent de preuve pour la génération
multilangage.

Le [lot C60](docs/build.md#profile-section-request-c-abi-consolidation)
transfère les preuves de requête et les choix de stratégies au paquet JNI,
avec les quotas de conversion mesurés par le profil natif. Le C conserve une
entrée de résolution pour les bancs qui exercent encore les stratégies hôtes.

Le [lot C61](docs/build.md#profile-inspection-c-abi-retirement) retire les
deux vues d'inspection C des sections et de la provenance de réparation.
Le paquet JNI couvre les valeurs, le confinement, les clés et la provenance
après fermeture. La disposition partagée utilisée pour les crédits du
registre de lissage reste dans le support.

Sur Windows, la portée ciblée C61 passe. Rejouer les bancs Linux de ce lot
quand WSL répond. Le contrôle de formatage a été repris sous Windows avec
la version épinglée.

Le [paquet C de SearchChangeSet](docs/build.md#installed-change-binding)
sépare maintenant le pont du banc et qualifie sous Windows un consommateur
Rust du préfixe installé, sans JDK. L'empreinte compare le header et le
binaire de cette ABI préliminaire. Le paquet garde les quotas et emprunts
synchrones précédents. Rejouer la qualification Linux du paquet, puis
préparer les profils avec rappels hôtes et leurs contrats de durée de vie.
[CMake, paquets installés](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html),
[SQLite, contrôle header/binaire](https://www.sqlite.org/c3ref/libversion.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Le [lot C62](docs/build.md#profile-section-resolver-c-abi-retirement) retire
le résolveur C des sections avec stratégies et ses rapports. Le paquet JNI
couvre les requêtes orientées, les seuils et les fabriques par couche jusqu'à
l'arrivée. La réparation avec autorité engagée garde sa publication et ses
reçus. Rejouer C62 sous Linux quand WSL répond.

Le [lot C63](docs/build.md#profile-catalogue-c-abi-retirement) retire les
ponts C d'assemblage du catalogue possédé et des couches de réparation,
avec les prêts de profils. Le paquet JNI couvre la propriété des deux
instantanés et la réparation mixte après fermeture du catalogue. Rejouer
le lot sous Linux quand WSL répond.

La [séparation du support JNI](docs/build.md#jni-support-build-isolation)
met les conversions JVM dans la cible qui les utilise. Le banc C et
l'archive commune compilent sans en-têtes JDK. Les exports et les tests
ciblés C, Java et Rust passent sous Windows. Rejouer le lot sous Linux
quand WSL répond.

Le [lot C64](docs/build.md#standalone-catalogue-c-abi-retirement) transfère les
seuils de capture et la fermeture du dernier prêt au catalogue JNI. Les
prêts directs et les modèles consommés depuis une table C sont conservés.
La qualification Linux reste ouverte.

Le [lot C65](docs/build.md#movement-request-c-abi-retirement) retire les deux
entrées C dédiées aux demandes de mouvement et sept records. Le paquet JNI
valide les permissions, la provenance et les plafonds cumulés avec et sans
réparation sous Windows. La qualification Linux reste ouverte.

Le [lot C66](docs/build.md#profile-request-c-abi-retirement) retire le
résolveur C général des demandes de profil. Le paquet JNI couvre le chemin
à zéro, la provenance commune facultative et les révisions et quotas de
réparation. Le banc des sections valide l'ouverture et le pilotage après
écrasement des clés et fermeture du profil. La qualification Linux reste
ouverte.

Le [lot C67](docs/build.md#configured-profile-ground-c-abi-retirement)
retire la création configurée et l'ouverture Ground historiques.
L'assembleur C couvre encore les drapeaux de spline. Le paquet JNI
valide leurs équivalents typés, les quotas de recherche et l'arrivée
observée après fermeture. La qualification Linux reste ouverte.

Le [lot C68](docs/build.md#volume-mixed-profile-c-abi-retirement) retire les
quatre ouvertures C des profils Volume et mixtes et la fabrique simple.
JNI qualifie les domaines, les plafonds et la réparation avec ports
stables. Le cumul d'octets hors plage rend `MEMORY_LIMIT` avant rappel.
Les bancs C gardent les ouvertures directes et les contextes.
La qualification Linux reste ouverte.

Le [lot C69](docs/build.md#repair-profile-c-abi-retirement) retire la
fabrique de profil avec réparation et le getter de domaines. Les bancs
conservent l'assemblage et contrôlent les appels aux providers. Les 21
vérifications natives et les neuf tâches Java/FFM passent sous Windows.
Linux reste à qualifier.

Le [paquet C de recherche](docs/build.md#installed-search-binding) installe
le graphe hôte et les opérations de requête avec le même registre C++.
Les huit cas Rust, le contrôle des layouts et les trois tests des
changements passent sous Windows. Le pilote de parité JNI compare le
chemin et les IDs pour A* et Dijkstra. Le test de dérive propage un
paramètre C++ aux trois sorties. Les raisons et limites sont dans docs.

Le [paquet C d'exécution](docs/build.md#installed-execution-binding)
installe la préparation déclarative, la proposition, le reçu, l'arrêt et
l'arrivée d'une phase. Le client publie les effets et garde son journal.
Le slot survit à un reçu inconnu. Six tests d'exécution, douze régressions
Rust et trois tests JNI passent sous Windows. Linux et les séquences
restent hors de cette qualification.

Le [lot C70](docs/build.md#profile-assembly-shortcuts-retirement) retire
les trois raccourcis C d'assemblage. Les 30 vérifications natives et
les scénarios Java/JNI et FFM ciblés passent sous Windows. Les parcours
vérifiés sont reportés dans la [matrice](docs/build.md#binding-contract-coverage).
Les vues MemorySegment des callbacks JNI restent empruntées. Les
downcalls jextract appartiennent aux bancs. Linux reste à qualifier.

Le [lot C71](docs/build.md#steering-recipe-shortcuts-retirement) retire
quatre exports et le banc C autonome de recette. Le paquet JNI couvre
les valeurs, le confinement, les refus et les quotas. Le registre C/FFM
garde la preuve de copie des clés et de refus du descripteur nul.
Le lecteur commun JNI rejette désormais les discordances de
cardinalité des termes avant les callbacks. Huit contrôles natifs et
quatorze tâches Java/FFM passent sous Windows. Linux reste à qualifier.

Le [lot C72](docs/build.md#planar-controls-shortcuts-retirement) retire trois
projections historiques de contrôle planaire. Les deux scénarios publics
passent sur le paquet JNI sans jextract. Les bancs C et FFM vérifient la
parité du rapport détaillé et les entrées brutes. Linux reste à qualifier.

La relecture locale de RFUI confirme trois éléments à appliquer ensemble :
une cible par binding, la génération renouvelée au build et un inventaire
des exports vérifiable. La source des signatures chez RGN reste la
déclaration C++ sélectionnée. Étendre le paquet C généré existant à
partir d'un besoin vérifiable hors JVM et mesurer les modifications
manuelles du contrat lors d'un changement de signature. Les façades
possèdent les références et emprunts propres à leur langage ; le kernel
possède les effets et les quotas. Réutiliser le transport C historique ou
basculer tout Java vers FFM dupliquerait la migration sans preuve d'un
gain. Les parcours Rust installés sous Windows couvrent les pages de
changements, la recherche statique avec rappels et le règlement
des reçus d'une phase déclarative. La qualification Linux du paquet
installé reste ouverte.
[RFUI](docs/architecture.md#binding-maintenance-rule),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/),
[SQLite, objets et durées de vie](https://sqlite.org/cintro.html),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Le [contrôle CTest du paquet C](docs/build.md#c-binding-export-inventory)
applique la vérification d'exports de RFUI avec le lecteur binaire déjà
utilisé pour JNI. Sur Windows, les 36 exports correspondent aux headers
générés et installés. Deux mutations de déclarations déclenchent les
diagnostics attendus. Pour poursuivre la voie multilangue, auditer
`NavigationBuilder::openSession` puis `NavigationSession::advance`,
`update`, `copyPath` et `admit` pour un parcours à départ fixe. Le
client Rust devra ouvrir la session depuis le paquet C installé, lui
fournir un changement révisé, copier le plan réparé et demander son
admission avec un grant explicite. Garder le snapshot de préparation
distinct de l'observation courante. Relever les portées de rappels et la
fermeture avant et après admission. Dénombrer les signatures et conversions
écrites à la main pour cette tranche. Le type Rust sûr relève du
consommateur, les invariants restent dans les propriétaires C++.

Le parcours utilise une topologie Volume conservée entre deux versions du
monde physique. Les providers Ground et Volume disposent déjà de la présence
et des arcs entrants nécessaires à la réparation. La source déclarée
statique ne fournit pas les arcs entrants et ses ordinaux ne constituent
pas une correspondance après reconstruction. Une API de source personnalisée
obligerait l'hôte à exposer les propositions, leurs identités et les deux
sens d'adjacence. Pour cette première session, garder la géométrie Volume
détenue et appliquer le lot de changements aux états dont la validation
physique évolue. Un changement de topologie relève d'un nouveau contrat
de correspondance. [Contrat incrémental natif](docs/kernel.md#incremental-family),
[D* Lite](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf),
[Lifelong Planning A*](https://www.cs.cmu.edu/~maxim/files/aij04.pdf),
[Stentz, D*](https://publications.ri.cmu.edu/optimal-and-efficient-path-planning-for-partially-known-environments),
[Recast/Detour, référence de navmesh](https://recastnav.com/classdtNavMesh.html).

Le [paquet C Volume](docs/build.md#installed-volume-binding) construit
et interroge l'arbre sparse depuis Rust. Il dispose de l'adaptateur
commun de monde physique et du handle partagé vers la topologie.
Les cinq catégories Rust, six régressions Rust d'exécution et six
contrôles natifs ciblés passent sous Windows. Une modification du
rapport natif se propage jusqu'à la déclaration Rust.

La [session Volume réparable](docs/build.md#installed-volume-session)
est qualifiée depuis Rust sous Windows. Le parcours vérifie le
refus périmé, la disparition du trajet, sa réparation, l'admission
et la fermeture après règlement explicite des reçus. La session
réutilise les valeurs déjà installées et son empreinte inclut les
quatre dépendances C. Linux reste à qualifier.

Les [catalogues et profils C](docs/build.md#installed-session-movement-profiles)
partagent les sélections déclaratives entre sessions. Les réparations
LPA*, D* Lite et D* et l'exécution passent depuis Rust sous Windows.
L'empreinte préliminaire de session change. Le [lot Ground](docs/build.md#ground-session-shortcut-retirement)
supprime deux raccourcis des bancs historiques sous les mêmes
assertions. Le paquet JNI couvre les cinq catégories publiques. La
[matrice](docs/build.md#binding-contract-coverage) pointe les preuves
directes encore portées par les bancs C de plan/session.

La [session Ground installée](docs/build.md#installed-ground-session) utilise
la même demande, le même profil et la même autorité que Volume. La
[copie détaillée](docs/build.md#legacy-session-detailed-path) remplace le
raccourci d'IDs dans les bancs historiques. Les validations Windows passent.
Linux reste ouvert, car le [runner n'a pas démarré](https://github.com/Melon-Trick/RGN/actions/runs/44017676761).

La [revue RFUI](docs/architecture.md#binding-maintenance-rule) confirme le
build propriétaire, la génération automatique et le contrôle des exports.
Une opération RGN reste définie en C++. Les langages FFI consomment le même
paquet C. Le Java actuel conserve JNI et sa gestion des références. Une
modification temporaire du rapport Ground atteint le C et le Rust sans
retouche du générateur. Une nouvelle signature de terminal demande encore
une sélection explicite. Les [dépendances Rust](docs/build.md#rust-transitive-header-dependencies)
sont lues depuis bindgen par CMake. Une liste de headers manuelle risquait
d'oublier Ground ou une future famille, et une génération systématique
recompilerait un client à jour.

Le JNI public et les bancs C historiques distinguent le départ canonique
et la reprise après reçu d'arrêt. Projeter les deux terminaux du noyau
et la réparation atomique avec nouveau départ dans le paquet C. Réutiliser
les révisions et l'observation générées. Vérifier les trois révisions
attendues avant de demander un nouveau grant de départ. Adopter le grant
uniquement si le noyau a engagé l'épisode. Le connecteur physique reste
un acte du noyau et son coût reste distinct de l'objectif de recherche.
Séparer réparation et réancrage en deux appels publierait un état
intermédiaire. Déduire un arrêt d'une pose statique perdrait le reçu et
la preuve d'autorité. Les trois appels partagent le mécanisme de rétention.
[D* Lite](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf),
[LPA*](https://www.cs.cmu.edu/~maxim/files/aij04.pdf),
[ISO C++, durée de vie](https://eel.is/c++draft/basic.life),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Le [raccord installé](docs/build.md#installed-session-departure) qualifie
les trois mutations sous Windows. Le [retrait historique](docs/build.md#legacy-stop-reanchor-retirement)
transfère les preuves de reprise sur et hors graphe au paquet installé.
Le [retrait des deux autres entrées historiques](docs/build.md#legacy-mobile-departure-retirement)
transfère les cas manquants au même paquet.

Les deux plafonds de composition dérivent des statistiques d'ouverture
natives. Reporter des valeurs absolues dans le test les figerait à une
plateforme. La copie des ports est qualifiée sur les propriétaires JNI, avec
ordre et provenance identiques après réparation. Les montages encore
consommés en C restent disponibles. Leurs structures FFM sont contrôlées
par l'inventaire des dispositions existant.
[ISO C++, ressources mémoire](https://eel.is/c++draft/mem.res),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

La [validation JNI](docs/build.md#source-composition-inspection-retirement)
reprend les plafonds exacts et la réparation avec les trois registres. La
[session C Ground/Volume](docs/build.md#installed-mixed-session) qualifie
les mêmes propriétaires via `NavigationBuilder::composition`. Assembler deux
sessions perdrait la réparation du graphe mixte et l'admission unique.

La projection C utilise la composition native avec les deux géométries
partagées, le sampler attaché au corps de l'ouverture et les sélections
explicites du catalogue. Les entrées Ground sont monde et les entrées
Volume restent locales. Le noyau normalise le quaternion ou vérifie les
axes cardinaux et applique les seuils de retour fournis. Le pont emprunte
les chaînes pendant l'ouverture et charge les tableaux natifs temporaires
au même grant et au PMR de la session. La lecture des ports copie par
capacité en conservant l'ordre, la provenance et le tampon au refus.
Les statistiques reprennent les compteurs natifs ; les coûts d'adaptation
restent dans le budget global. La projection ne crée aucune autorité.
[ISO C++, vues contiguës](https://eel.is/c++draft/span.overview),
[ROS REP-103, conventions de repères](https://www.ros.org/reps/rep-0103.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[D* Lite](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf).

La [copie de trajet installée](docs/build.md#installed-session-path-copy)
reprend les limites du dernier raccord historique de copie. Les deux
formes Java restent qualifiées via les propriétaires JNI.

Le rapport de copie C expose les révisions, le nombre de pas et les
octets de conversion requis. Vérifier la capacité, le plafond par appel
et la marge du PMR avant de consulter le solveur. Une arène de conversion
sous-quota applique ce plafond sans créer de grant. Le scratch interne
du solveur reste sous ses propres limites. La copie réussie accepte les
pas structurés et le coût préfixe ; un refus préserve les pas appelants.
Une lecture en deux appels sans provenance dans le résultat obligerait le
client à rapprocher lui-même les versions. Une copie directe dans le
format C l'exposerait à l'écriture partielle avant la validation native.
[ISO C++, vues contiguës](https://eel.is/c++draft/span.overview),
[ISO C++, ressources mémoire](https://eel.is/c++draft/mem.res),
[SQLite, tampon appelant](https://sqlite.org/c3ref/blob_read.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

RFUI sépare une cible de binding et son paquet de la bibliothèque C++.
Son build découvre les méthodes JNI depuis le Java. RGN reprend la
découverte automatique des entrées et l'isolation des produits avec le
C++ comme autorité. Clang lit les includes de la cible kernel liée et
produit les dépendances transitives des six projections C. Une source C++
n'exige plus de mise à jour d'un inventaire de headers dans CMake. Les
six familles conservent leurs règles d'export et leurs ABI. Maintenir une
liste par famille laisserait des includes transitifs hors contrôle. Un
globbing de l'arbre entier invaliderait des familles indépendantes.
C et Rust peuvent utiliser le paquet C ensemble. JNI garde son
adaptateur JVM et les règles du noyau restent dans le C++.
Les retours hôtes, la durée des emprunts et le règlement des effets
restent des politiques à qualifier, au-delà de la génération des types.
[Comparaison RFUI](docs/architecture.md#rfui-projection-dependencies),
[CMake, DEPFILE](https://cmake.org/cmake/help/latest/command/add_custom_command.html#command:add_custom_command),
[Clang, dépendances du préprocesseur](https://clang.llvm.org/docs/ClangCommandLineReference.html#dependency-file-generation),
[Ninja, depfile](https://ninja-build.org/manual.html#_depfile).

Le [modèle hôte du catalogue C](docs/architecture.md#installed-host-model-design)
compose maintenant le même contrat C++ que JNI. Le catalogue vérifie
la révision, les rappels partagent le crédit de l'opération et le
dernier détenteur libère l'état hôte.
La [preuve Windows](docs/build.md#installed-host-model) couvre l'exécution
jusqu'à l'arrivée, les refus et le chemin JNI public préexistant.
Le [lissage de session C](docs/build.md#installed-session-smoothing)
exerce la référence cubique, vérifie la continuité et règle l'arrivée
sur la courbe publiée. C et JNI partagent les protections des transferts
mixtes. Le [suivi linéaire C](docs/build.md#installed-session-retarget)
adopte l'autorité native avec sa politique et son crédit. L'arrivée à
l'échéance après reciblage, le refus du modèle et le reçu inconnu
passent sous Windows.

Le [retrait du modèle hôte historique](docs/build.md#legacy-host-model-retirement)
enlève la fabrique et les deux prêts de callbacks. Le paquet C vérifie
la table de modèles hôtes, les quotas exacts, le doublon et le conflit
gravité, et JNI couvre les références des captures et des dépendants.
L'assemblage historique reçoit une table de gravité seule.

Le [modèle échantillonné autonome](docs/build.md#legacy-sampled-model-retirement)
est qualifié sur JNI public sous Windows. Le retrait C65 enlève
trois exports et la projection FFM du rapport. Le [retrait des séquences
et de l'engagement C historiques](docs/build.md#legacy-declared-engagement-retirement)
qualifie les préparations publiques et les captures de reçus. L'ABI de
test 66 enlève six exports. Linux reste à qualifier.

Le [retrait du suivi historique](docs/build.md#legacy-following-admission-retirement)
qualifie la lecture du guide, la péremption et l'admission du registre
sur les deux propriétaires JNI. L'ABI de test 67 retire aussi les deux
ouvertures avec options devenues orphelines. Le paquet C conserve la
preuve de suivi linéaire et reciblage.

Le [retrait du registre de steering et des recettes C](docs/build.md#legacy-steering-registry-retirement)
qualifie les callbacks, les refus de composition, la recette physique
et la capture par le profil sur JNI. L'ABI C de test 68 retire douze
exports. Le codec des paramètres de profil reste consommé. Ses
enregistrements partagés sont distincts des charges propres à JNI.

Le [retrait des valeurs géométriques et contrôles planaires C](docs/build.md#legacy-geometry-values-retirement)
vérifie les cas représentables sur JNI et conserve le décodeur de
placement historique. L'ABI de test 69 retire sept exports.

Le [retrait des requêtes incrémentales et lots C autonomes](docs/build.md#legacy-incremental-query-retirement)
vérifie sur Windows la péremption et le refus atomique d'un lot partagé sur
JNI, ainsi que la réparation et la copie depuis le paquet C installé.
L'ABI de test 70 retire quatorze exports.

Le [retrait de la recherche statique C/FFM autonome](docs/build.md#legacy-static-query-retirement)
qualifie les requêtes, registres et délégations sur JNI, ainsi que les
sources hôtes et la copie de chemin dans le paquet C exercé par Rust.
L'ABI de test 71 retire neuf exports. Les tests JNI de délégation et de
capture en contexte sont indépendants de la génération FFM.

Le [retrait des registres injectés du banc C](docs/build.md#legacy-context-registry-retirement)
vérifie les ouvertures et les stratégies personnalisées sur JNI, dont le
crédit exact pour les neuf couples de domaine et stratégie incrémentale.
L'ABI de test 72 retire trente fonctions de registre et remplace trois
constructeurs par leurs formes intégrées.

Le [retrait des ouvertures C par contexte](docs/build.md#legacy-context-opening-retirement)
qualifie la capture statique, réparable et après arrêt sur JNI. Le plan
ou la session reste responsable de l'autorité pendant le règlement d'un
arrêt, même si la demande ferme. L'ABI de test 73 retire dix-huit exports.

Le [dernier retrait C/FFM](docs/build.md#legacy-c-ffm-retired) supprime
les vingt-cinq exports restants du banc, sa bibliothèque et sa
génération jextract. Les trois corpus Java/C++ passent sous Windows.
JNI garde ses deux fixtures de compatibilité. Rust exerce le paquet C
installé dans ses familles de géométrie, session et exécution.

La [comparaison RFUI sur la projection des sessions](docs/architecture.md#binding-session-cancellation-design)
garde le DSL et la propriété en C++, réutilise les déclarations générées
et limite le code spécifique à la frontière et à l'API idiomatique.
Le [raccord de l'annulation](docs/build.md#session-planning-cancellation-bindings)
expose le terminal en Java et depuis le paquet C. Le banc Rust obtient
l'appel depuis l'en-tête installé. Les reçus et le crédit de l'autorité
survivent à l'annulation dans les deux consommateurs.

L'[observation de l'autorité engagée](docs/build.md#c-live-execution-engagement)
est maintenant lisible depuis les sessions et exécutions autonomes du paquet
C. Le [contrat](docs/architecture.md#binding-live-engagement-design) conserve
les conditions du propriétaire C++ et facture les bornes à la lecture.
Le banc Rust couvre la péremption et le rappel de modèle. Un consommateur
de coordination garde l'admission distincte de cette lecture.

La [lecture de l'arrêt de session](docs/build.md#c-session-confirmed-stop)
rend la pose confirmée et l'exécution qui l'a produite. Rust vérifie
le nouveau départ sur le graphe ou via un raccord. La preuve de reprise
reste détenue et vérifiée par la session.

La [qualification des paquets](docs/build.md#binding-package-qualification)
réunit les sessions JNI, leur compatibilité et leurs exports, deux
contrats du noyau et les bancs exécutés depuis le paquet C installé.
Le workflow existant propose l'option `bindings` pour Linux. Le résultat
Linux reste ouvert après le [refus du runner avant exécution](https://github.com/Melon-Trick/RGN/actions/runs/44055770248).

Le [raccord régional](docs/build.md#regional-refinement-lookup-work)
restitue ses crédits de résolution depuis C++. Java expose ce
sous-total et le coût éventuel de mise en cache.
`AgentPlanRequest` reste le propriétaire des ouvertures locales.

Le [raffinement avec un profil résolu](docs/build.md#regional-profile-capture)
emploie la même configuration Java/C++ pour les fenêtres directes et la
réparation. Les fournisseurs qui possèdent leurs modèles refusent
les sélections qu'ils ne peuvent pas appliquer.

Les [filtres de domaine régionaux](docs/build.md#regional-domain-policy)
s'appliquent aux sources Ground et Volume typées. Une transition
entre fenêtres garde la permission de l'autorité admise.

Le [registre physique régional](docs/build.md#regional-search-registry)
accepte les fabriques Java qualifiées sur les fenêtres directes et réparables.
Une clé indisponible est refusée avant les chargements et le guide conserve
sa stratégie globale.

Le [catalogue régional C++](docs/build.md#regional-catalogue-policy) utilise
les choix résolus dans les régions et contrôle les ports, les phases
préparées et les transferts. Les [références JNI](docs/build.md#regional-catalogue-jni)
raccordent ce contrat à la géométrie et aux ports Java. Les parcours à deux
fenêtres atteignent l'arrivée en Ground et Volume, en direct et en réparation.

Les reprises [directe](docs/build.md#regional-catalogue-stop-jni) et
[sur guide réparable](docs/build.md#regional-repair-stop-jni) atteignent le
but initial après un arrêt confirmé. L'[audit du terminal fluide de demande](docs/build.md#agent-request-parity-jni90)
rejoue ses cinq catégories sur le paquet JNI90. Les
[sous-chaînes de profil](docs/build.md#profile-subchains-parity-jni90)
incluent désormais la réparation commune dans `ProfileRouting`.
Les [ouvertures de profils publiés](docs/build.md#published-profile-openings-jni91)
passent sur le paquet Windows. Les [fenêtres publiques JNI92](docs/build.md#regional-public-windows-jni92)
exercent les plafonds et rappels déclaratifs et géométriques après retrait
des deux exports internes. Le parcours public couvre maintenant le refus
avant résultat, l'emprunt du guide pendant le chargement et la facturation
unique du chemin matérialisé. Le
[raffinement sur guide vivant JNI93](docs/build.md#regional-live-guide-jni93)
utilise la façade publique jusqu'au transfert et à l'arrêt. Le
[guide unique JNI94](docs/build.md#regional-route-owner-jni94) qualifie
l'identité de l'hôte, les IDs complets et les limites du cache natif après
retrait de la copie privée. Le [plafond public du monde](docs/build.md#regional-world-aggregate-limit)
couvre maintenant deux plans en concurrence pour la même mémoire et sa
restitution, ainsi que les transferts déclarés, Ground et Volume.
La [source de mouvement hôte JNI95](docs/build.md#regional-host-movement-source-jni95)
couvre l'acquisition bornée et la durée de vie du catalogue. Les
[transferts de source hôte](docs/build.md#regional-host-source-rolling)
exercent la fenêtre locale et les chaînes de 4 et 12 fenêtres via le
terminal public. Le [retrait JNI96](docs/build.md#regional-local-raw-retirement-jni96)
raccorde les refus et la durée de vie des prêts aux parcours publics
et la garde du fournisseur au guide réparable. La
[reprise hôte JNI97](docs/build.md#regional-host-source-restart-jni97)
conserve le but, le monde et le budget cumulé des guides réparables.
La [source hôte profilée JNI98](docs/build.md#regional-profiled-source-jni98)
vérifie le modèle exact et les limites résolues sur les guides direct et
réparable. La [reprise sur port référencé](docs/build.md#regional-profiled-source-port-restart)
qualifie le connecteur, la transition locale, le port et les refus avant
chargement sur le paquet installé. La [lecture paginée publique](docs/build.md#regional-route-public-pages)
conserve les plafonds et le débit natifs. La
[fabrique de monde régional hôte](docs/build.md#regional-live-world-public)
partage le plafond et l'identité de monde entre les révisions observées.
Le [registre du guide abstrait](docs/build.md#regional-guide-registry-jni99)
conserve sa sélection lors des reprises et reste indépendant de la
recherche physique. Le [retrait de l'ouverture brute du guide réparable](docs/build.md#regional-repair-raw-retirement-jni100)
conserve les plafonds, les preuves d'exclusion et les règles de
fermeture sur la fabrique publique. La [résidence agrégée du monde régional](docs/build.md#regional-world-public-resident)
est lisible sur ce même propriétaire. L'[inspection directe sous sélection](docs/build.md#regional-direct-selected-lookup-jni101)
vérifie un port sous le crédit du guide, avant chargement. Le
[transfert régional coordonné JNI102](docs/build.md#java-coordinated-regional-transfer-jni102)
conserve les deux permis, le reçu et les fenêtres sous la même autorité.
La [preuve conjointe JNI103](docs/build.md#java-joint-regional-peer-jni103)
qualifie le passage Volume avec deux autorités, dont un pair en
maintien. Elle refuse une séparation non prouvée et un reçu de pair
modifié avant publication. Le [freinage régional sous deux reçus](docs/build.md#java-regional-pair-brake-jni103)
qualifie la révocation en Volume jusqu'à la restitution du permis et
de la fenêtre. L'[inventaire régional](docs/build.md#regional-jni-parity-audit)
suit le guide, sa réparation, le plan physique et l'autorité. La
[révision JNI104](docs/build.md#regional-repair-refresh-jni104) expose
l'adoption d'une nouvelle topologie sur le propriétaire réparable avec
son crédit d'origine et une reprise explicite. Le [domaine des sources
hôtes](docs/build.md#regional-host-source-domain-jni105) utilise le
filtre natif, avec refus avant chargement et conservation des sources
non taguées sous la politique combinée. Les écarts régionaux recensés
ont leurs preuves Windows. La qualification Linux reste ouverte.

L'audit coordination et évitement a raccordé le
[registre choisi du calendrier](docs/build.md#coordination-schedule-search-registry-jni106),
avec sélection, lectures et rejeu sous le même crédit. Le
[contrôle du permis JNI107](docs/build.md#jni-permit-match-107)
vérifie sans mutation la commande en attente et son observation,
avant ou après révocation. La qualification Linux reste ouverte.
La [population JNI108](docs/build.md#java-public-population-inspection-jni108)
expose l'inspection et l'alias sous plafond avec les réglages
de la préparation et les compteurs du même index. Le [rejeu
JNI109](docs/build.md#jni-replay-open-progress-109) restitue la
progression dès l'ouverture, dans le tableau fourni et sous le
crédit initial.

Le [banc C/Rust du rejeu](docs/build.md#coordination-replay-open-progress-rust)
projette le span mutable de `CoordinationReplay::open` dans la
tranche Rust et passe la comparaison Windows de l'ouverture
jusqu'aux reçus. La [lecture JNI110](docs/build.md#java-resolved-movement-lookup-jni110)
expose par clé les limites, durées et la révision du mouvement
effectif en planification et en réparation. Les bancs vérifient
l'accord avec les phases physiques et les plafonds de lecture.

La [lecture par indice JNI111](docs/build.md#java-resolved-movement-origins-jni111)
expose les trois origines sur la même table et remplace le
projecteur interne. La [capture publique JNI112](docs/build.md#java-resolved-model-capture-jni112)
retient le modèle effectif par indice dans la vue demandée, contrôle
sa révision et remplace le terminal interne. Les bancs Windows couvrent
les plafonds et l'échantillonnage après fermeture des sources. Les
[décisions de capture](docs/architecture.md#java-resolved-model-capture-design)
expliquent la réutilisation du handle et les coûts exclus.

La [résolution commune](docs/build.md#resolved-movement-reference-jni112)
du modèle de steering et du connecteur d'arrêt rejoint l'inspection et
la préparation natives. Le noyau décide du débit de comparaison et de la
révision. Le pont conserve son budget de conversion et la projection de
statuts. Deux contrats natifs et quatre cibles Java passent sous Windows.
[Raisons, seuils et sources](docs/architecture.md#resolved-movement-reference-design).

La [copie des ports JNI113/C](docs/build.md#session-composition-port-copy-jni113)
utilise une sortie directe et bornée en Java, contrôle les sorties
disjointes en C et vérifie la déclaration de l'emprunt à la génération.
Les consommateurs installés confirment le comportement Windows.
[Décisions et coûts](docs/architecture.md#session-composition-port-copy-design).

Les [copies de trajet C](docs/build.md#installed-session-path-copy) et
de ports partagent le [précontrôle des sorties](docs/architecture.md#session-copy-output-contract).
Quatre cas Rust sur paquet installé et le contrôle des exports passent
sous Windows. Le périmètre `bindings` inclut désormais les copies C et
Java et leurs refus. Le [dernier run GitHub](https://github.com/Melon-Trick/RGN/actions/runs/44130909931)
a été arrêté avant compilation pour facturation.

Les [cinq témoins du paquet JNI](docs/build.md#installed-dsl-parity-witnesses)
rejouent sous Windows la demande de mouvement, la composition du profil,
la phase de steering, le rejeu et la route régionale. Le périmètre
`bindings` les sélectionne également sous Linux. Le banc Rust du rejeu
reste une sonde privée de génération. La qualification Linux reste ouverte.

Les [fenêtres régionales hôtes](docs/build.md#installed-regional-host-window-witnesses)
ont leurs preuves installées Windows, y compris le refus de la deuxième
région et le domaine du profil réparable après fermeture du profil source.
Le [contrat public et natif](docs/architecture.md#regional-host-source-domain-design)
décrit désormais les mêmes conditions. Les deux cibles avancées entrent
dans le périmètre commun de qualification.

Le [raccord JNI114](docs/build.md#regional-acquisition-failure-order-jni114)
corrige le refus travail masqué par l'adaptation d'un retour nul et
qualifie le scratch, la première exception hôte et la libération de la
fenêtre sous Windows. Les [décisions](docs/architecture.md#regional-acquisition-failure-order-design)
placent la consultation du scope avant l'adaptation.

Les [fournisseurs Ground et Volume](docs/build.md#geometry-provider-resource-order-jni114)
consultent aussi le scope avant de valider leur résultat brut, sans
changer l'ABI ni le nombre d'appels. Les cas de ressources réussissent
sous Windows et entrent dans la qualification commune.
[Décisions et coûts](docs/architecture.md#geometry-provider-resource-order-design).

Les [rappels MovementSource](docs/build.md#movement-source-resource-order-jni114)
centralisent l'admission des résultats dans `Source::run`. Le défaut
de validation prématurée est reproduit puis corrigé. Les plans, la
publication réparable et les sources profilées passent sous Windows.
[Décisions et coûts](docs/architecture.md#movement-source-resource-order-design).

Les [rappels de préparation et de steering](docs/build.md#preparation-steering-resource-order-jni114)
préservent le statut de ressources et la cause réellement levée par l'hôte.
Le paquet Windows passe les cinq cibles. L'[admission du retour brut](docs/architecture.md#preparation-steering-resource-order-design)
conserve la même frontière JNI.

Le [lissage par registre, le suivi et le sampler Ground](docs/build.md#guidance-resource-order-jni114)
consultent leur scope avant de décoder. Le paquet Windows passe les cinq
cibles et les trois témoins rejoignent le périmètre commun.
[Propriétaires, coûts et limites](docs/architecture.md#guidance-resource-order-design).

L'inventaire croise les emprunts Java et les propriétaires natifs. La
préparation, le registre de steering, les sources physiques, les acquisitions
régionales, le guidage et les [rappels modèle/monde](docs/build.md#physical-callback-resource-order-jni114)
disposent de témoins installés. Le modèle et le monde réutilisent l'admission
sur `ModelScope` et `TrajectoryScope`, avec cinq cibles Windows vérifiées.
[Contrat et coûts](docs/architecture.md#physical-callback-resource-order-design).

Les [acquisitions de steering et de contingence](docs/build.md#steering-contingency-resource-order-jni114)
qualifient les refus de recette, de crédits et de scratch et leurs rapports
sous Windows. [Ordre d'admission et coûts](docs/architecture.md#steering-contingency-resource-order-design).

Le [lissage direct et les créneaux](docs/build.md#direct-smoothing-schedule-refusal-jni114)
passent leurs trois témoins et deux régressions sous Windows. Les ancres et
liens de topologie régionale débitent le travail déclaré avant adaptation.
[Contrats d'admission](docs/architecture.md#direct-smoothing-schedule-refusal-design).

Les [sources et fabriques de recherche Java](docs/build.md#search-callback-resource-order-jni114)
préservent le refus de quota, l'absence de chemin et le retrait de l'état.
Les trois témoins installés rejoignent le périmètre commun et les cas
de résultat absent sous quota disponible gardent leur diagnostic.
[Contrats d'admission](docs/architecture.md#search-callback-resource-order-design).

La prochaine action est la qualification du périmètre `bindings`
de bout en bout sous Linux avec le paquet JNI, les contrats C++ et
les consommateurs Rust du paquet C. Le lancement WSL depuis `/`
permet de rejoindre le dépôt et de réutiliser les arbres existants.
Le bindgen 0.66.1 sous `build/tools/bindgen/0.66.1/usr/bin` génère
une déclaration avec le libclang déjà installé.
La [qualification native des paquets](docs/build.md#binding-package-qualification)
passe ses 16 CTests sous Windows. Sous Linux, les deux contrats du
noyau, les exports du paquet C et les douze cas Rust passent.
Les cinq cibles Linux du lot recherche et les 30 tâches Java du
périmètre commun passent. Le [retrait des déclarations JNI périmées](docs/build.md#jni-retired-header-regression)
rétablit l'inventaire des 399 exports sous Linux, sans relien natif ni
changement de date des 58 en-têtes inchangés. Les régressions de
compatibilité et de requête brute passent après cette correction.
Rejouer le périmètre Windows, puis comparer les capacités qualifiées
et les écarts de la matrice de parité pour clôturer P46 sur preuves.

Les [rapports de session C](docs/build.md#generated-c-session-reports) et les
[terminaux de commande et d'interruption](docs/build.md#generated-c-session-commands)
appliquent le [parcours d'ajout d'une projection](docs/architecture.md#binding-language-adoption).
Étendre la génération aux familles requises par les consommateurs. Garder
la politique de projection explicite lorsqu'une opération engage une autorité,
emprunte une donnée ou transfère un propriétaire. Vérifier changement et
retrait par les exports puis par le consommateur installé.
Poursuivre la qualification Linux lorsque le runner peut démarrer.
Les seuls anciens adaptateurs ne bloquent plus le passage par le
produit JNI. Les critères de fin P46 s'appliquent encore.

La session C lit l'arrivée déjà détenue par l'autorité avec le codec des
observations. Le rapport de phase seul ne permettrait pas de prouver la
version et le temps de l'arrivée à coût nul. Un lot de changements portant
un ancien graphe reçoit le même refus périmé que le réancrage, sans allocation
de grant ni validation hôte. Le paquet C conserve son modèle de publication
distincte du monde courant. La preuve d'arrêt reste dans l'autorité native.
[D* Lite](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

[Gradle, source sets](https://docs.gradle.org/current/userguide/java_plugin.html#sec:source_sets),
[Oracle JNI, exceptions et références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract](https://github.com/openjdk/jextract).
Pour chaque retrait JNI, comparer le binaire aux déclarations `javac -h` avec
le [contrôle d'exports repris de RFUI](docs/build.md#jni-export-inventory), en
plus des scénarios qui couvrent les comportements. La projection C installée
garde ses propres vérifications d'exports et ses consommateurs Rust.
Garder le refus précoce des profils sans réparation et les seuils qualifiés.
Préserver le DSL C++ commun, les budgets et la propriété des commandes et reçus
pendant le raccord. Un consommateur JNI doit recevoir le vrai owner ; aucune
conversion d'un handle C en owner JNI. La fermeture d'un plan ou d'une autorité
en mouvement reste soumise au règlement des effets, même si ses fabriques
peuvent fermer indépendamment.

#### Décisions, raisons, alternatives et limites

- La [frontière de génération](docs/architecture.md#generated-language-bindings)
  conserve une définition typée native, une sélection d'exports et des politiques
  explicites. Réutiliser Clang, les lecteurs/émetteurs communs et contrôles dérivés.
  Les projections contenant JNIEnv/jobject restent propres à Java ; un backend
  Rust ne consommera pas JNI et n'est pas annoncé comme disponible.
  Pour les préférences fixes, réutiliser les codecs ou lecteurs communs pour
  les valeurs déjà prises en charge. Garder explicite la politique d'admission
  wire propre à chaque famille, avec ses seuils et son ordre observables.
  Le [critère de maintenance](docs/architecture.md#binding-maintenance-rule)
  est une déclaration C++ modifiée pour chaque évolution d'une forme déjà générée.
- La [comparaison RFUI](docs/architecture.md#rfui-binding-review) motive la
  séparation produit/binding/application et la génération du glue. Son entrée
  Java avec fragments C++ convient à sa cible JNI. RGN garde les déclarations
  natives comme autorité pour les deux backends. La [règle de
  maintenance](docs/architecture.md#binding-maintenance-rule) reprend aussi la
  cible CMake propre au binding. Les langages qui appellent du C partageront
  une projection générée des opérations qualifiées. Les bancs Rust vérifient
  déjà la génération, les exports et les politiques sur trois ponts privés.
  La première qualification hors JVM réutilisera `SearchChangeSet` et son
  générateur en testant un consommateur externe sur le paquet installé.
  Les [critères du paquet](docs/architecture.md#premier-paquet-hors-jvm)
  distinguent la preuve du banc de la qualification d'une ABI distribuée.
  Le [pilote validé](docs/architecture.md#binding-maintenance-pilot) rend
  les sorties JNI et C dérivables des mêmes types natifs. Garder les
  traductions de bord et les coûts de copies propres à chaque langage. Une
  factory personnalisée éprouve les appels dans les deux sens avec de vrais
  scopes et refus. Réutiliser le transport C historique du Java prolongerait
  sa maintenance. Un deuxième exemple de valeurs laisserait les callbacks
  hors preuve. Le [banc d'exécution](docs/build.md#generated-execution-rust-parity)
  vérifie la fermeture conditionnelle sur les deux projections de test. La
  qualification d'un SDK Rust demande une surface publique dédiée.
  [gdx-jnigen](https://github.com/libgdx/gdx-jnigen),
  [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
  [Rust FFI, callbacks](https://doc.rust-lang.org/nomicon/ffi.html#callbacks-from-c-code-to-rust-functions),
  [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).
- Réutiliser NativeOwner/Call, QueryScope, PMR/grants, codecs/rapports générés et
  captures existantes. Un objet garde un seul propriétaire natif. La résolution
  atomique commune/profil/requête et les permissions restent dans le kernel.
  Les demandes gardent leurs quatre formes : NavigationRequest seul, avec
  MovementRequest, NavigationSections ou les deux.
- BoundExecution désigne l'unique autorité. Commandes/reçus, interruption,
  engagement, arrêt, confirmations et reprise restent dans cette autorité.
  Préserver scopes, réentrance, threads, première cause, cleanup et refus avant
  effet. Les pairs des permis désignent les véritables autorités appliquées ;
  aucune preuve reconstruite depuis Info ou nouveau handle pour satisfaire un cast.
- Planning et observation courante restent distincts. Une réparation n'avance pas
  implicitement le live ; publication explicite avant reprise. Une recherche
  brute n'accorde ni admission ni certificat physique. Les refus et révisions
  continuent de venir du natif, y compris lorsqu'une façade les rend peu pratiques.
- Les tailles fixes viennent des contrôles C++ ; les rapports des vrais owners.
  Empreinte logique, conversion, mémoire PMR durable et mémoire JVM sont distinctes.
  Travail visité non remboursé, caps finis explicites, aucun retry ou grant neuf.
  Les limites du staging historique sans settings sont documentées dans
  [le contrat du builder](docs/architecture.md#jni-profile-builder).

Raisons : des schémas et owners parallèles multiplient la maintenance, et une
parité interne seule ne livre pas les builders publics demandés. Alternatives
écartées : recopier le transport C/FFM, réimplémenter les algorithmes/politiques en
Java, retirer une capacité difficile, déplacer seulement les fichiers, créer un
framework par façade ou ajouter un terminal factice/UNSUPPORTED pour basculer une
fabrique. Corriger un manque natif observé avec sources et tests ciblés.

Sources primaires indépendantes, appliquées aux contrats précis :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durées de vie), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et politiques de propriété),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(lecture des déclarations). L'architecture dans le périmètre convenu est déléguée ;
aucune approbation par étape. Ces sources motivent les contrats, pas leur validation.

#### Validation et critères de fin

Avant exécution, fixer la famille modifiée et ses régressions directes exactes
dans [tools/test/DEVELOPMENT.md](tools/test/DEVELOPMENT.md). Trois à cinq catégories
significatives : composition/consommateurs réels, contrats/compatibilité,
ownership/scopes/causes, ressources exactes et réduites, mutations/refus avant
effet et règlement des reçus. Tests publics avec le vrai produit Windows/Linux,
JDK25 et -Xcheck:jni ; aucune campagne générale par défaut.

Réutiliser arbres/objets/bibliothèques/classes/outils ; javac -h seulement pour les
déclarations natives modifiées, cibles natives explicitement nécessaires. Formatter
C++ write/check et naming ciblé avec bases existantes, non-parsés explicites ; Java
format/tokens/imports/idempotence. Aucun SDK, rapport/cache répété ou artefact
runtime implicite. Préserver steering.txt, foxglove, licences, FlameGraph, Studio
et les modifications utilisateur.

P46 n'est fini que lorsque façades, fabriques et chaînage public entier composent
réellement les mêmes owners JNI, préservent toutes leurs opérations et que les
anciens chemins C/FFM devenus inutiles sont retirés après inspection de leurs
consommateurs. Une bascule partielle ne clôture pas cette tâche. Archiver contexte,
décisions, sources, résultats et limites dans docs/, commit/push par unités
cohérentes ; remplacer ce bloc seulement lorsque P46 entier est accompli.
Le backlog global et l'objectif restent actifs jusqu'à qualification complète.
