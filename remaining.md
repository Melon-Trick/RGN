# Travail restant — refonte depuis zéro

Les [évaluations pondérées](docs/build.md#jni-weighted-steering), les
[compositions directes](docs/build.md#jni-direct-steering) et les
[sélections autonomes](docs/build.md#jni-steering-selection) passent par JNI.
La [table générique de destination](docs/build.md#jni-destination-table) passe
par JNI. Les champs [Ground](docs/build.md#jni-ground-destination-field) et
[Volume](docs/build.md#jni-volume-destination-field) utilisent le propriétaire
JNI commun. Les propriétaires Java FFM des champs sont retirés.
Le [registre public de lissage](docs/build.md#jni-smoothing-registry-public-factory)
compose les stratégies hôtes avec les plans et sessions JNI.
La [capture de modèle](docs/build.md#jni-catalogue-model-owner) relève
du propriétaire du catalogue. Les bancs C/FFM utilisent leurs fixtures directes.
Le [JAR JNI autonome](docs/build.md#ffm-test-source-set) s'appuie sur un
source set de production distinct des bancs C/FFM. Les [contrats de
contexte et Volume](docs/build.md#jni-context-volume-package) ont maintenant
leurs tâches de paquet autonomes. Le [lot C36](docs/build.md#external-volume-c-abi-retirement)
raccorde les tests de géométrie et de fournisseur à JNI et retire deux
exports C du fournisseur Volume externe.
Le [lot C37](docs/build.md#geometry-query-c-abi-retirement) raccorde les
valeurs et l'import Ground au paquet JNI et retire les exports C
d'import Ground et de consultation Volume.
Le [lot C38](docs/build.md#ground-query-c-abi-retirement) retire les quatre
consultations Ground. Le [lot C39](docs/build.md#resident-geometry-c-abi-retirement)
retire six entrées C de géométries résidentes. Le [lot C40](docs/build.md#context-registry-c-abi-consolidation)
ramène les ouvertures C des contextes construits à trois entrées à sélection
de registres commune. Le [lot C41](docs/build.md#host-movement-source-c-abi-retirement)
retire le raccord C de la source de mouvement hôte. Le [lot C42](docs/build.md#destination-fields-c-abi-retirement)
retire les fabriques et lectures C de destination. Le [lot C43](docs/build.md#field-steering-c-abi-retirement)
retire les cinq préférences autonomes de champ du banc C. Le
[lot C44](docs/build.md#steering-guide-c-abi-retirement) retire les cinq
adaptateurs C de guides latéraux et de section. Le
[lot C45](docs/build.md#traffic-steering-c-abi-retirement) retire quatre
adaptateurs C de circulation. Le [lot C46](docs/build.md#flock-formation-c-abi-retirement)
retire cinq adaptateurs C de flock et de formation. Le
[lot C47](docs/build.md#autonomous-targets-c-abi-retirement) retire huit
adaptateurs C de cibles autonomes. Le [lot C48](docs/build.md#standalone-steering-c-abi-retirement)
retire le steering autonome du banc C. Le [lot C49](docs/build.md#steering-program-observation-c-abi-retirement)
retire la variante d'acquisition de programme à cardinalité fournie par l'hôte.
Le [lot C50](docs/build.md#steering-program-phase-c-abi-retirement)
retire les phases C par programme et par registre. Le
[lot C51](docs/build.md#steering-program-owner-c-abi-retirement) retire le
propriétaire C et les projections de programme pour la composition, les
profils et le suivi. Le [lot C52](docs/build.md#group-proof-c-abi-retirement)
retire les preuves C de départ, d'arrêt et de trace. Le
[lot C53](docs/build.md#steering-phase-c-abi-retirement) retire les phases,
leur snapshot et les propositions et reçus C avec permis. Le
[lot C54](docs/build.md#trajectory-borrow-c-consolidation) enlève les deux
adaptateurs C du prêt de steering et raccorde les contrats Java de trajectoire
au paquet JNI. Le [lot C55](docs/build.md#standalone-oriented-c-abi-retirement)
retire les ouvertures C de suivi orienté autonome. Le
[lot C56](docs/build.md#oriented-world-c-abi-retirement) retire les rappels C
orientés des contextes et des sessions mixtes après couverture sur JNI.
Le [lot C57](docs/build.md#trajectory-c-abi-retirement) retire le dernier prêt
de trajectoire C et ses descripteurs après validation sur le paquet JNI.
Le [banc d'exécution Java/Rust](docs/build.md#generated-execution-rust-parity)
qualifie la fermeture conditionnelle et la dérive des projections sur une
autorité partagée.

Les [fabriques publiques du DSL](docs/build.md#jni-public-factory-cutover)
utilisent les propriétaires JNI pour les modèles, la préparation, les
recherches, les profils, les contextes, le steering et l'évitement. Le [retrait
C28](docs/build.md#avoiding-sampled-c-abi-retirement) supprime les ouvertures C
avec évitement et la recherche échantillonnée. Le [retrait
C29](docs/build.md#preparation-c-abi-retirement) enlève la préparation générique
C/FFM. Le [retrait C30](docs/build.md#specialized-ground-c-abi-retirement)
enlève les trois exports du profil Ground spécialisé déjà raccordé à JNI.
Le [retrait C31](docs/build.md#profile-openings-c-abi-retirement) enlève six
ouvertures C de profils déjà couvertes par les propriétaires publics JNI.
Le [retrait C32](docs/build.md#steering-recipe-phase-c-abi-retirement) enlève
quatre terminaux de préparation et de continuation C par recette.
Le [retrait C33](docs/build.md#plan-execution-c-abi-retirement) enlève douze
entrées C orphelines de plan, de session, de suivi et d'exécution.
Le [retrait C34](docs/build.md#permit-protection-c-abi-retirement) supprime
le transport C de protection des permis dont le produit Java utilise JNI.
Le [retrait Java des populations FFM](docs/build.md#java-ffm-population-retirement)
enlève le propriétaire et les projections Java de secours. Les bancs C
continuent d'exercer la trace, le groupe et le guidage partagé.
Le [profil sur source physique](docs/build.md#jni-source-managed-profile)
est raccordé au contrat JNI jusqu'à l'arrivée observée. Les
[adaptateurs Java FFM orphelins des profils](docs/build.md#java-ffm-profile-adapters-retired)
sont retirés, ainsi que les [propriétaires Java FFM de plan, d'exécution et du
registre de steering](docs/build.md#java-ffm-plan-owners-retired). Le
[pilote multilangue SearchChangeSet](docs/build.md#search-change-java-rust-probe)
valide le cas des snapshots paginés Java/Rust. La qualification des derniers
consommateurs publics et le retrait des exports C/FFM historiques se poursuivent.
Le [refus d'une session sans réparation](docs/build.md#profile-session-repair-preflight)
passe avant toute préparation. La [séparation native](docs/architecture.md#binding-native-product-boundaries)
identifie les dépendances JNI restantes au transport C des bancs.
Le [chargeur JNI80 autonome](docs/build.md#binding-independent-revisions)
retire la dépendance de révision. Le [paquet JNI autonome](docs/build.md#binding-separate-native-products)
et les bancs C/FFM ont leurs propres cibles. Le [lot C35](docs/build.md#binding-advanced-parity-c35)
retire sept exports historiques et qualifie les captures et propriétaires
avancés sur le paquet. Le [précontrôle autonome des sources](docs/build.md#jni-public-source-selection)
est accessible sur JNI. Le [lot JNI81](docs/build.md#jni-public-contingency)
raccorde aussi les secours aux permis coordonnés. Les [lectures de voisinage
JNI82](docs/build.md#jni-public-neighbor-snapshot) partagent l'index et le grant
de préparation. Un [index hôte](docs/build.md#jni-host-neighbor-index) peut
fournir les recouvrements sous les mêmes quotas. Le [calendrier JNI84](docs/build.md#jni-coordination-schedule)
capture les routes, sélectionne le chemin et décode ses créneaux. Le
[rejeu JNI85](docs/build.md#jni-coordination-replay) contrôle la frontière
réelle et les reçus Java. Le [banc comparatif Rust](docs/build.md#coordination-replay-java-rust)
qualifie ce scénario et la génération d'une variation de signature.

Les [fabriques publiques régionales](docs/build.md#jni-public-regional-route)
utilisent JNI pour le guide, les fenêtres, la reprise et la réparation.
Les [exports régionaux C](docs/build.md#regional-c-abi-retirement) sont retirés.
Le reste du chemin C/FFM doit encore être migré.

La [création du registre de steering JNI](docs/build.md#jni-steering-registry-factory)
consomme maintenant les limites du SDK et des contrôles générés depuis le C++.
**20 catégories ciblées Windows/Linux** passent, avec recettes, programmes et
consommateurs physiques Ground/Volume. La bascule des fabriques publiques et
le retrait C/FFM restent ouverts.

La [source de graphe fini](docs/build.md#declared-movement-source) appartient
au kernel C++. La recherche échantillonnée Java conserve les mêmes modèles,
propositions et contrôles physiques via JNI.

Le backlog global reste **17/22** ; cette qualification ne couvre pas les
terminaux et propriétaires restants.

Le [volume sparse JNI](docs/build.md#jni-volume-owner) et ses vraies requêtes
passent 20/20 contrôles ciblés Windows/Linux avec les régressions profils.
La [chaîne JNI Volume/profil/contexte/requête/plan statique](docs/build.md#jni-context-plan-owners)
prépare ses vraies séquences physiques avec 30/30 contrôles ciblés Windows/Linux.
Le [raccord Ground JNI](docs/build.md#jni-ground-owners) utilise maintenant les mêmes
contextes/plans : vraie géométrie et sampler multi-états/vue sous quotas,
34/34 catégories ciblées Windows/Linux. La [composition JNI Ground/Volume](docs/build.md#jni-source-composition)
capture ports/transferts/placements et acquiert le sampler par corps dans la même
chaîne ; 34/34 catégories ciblées passent avec ses régressions directes.
Le [Volume externe JNI](docs/build.md#jni-external-volume) rejoint ces mêmes owners
et consumers, avec ses IDs hôtes conservés et 60/60 catégories ciblées passant
sur les deux OS avec régressions directes. La [source physique hôte JNI](docs/build.md#jni-movement-source)
partage le catalogue et prépare ses vrais parcours, avec 40/40 catégories ciblées
passant. Les [sessions physiques JNI](docs/build.md#jni-physical-session) qualifient
désormais ce consumer incrémental, LPA*/D* Lite/D* et les réparations réelles
Ground/Volume/source hôte avec des changements immuables partagés ; 40/40 catégories
ciblées passent avec leurs régressions directes Windows/Linux.
L'[autorité JNI](docs/build.md#jni-execution-authority) raccorde admission,
commandes/reçus, interruption et captures engagement/stop, avec 30/30 catégories
ciblées passant sur les deux OS. La [reprise après arrêt JNI](docs/build.md#jni-stop-recovery)
raccorde les preuves natives aux mêmes builders/sessions et connecteurs physiques ;
30/30 catégories ciblées passent avec ses régressions directes. Le
[smoothing JNI](docs/architecture.md#jni-smoothing) raccorde registre et passes
intégrées/custom aux vrais plans/sessions ; [preuves et limites](docs/build.md#jni-smoothing).
Le [registre de steering JNI](docs/architecture.md#jni-steering-registry) raccorde
les six axes, validateurs, observations complètes et consumers de profils au
même noyau. Le [suivi physique de session JNI](docs/architecture.md#jni-following-world)
partage le même monde capable, registre, modèles et autorité, avec acquisition
de la seule branche de programme choisie. L'[exécution statique JNI](docs/build.md#jni-static-execution)
rejoint ce contrat commun avec son unique slot et son grant d'origine : 44/44
catégories ciblées passent avec les régressions directes. Les [terminaux steering/
coasting/frontière JNI](docs/build.md#jni-steering-execution) partagent maintenant
les commandes, modèles et grant conservé ; 80/80 catégories ciblées passent avec
leurs régressions directes. Les [populations/requêtes JNI et le steering indépendant](docs/build.md#jni-avoidance-population)
partagent maintenant l’index et son PMR, avec 30/30 catégories ciblées passant.
Les [engagements/alternatives et inputs coordonnés JNI](docs/build.md#jni-coordinated-inputs)
composent branches et fenêtres dans build/continue steering ; 30/30 catégories
ciblées passent avec leurs régressions directes Windows/Linux. Autres terminaux
coordonnés, sources de voisinage custom, recherche custom et DSL public restent
ouverts.

La [génération multilangue demandée](docs/architecture.md#generated-language-bindings)
est prioritaire avant d'étendre le glue manuscrit : source C++ commune et
politiques explicites. Le [chaînage/profils partagés](docs/build.md#generated-profile-probe)
passe sa qualification ciblée ; la [fermeture d'autorité](docs/build.md#generated-execution-probe)
est également éprouvée. La [première famille générée du produit](docs/build.md#generated-change-bindings)
remplace maintenant NativeChanges sous JNI3/C25, avec collections bornées et vrais
consumers natifs. La [famille des factories statiques](docs/build.md#generated-search-factories)
réutilise les conversions communes et passe 30/30 catégories ciblées Windows/Linux
avec ses régressions directes. Les [factories incrémentales générées](docs/build.md#generated-incremental-factories)
raccordent maintenant les vraies mutations aux sessions physiques ; 30/30 catégories
ciblées passent sur les deux OS avec leurs régressions directes. Les
[queries JNI brutes et sources hôtes](docs/build.md#jni-raw-queries) composent aussi
les registres intégrés/custom et les réparations natives ; 30/30 catégories ciblées
passent avec leurs régressions directes. La [première entrée publique statique](docs/build.md#jni-public-static-query)
utilise maintenant JNI, avec 30/30 catégories ciblées Windows/Linux et ses
régressions directes. Les [adaptateurs incrémentaux et batch](docs/build.md#jni-public-incremental-adapters)
passent les mêmes contrats publics sur JNI et leurs régressions directes, avec
50/50 catégories ciblées ; leurs fabriques publiques attendent le raccord cohérent
des registres/contextes. Les [contrats de registres sur JNI](docs/build.md#jni-public-registry-adapters)
passent aussi 84/84 exécutions ciblées Windows/Linux avec leurs régressions directes,
dont captures de contexte, refus de scope et diagnostics de retraite. Les fabriques
publiques attendent encore leurs contextes connectés ; DSL et retrait C/FFM restent ouverts.
La [sélection indépendante des registres dans les contextes JNI](docs/build.md#jni-context-registry-selection)
passe 44/44 exécutions ciblées Windows/Linux avec ses consommateurs directs ;
le raccord des fabriques publiques et du DSL reste requis.
La [façade GroundMesh complète sur JNI](docs/build.md#jni-public-ground-adapter)
passe 30/30 exécutions ciblées Windows/Linux avec les captures physiques directes ;
ses fabriques attendent la même fermeture de dépendances.
La [façade VolumeGeometry sur JNI](docs/build.md#jni-public-volume-adapter)
passe 34/34 exécutions ciblées Windows/Linux, dont quotas de provider et captures
physiques ; ses fabriques restent à basculer avec les contextes publics.
Les [modèles sampled/Hosted sur JNI](docs/build.md#jni-public-model-adapter)
passent 52/52 exécutions ciblées Windows/Linux avec leurs captures directes ;
catalogues/profils, fabriques et retrait de leur ancienne chaîne restent ouverts.
Les [lectures/captures catalogue bornées](docs/build.md#jni-catalogue-projections)
passent 28/28 exécutions ciblées Windows/Linux.
Les [façades catalogue/sélection JNI](docs/build.md#jni-public-catalogue-adapter)
passent 36/36 exécutions ciblées avec profils et préparation physique ; les
profils publics/contextes puis fabriques et DSL restent à raccorder. L'[entrée de profil
avec grant natif commun](docs/build.md#jni-profile-setup-grant) passe 34/34
exécutions ciblées ; elle réutilise le convertisseur de sélection sans peer
intermédiaire, avant le raccord complet des builders et terminaux publics. Les
[sélections différées communes](docs/build.md#jni-deferred-profile-algorithms)
passent 36/36 exécutions ciblées avec le DSL public Ground/Volume. Le raccord entier des profils et consommateurs reste ouvert. Les
[stratégies/réparations par couche](docs/build.md#jni-profile-algorithm-layers)
passent 36/36 exécutions ciblées avec les consumers physiques ; garde courante
JNI6/C25. Autres déclarations et bascule publique complète restent dans P46.
La parité complète et le retrait
FFM/C restent requis ; aucun point global clos par cette étude.

La [refonte JNI du binding](docs/architecture.md#jni-binding-refoundation) raccorde
les [valeurs publiques et le chargeur](docs/build.md#jni-public-values), avec
32/32 validations ciblées Windows/Linux. Les autres familles restent FFM/ABI25.
Les [owners JNI de modèles/préparation](docs/build.md#jni-movement-owners) passent
leur qualification interne ciblée ; le raccord public des captures/catalogues/
profils et de leurs consommateurs reste requis. Le [catalogue JNI](docs/build.md#jni-catalogue-owner)
est qualifié dans ce périmètre interne. La [sélection possédée](docs/build.md#jni-selection-owner)
et le [choix de steering](docs/build.md#jni-steering-choice-owner) sont capturés
par les [profils JNI natifs](docs/build.md#jni-profile-owner), avec configurations,
requêtes et consommateurs de modèles réels. Leur qualification interne passe
40/40 contrôles ciblés Windows/Linux ; les contextes/plans statiques Volume
sont maintenant raccordés dans leur périmètre interne. Leurs extensions et le
basculement public cohérent des sessions, de l'autorité, des factories et du DSL
restent requis ; leurs propriétaires JNI internes sont qualifiés dans les lots ci-dessus.
La [politique externe des profils](docs/build.md#native-profile-request-policy)
appartient au kernel ; aucune nouvelle interprétation Java n'est introduite.
La migration complète et la parité restent ouvertes : le total reste **17/22**.

Le [raccord suivi/reprise C/Java](docs/build.md#profile-following-recovery-bindings),
[afterStop JNI](docs/build.md#legacy-context-opening-retirement) et
l'[assemblage commun typé](docs/build.md#common-profile-assembly) sont qualifiés
dans leur périmètre, ainsi que les [mondes orientés C/Java](docs/build.md#java-oriented-context-worlds).
ABI **25** explicite ; la migration du callback RgnValidatePhase date de l'ABI 18. La
[validation physique avec trajectoire native](docs/build.md#shared-physical-trajectory)
est qualifiée dans son périmètre ; le [transport C des engagements](docs/build.md#retained-movement-engagement-transport)
et leur [façade Java](docs/build.md#java-movement-engagement) sont qualifiés dans
leur périmètre, avec callbacks hôtes conservés. Le [terminal C générique](docs/build.md#generic-movement-preparation) est qualifié
dans son lot ; sa [façade Java générique](docs/build.md#java-generic-movement-preparation)
est maintenant qualifiée. La [préparation individuelle C](docs/build.md#prepared-movement-transport)
et sa [façade Java](docs/build.md#java-prepared-movement) raccordent monde live,
checks physiques complets et diagnostics. L'insertion de modèles communs dans les catalogues/profils Java et leurs racines
est raccordée ; les [contextes physiques des modèles C/Java](docs/build.md#host-model-physical-context)
exposent crédits/scratch et sampleInWorld dans leur lot. Le [partage d'allocation
C++ du modèle et du sampler](docs/build.md#owned-movement-allocation) est qualifié ;
les [adaptateurs JNI hôtes/sampler](docs/build.md#jni-model-adapters) sont qualifiés
dans le banc, mais le terminal sampler public Java et les checks riches historiques
restent ouverts dans la parité. Les [transferts sous gravité C/Java](docs/build.md#profile-gravity-transfer-binding)
et leurs effets jusqu’aux reçus sont qualifiés dans leur périmètre. La [composition mixte native sous profil résolu](docs/build.md#native-source-composition)
est qualifiée dans son périmètre : génération commune statique/session, capture
possédée, plusieurs ports et transferts. Les [ouvertures mixtes à profil C/Java](docs/build.md#profile-composition-transport)
utilisent ce service, comme les [entrées historiques sans profil](docs/build.md#raw-composition-transport),
sans générateur/join dans le transport mixte. Les générations distinctes d'un même
modèle sont conservées. La [surface générale à ports/contexte C/Java](docs/build.md#captured-source-composition-binding)
est qualifiée dans ses cinq catégories ciblées, avec sampler par corps et
plusieurs états. Les [modèles hôtes C/Java](docs/build.md#host-movement-model-binding)
sont qualifiés dans les profils et les parcours mixtes. Leur [référence cubique et reciblage](docs/build.md#host-movement-capabilities-binding)
sont également qualifiés dans le lot Volume ciblé. Le
[regard conditionnel du suivi natif et Java](docs/build.md#guide-program-facing)
est qualifié avec les branches sans translation ou sans regard, les jonctions
protégées, les refus de pose et l'évitement planaire/spatial. Le grand DSL reste en cours.
Le [registre personnalisé Java](docs/kernel.md#java-steering-registry) compose
les préférences, recettes et programmes avec les crédits/scratch natifs.
Sa [rétention dans le suivi Java](docs/kernel.md#java-following-registry) est
qualifiée avec commandes/reçus, refus et remplacement. Le [raccord aux phases locales](docs/build.md#java-registered-steering-phases)
est qualifié dans son lot ; il ne ferme pas une obligation globale.
Les [ports multiples Volume natifs](docs/build.md#native-volume-ports) sont
qualifiés dans leur lot propre (52 contrôles ciblés par OS) ; les raccords communs
sont décrits ci-dessus.
Le [banc de recherche statique C/FFM](docs/build.md#legacy-static-query-retirement)
est retiré. La [capture des registres en contexte](docs/build.md#legacy-context-registry-retirement)
passe par JNI jusqu'aux commandes et reçus Ground, Volume et mixtes.
La [source/requête Java publique](docs/build.md#public-static-query)
expose les solveurs intégrés, callbacks et quotas dans son lot ciblé.
Le [registre/factories Java direct](docs/build.md#public-static-registry) est
qualifié avec états isolés, quotas et retirement. La [rétention dans les contextes
Java](docs/build.md#captured-java-search-registry) et les diagnostics par plan sont
qualifiés ; la [délégation Java](docs/build.md#java-search-delegation) compose
aussi les vrais solveurs C++ et ses parcours physiques personnalisés Ground,
Volume et mixte sont qualifiés dans leur lot. Les [clés commune/profil/requête
Java](docs/build.md#java-search-layers) sont qualifiées dans le résolveur natif,
avec origines, permissions, quotas et parcours délégués physiques.
Le [paquet C installé](docs/build.md#installed-search-binding) est exercé par
Rust pour les rappels de recherche, les crédits et la copie. La [façade
incrémentale directe](docs/build.md#public-incremental-query) passe par JNI.
Le [registre incrémental Java direct](docs/build.md#public-incremental-registry) est
qualifié, ainsi que sa [capture Java](docs/build.md#captured-java-incremental-registry)
jusqu’aux commandes/reçus et réparations physiques. Les choix par couche et leur
provenance Java sont qualifiés dans leur [lot](docs/build.md#java-repair-layers).
L'[audit P40c](docs/kernel.md#java-incremental-parity-audit) clôt le raccord
incrémental dans ce périmètre. Le grand DSL reste ouvert ; compteur **17/22**.
Le [lot C58](docs/build.md#smoothing-registry-c-abi-retirement) retire le
registre de lissage C et ses prêts après vérification de la façade Java,
des essais contraints et des consommateurs physiques sur le paquet JNI.
Le [partage des dispositions wire](docs/build.md#binding-shared-wire-layout)
retire la dépendance de compilation du paquet JNI à `transport/`. Les bancs
C privés conservent leurs entrées jusqu'au transfert de leurs preuves.
Le [lot C59](docs/build.md#integrated-smoothing-c-abi-retirement) retire les
sept entrées C de lissage intégré. Le [lot C60](docs/build.md#profile-section-request-c-abi-consolidation)
raccorde la résolution de sections et les choix de stratégies au paquet JNI.
Le [lot C61](docs/build.md#profile-inspection-c-abi-retirement) retire
l'inspection C des sections et de la provenance de réparation. Le
[lot C62](docs/build.md#profile-section-resolver-c-abi-retirement) retire la
résolution C des sections. Le [lot C63](docs/build.md#profile-catalogue-c-abi-retirement)
retire les deux entrées d'assemblage avancé et les prêts de modèles des
profils. Le [lot C64](docs/build.md#standalone-catalogue-c-abi-retirement)
retire neuf exports du catalogue et de l'inspection des mouvements du
profil. Le paquet JNI couvre la capture et la durée de vie. Le
[lot C65](docs/build.md#movement-request-c-abi-retirement) retire la
résolution C des demandes de mouvement et sa fabrique dédiée. Le
[lot C66](docs/build.md#profile-request-c-abi-retirement) retire le
résolveur C des demandes de profil. Le
[lot C67](docs/build.md#configured-profile-ground-c-abi-retirement)
retire la création configurée et l'ouverture Ground historiques. Le
[lot C68](docs/build.md#volume-mixed-profile-c-abi-retirement) retire les
ouvertures C des profils Volume et mixtes. Le paquet JNI couvre les
ports, les réparations et les refus de ressources avant rappel. Le
[lot C69](docs/build.md#repair-profile-c-abi-retirement) retire deux
entrées réservées aux bancs et garde un seul chemin d'assemblage. Le
[lot C70](docs/build.md#profile-assembly-shortcuts-retirement) retire
trois raccourcis de ce même assembleur et réconcilie les terminaux
publics Java vérifiés dans la matrice de couverture. Le
[lot C71](docs/build.md#steering-recipe-shortcuts-retirement) retire quatre
exports de recette et reprend les preuves du banc autonome sur le paquet
JNI. Le registre C/FFM garde ses preuves de rappels et de durée de vie.
Le [lot C72](docs/build.md#planar-controls-shortcuts-retirement) retire trois
raccourcis de commandes planaires et vérifie le résultat détaillé côté
C/FFM et les scénarios publics dans le paquet JNI sur Windows.
Le paquet C préliminaire couvre `SearchChangeSet`, la
[recherche statique](docs/build.md#installed-search-binding) et
[l'exécution déclarative](docs/build.md#installed-execution-binding) avec un
consommateur Rust externe sur Windows. Linux et les séquences restent
à traiter pour ce paquet.
Le [Volume sparse C](docs/build.md#installed-volume-binding) ajoute un
arbre natif détenu, des classifications hôtes et la lecture locale,
vérifiés depuis le même paquet installé sous Windows.
La [session Volume C](docs/build.md#installed-volume-session) relie le
graphe révisable à l'admission et aux reçus sans duplication d'autorité.
Le [catalogue et les profils déclaratifs C](docs/build.md#installed-session-movement-profiles)
partagent leurs choix entre sessions. Les trois réparateurs passent
depuis Rust. Les autres sections et sources, les modèles hôtes
opaques et le paquet Linux restent ouverts. Le [banc Ground C](docs/build.md#ground-session-shortcut-retirement)
exerce les mêmes réparations via les entrées communes.
La [session Ground installée](docs/build.md#installed-ground-session) passe
depuis Rust avec les mêmes contrats de demande, de rapport, d'admission et
d'exécution que Volume. Les bancs C historiques utilisent désormais la
[copie détaillée](docs/build.md#legacy-session-detailed-path). La
[régénération des déclarations](docs/build.md#rust-transitive-header-dependencies)
suit les inclusions du paquet distribué.
Le [réancrage du paquet C](docs/build.md#installed-session-departure) ajoute
le départ mobile, le changement atomique avec départ et la reprise sur
reçu d'arrêt. Les scénarios Rust couvrent les refus et l'arrivée après
reprise sous Windows. Les [preuves de reprise](docs/build.md#legacy-stop-reanchor-retirement)
et les [cas de départ canonique et de réparation combinée](docs/build.md#legacy-mobile-departure-retirement)
passent dans le paquet installé. Les trois entrées correspondantes sont
retirées du transport Java historique.
Les [statistiques et les ports de composition](docs/build.md#source-composition-inspection-retirement)
sont vérifiés via le JNI public. Le scénario de réparation utilise aussi
les trois registres injectés. Les projections C historiques correspondantes
sont retirées. La [session mixte installée](docs/build.md#installed-mixed-session)
qualifie la composition, les ports, les plafonds et le règlement du
transfert depuis Rust sous Windows. Linux reste ouvert pour ce paquet.
La [copie de trajet du paquet C](docs/build.md#installed-session-path-copy)
rapporte les révisions, l'effectif et le plafond temporaire requis. La
copie détaillée du transport Java historique est retirée après transfert
des cas au paquet C installé. Les deux formes JNI restent vérifiées.
Le [modèle hôte du paquet C](docs/build.md#installed-host-model) est
utilisé depuis Rust par un profil Volume jusqu'à l'arrivée. Le [lissage
cubique de session](docs/build.md#installed-session-smoothing) exécute
la proposition lissée et protège les transferts mixtes. Le [suivi
linéaire et le reciblage](docs/build.md#installed-session-retarget)
conservent l'autorité et l'échéance depuis le paquet installé.
Le [retrait du modèle hôte historique](docs/build.md#legacy-host-model-retirement)
enlève sa fabrique et les deux prêts de callbacks. Le [retrait du modèle
échantillonné autonome](docs/build.md#legacy-sampled-model-retirement) enlève
sa fabrique, son inspection et sa fermeture C après la vérification du
rapport, des quotas et de la séquence JNI. Les [séquences historiques
et la capture d'engagement](docs/build.md#legacy-declared-engagement-retirement)
sont retirées après qualification des refus dimensionnels, des quotas
et des captures de reçus. Le [guide et l'admission du suivi C historiques](docs/build.md#legacy-following-admission-retirement)
sont retirés après qualification de leurs équivalents JNI et du suivi
linéaire depuis le paquet C installé. Le [registre et les recettes de
steering historiques](docs/build.md#legacy-steering-registry-retirement)
sont retirés après les contrats JNI de registre, de recette physique
et de profil. Les sections du C historique gardent leurs paramètres
de steering. Les [valeurs géométriques et contrôles planaires](docs/build.md#legacy-geometry-values-retirement)
ont leurs tests JNI. Les formes C autonomes sont retirées et les
placements mixtes gardent leur décodeur. Linux reste à qualifier.
Les [requêtes incrémentales et lots C/FFM de test](docs/build.md#legacy-incremental-query-retirement)
sont retirés après qualification Windows des requêtes et registres JNI et
rejeu des consommateurs Rust du paquet C. Le [retrait des registres injectés](docs/build.md#legacy-context-registry-retirement)
qualifie ensuite les contextes et leurs parcours sur JNI.
Les [ouvertures de contexte, demandes d'agent et preuves d'arrêt C](docs/build.md#legacy-context-opening-retirement)
sont retirées après qualification des propriétaires JNI. Le paquet C installé
garde ses opérations de session et sa reprise exercée par Rust.
Le [dernier banc C/FFM](docs/build.md#legacy-c-ffm-retired) et la génération
jextract sont retirés. Les trois corpus Java/C++ passent sous Windows.
L'[annulation publique de session](docs/build.md#session-planning-cancellation-bindings)
est vérifiée depuis Java et Rust contre leurs paquets sous Windows.
Le [paquet C expose la phase engagée](docs/build.md#c-live-execution-engagement)
depuis les deux propriétaires d'exécution et le banc Rust vérifie le reçu
et les crédits de sondage.
Le [départ de session après arrêt confirmé](docs/build.md#c-session-confirmed-stop)
lit les faits du noyau et rejoint le but dans le banc Rust sous Windows.
Le [paquet C génère la lecture de commande et l'interruption](docs/build.md#generated-c-session-commands)
depuis `NavigationSession`. Le consommateur Rust réutilise les mêmes signatures.
La [commande de qualification des paquets](docs/build.md#binding-package-qualification)
passe sous Windows et peut être déclenchée sur le runner Linux.
Le [diagnostic de raffinement régional](docs/build.md#regional-refinement-lookup-work)
expose les crédits de résolution, en lecture directe et en réparation.
Le [raffinement régional avec profil partagé](docs/build.md#regional-profile-capture)
capture la configuration physique et conserve les limites de fenêtre.
Les [filtres de domaine régionaux](docs/build.md#regional-domain-policy)
s'appliquent aux fenêtres typées et à leurs transferts.
Le [registre physique régional](docs/build.md#regional-search-registry)
est sélectionnable pour les fenêtres directes et réparables. Le
[catalogue régional C++](docs/build.md#regional-catalogue-policy) contrôle les
ports, phases et transferts. Les [références JNI](docs/build.md#regional-catalogue-jni)
exercent le catalogue des régions et des ports en Ground et Volume. La
[reprise directe par catalogue](docs/build.md#regional-catalogue-stop-jni)
valide le raccord hors ancre et atteint le but d'origine après un arrêt
confirmé. La [reprise sur guide réparable](docs/build.md#regional-repair-stop-jni)
qualifie les fournisseurs déclarés, Ground et Volume sous le crédit cumulatif.
La qualification Linux et l'audit exhaustif des façades publiques restent ouverts.
La [façade publique du catalogue](docs/build.md#java-movement-catalogue)
est qualifiée avec sélection fluide et consommateurs physiques. La parité
globale reste à auditer. Le compteur global reste **17/22**.
L'audit a raccordé la [table de destination générique](docs/build.md#generic-destination-table)
et ses statistiques complètes ; ses alias ne retiennent pas le graphe. Les
champs physiques partagent le même protocole de lifetime. Les autres lignes de
parité restent à vérifier ; aucun point global n'est fermé par ce lot.
L’[audit géométrie/source](docs/kernel.md#geometry-source-parity) confirme le partage
dans les contextes. Le [raccord source physique C](docs/build.md#host-physical-source-transport)
et le profil explicite sans sélection sont qualifiés, ainsi que le
[protocole FFM et ses layouts](docs/build.md#host-physical-source-ffm).
Le [terminal public Java du profil source](docs/build.md#java-source-profile)
est qualifié jusqu'aux reçus statiques. La
[façade publique Java de source](docs/build.md#host-physical-source-java) raccorde
les callbacks physiques, leurs diagnostics et les parcours statiques/réparables.
Le [résultat planaire complet](docs/build.md#complete-planar-controls) expose
axes, repère et diagnostics natifs en C/Java, avec consommateur client qualifié
hors serveur. Les [rotations cardinales exactes](docs/build.md#exact-placement-rotations)
sont raccordées aux placements mixtes, sources composées et régions ; quaternions
et bornes conservés, opérations directes natives et refus vérifiés sur les deux OS.
Le [transport de ressources C](docs/build.md#geometry-resource-transport) construit,
lit et partage maintenant les valeurs natives entre contextes simples, sous quotas
et lifetimes vérifiés. Les [façades Java](docs/build.md#java-geometry-resources)
qualifient les lectures, queries et deux contextes simples par ressource, jusqu'aux
reçus physiques après fermeture de façade. Le [partage mixte C/Java](docs/build.md#shared-composition-geometry)
est ensuite qualifié avec quatre combinaisons construction/résident, mêmes ressources
consommées par des contextes simples/mixtes et placements orientés. L'[import
GroundMesh](docs/build.md#host-ground-topology-import) possède la topologie hôte
sans rasterisation, avec consommation physique simple/mixte statique/réparée
qualifiée. Le [transport C du Volume externe](docs/build.md#host-volume-transport)
qualifie queries, ownership et recherche ponctuelle sans SVO. Sa [façade provider
Java](docs/build.md#java-volume-provider) et ses consommateurs physiques simples/
mixtes sont qualifiés. Les [opérations géométriques natives](docs/build.md#native-geometry-values)
raccordent maintenant les valeurs Vec3/Aabb, repères Ground et helpers planaires
en Java, avec consommateurs physiques qualifiés ; la parité des autres familles reste ouverte.
L'[audit mouvements/préparation](docs/kernel.md#movement-binding-parity) relève
les écarts concrets de trajectoire, engagements, préparation directe et diagnostics.
La [sélection FFM simplifiée](docs/build.md#jextract-record-selection) conserve
les 882 sources générées des deux OS ; elle ne clôt pas ces écarts.
Aucun point U25 global n’est
fermé par ces raccords ; compteur **17/22**.

État du 12 novembre 2026. Référence : [cahier des charges](cahier_des_charges.md).
Les anciens compteurs 128/222 et 95 actions ne décrivent plus le périmètre.
Aucune ancienne anomalie n’est déclarée résolue par cette remise à zéro.

- [x] Retirer l’ancien moteur, les bindings et les automatismes obsolètes ;
  vérifier la préservation du steering utilisateur, des fixtures et du profilage.
  [Preuve ciblée](test/benchmarks/reports/refoundation-20261103/README.md) :
  cinq contrôles Windows/Linux, six tests bootstrap Linux et rendu SVG FlameGraph.
- [x] Valider l’organisation des produits Gradle et propriétaires C++ :
  [accord utilisateur et alternatives sourcées](docs/architecture.md).
  [Stratégies et backends séparés](docs/architecture.md#séparation-des-stratégies-et-de-leur-backend--d54) :
  `.cpp` concrets sous `algorithms/`, mécanismes communs sous `detail/`, registres
  et composition à la racine des familles, avec régressions ciblées qualifiées.
- [x] Qualifier le [socle Gradle/CMake](docs/build.md) : consommateur C++20 et
  package autonome sur deux OS, incrémentalité, refus sans perte et clean borné.
- [ ] Définir et qualifier les contrats d’exécution, de ressources et d’extensions
  de ces propriétaires ; l’organisation des dossiers ne les prouve pas.
  [Contrats approuvés](docs/navigation.md), [premières valeurs communes qualifiées](docs/kernel.md).
  Les [corps composés en translation](docs/kernel.md#compound-body-search) changent
  le chemin et l'admission dans le graphe d'essai. Le [balayage en
  rotation](docs/kernel.md#compound-body-rotation) y refuse un contact
  entre deux poses libres. L'hôte Studio partage désormais le
  [balayage par forme](docs/studio.md#studio-body-boxes) entre préparation
  et intégration. Les [parcours composés Studio](docs/studio.md#studio-compound-journeys)
  qualifient la forme de scène, le changement de route Ground et Volume,
  l'édition, les quotas et l'affichage Windows pour des boîtes à orientation fixe.
  Le [balayage en lacet T61](docs/studio.md#studio-yaw-box-sweep) qualifie
  une borne continue de translation et de rotation sur support et en
  volume. Le [raccord ForceHost](docs/studio.md#studio-yaw-execution)
  qualifie l'exécution d'une phase déclarée, les reçus et le retour au
  repos sous la même autorité, dans le modèle de forces Studio.
  Le [banc T62](docs/studio.md#studio-yaw-planned-journeys) passe par
  la recherche et exécute deux phases avec une jonction orientée,
  sur support et en volume. `SceneJourney` accepte le profil hôte
  orienté et préserve la pose lors d'une édition compatible.
  [Recherche A*/ressources partagées qualifiées sur graphes](docs/kernel.md#recherche-et-ressources-communes-t07).
  Les [premiers parcours Studio observés](docs/studio.md#volume-studio) sont
  qualifiés dans leurs modèles ; les contrats des familles restantes restent ouverts.
  Le [provider Volume sparse](docs/kernel.md#volume-provider) est qualifié pour
  construction/localisation/enveloppes, révisions et ressources ; son
  [voisinage et raccord à A*](docs/kernel.md#volume-search) sont qualifiés dans le
  graphe conservatif déclaré (fin de T11). Cela ne qualifie pas les mouvements de vol.
  La [première primitive de vol contrôlé](docs/kernel.md#flight-model) est qualifiée
  en préparation/validation, avec poussée configurable sous gravité. Le
  [service générique de mouvements Volume](docs/kernel.md#volume-movement) est
  qualifié en génération/recherche/validation du corps. La frontière déclarative
  des builders est [corrigée pour les mouvements à une portion](docs/kernel.md#declarative-movement) ;
  la [préparation multi-phase](docs/kernel.md#movement-phases) est qualifiée ;
  l'[autorité commune des phases](docs/kernel.md#sequence-authority) est qualifiée
  avec jonctions non stationnaires et interruptions sur l'hôte supporté de test.
  Le [premier builder commun](docs/kernel.md#navigation-composition) relie désormais
  ces services à une autorité native Ground/Volume. L'[arrêt aérien et le maintien
  natifs](docs/studio.md#free-control-native) sont qualifiés dans l'hôte physique
  de développement ; le [raccord du vol à Studio](docs/studio.md#volume-studio)
  clôt ensuite T12 dans le périmètre des deux parcours initiaux.
  Le backend privé de génération Ground et son propriétaire mémoire sont
  [validés dans leur périmètre](docs/kernel.md#ground-backend) ;
  la [façade publique Ground et son adaptation à A*](docs/kernel.md#ground-public-t08)
  sont qualifiées sur trois corpus et leurs éditions, dans leur périmètre topologique.
  T08 est terminé dans ce périmètre : [grands contours, refus et réallocations](docs/kernel.md#fermeture-des-contours-et-fin-de-t08) qualifiés.
  [Modèles hôtes marche/saut/dash](docs/kernel.md#movement-models)
  qualifiés en préparation/validation ; [opportunités Ground et recherche mixte](docs/kernel.md#ground-movement-search)
  qualifiées pour le modèle discret décrit. Le [protocole d'exécution observée](docs/kernel.md#observed-execution)
  est qualifié dans la tranche native ; ce lot ne clôt pas tous les contrats du produit.
- [x] Qualifier la première tranche native Ground marche/saut/dash : génération,
  recherche partagée, corps validé, commandes physiques et arrivée observée,
  perturbations/interruption et ressources. [Fin de T09](docs/kernel.md#observed-execution) :
  dix-huit variantes, seize CTests par OS, quinze catégories ASan/UBSan,
  consommateurs installés et profil réel. Physique de test limitée, pas Minecraft/Studio.
- [x] Qualifier le parcours Ground de Studio : scène 3D, corps observé,
  aller/retour/interruption, édition admise après arrêt et nouvelle demande,
  refus/révisions/quotas et profil conservé. [Fin de T10](docs/studio.md#scene-edits),
  dans l'hôte coplanaire ; pas de qualification Volume/vol, Minecraft ou multi-agent.
- [x] Qualifier la première tranche native Volume : détour 3D sous gravité,
  commandes et observations, interruption sans support, maintien après arrivée/
  arrêt, révisions et quotas. [Composition commune](docs/kernel.md#navigation-composition)
  et [hôte physique qualifié](docs/studio.md#free-control-native), avec leurs limites
  de force/gravité/corps explicites. La [scène Volume visible](docs/studio.md#volume-studio)
  a sa qualification séparée ; pas de physique Minecraft ou de multi-agent qualifié.
- [x] Qualifier le parcours Volume de Studio : provider substituable, détour 3D,
  aller/retour, interruption/maintien réels, éditions, cadres translatés et ressources.
  [Fin de T12](docs/studio.md#volume-studio), mêmes propriétaires et services que
  Ground. Fenêtre Windows/D3D11 et modèle CPU Windows/Linux, avec limites physiques
  et de repères déclarées ; ni navigation multi-domaine ni naturalité qualifiée.
- [ ] Choisir ensemble le contrat et la génération des bindings, leurs coûts,
  durées de vie, callbacks et garanties de parité.
  La [première preuve générée depuis un owner C++](docs/build.md#generated-owner-probe)
  passe ses catégories ciblées ; la [preuve valeurs/callbacks empruntés](docs/build.md#generated-callback-probe)
  passe aussi avec ses régressions directes. Propriétaires partagés, close
  d'autorité et DSL restent à qualifier avant adoption ; ce point reste ouvert.
  U25 ajoute le DSL robotique fluide C++ et sa façade Java. Les
  profils, demandes et sessions partagent le même contrat natif.
  La [capture partagée des snapshots C++](docs/build.md#shared-navigation-configuration)
  est qualifiée avec ses consommateurs ; la [capture des entrées non résolues](docs/build.md#captured-navigation-input)
  est maintenant native et bornée sur ses nouveaux blocs. Le vocabulaire fluent,
  sa parité Java et les limites de mémoire/travail de publication restent ouverts.
  [Routing/smoothing natifs](docs/build.md#native-profile-subchains) disposent
  maintenant de sous-chaînes bornées sur le profil ; leur [transport C/FFM](docs/build.md#native-profile-composition-transport)
  est disponible, avec la [façade Java ciblée](docs/build.md#java-profile-subchains)
  et ses acquisitions natives détenues. Le grand DSL reste ouvert.
  La [requête native agent/profil/monde/but](docs/build.md#native-agent-request)
  ouvre maintenant les plans et sessions existants. Le [contexte capturé C++](docs/build.md#native-navigation-context)
  permet leurs terminaux autonomes. Les [extrémités typées](docs/build.md#agent-endpoint-domains)
  choisissent leurs domaines par demande en C++ et Java sous la même capture.
  Le [routage par profil](docs/build.md#profile-routing-domains) prépare les
  domaines autorisés et conserve les IDs actifs pendant la réparation.
  Son [transport C](docs/build.md#native-context-transport)
  partage le setup Ground/Volume et possède les requêtes ; la [façade Java](docs/build.md#java-native-context-chain)
  raccorde ces mêmes owners et leurs durées de vie. Les
  [mondes orientés de requête C/Java](docs/build.md#java-oriented-context-worlds)
  ajoutent les services de pose/suivi et les bornes des deux rôles, sans moteur
  Java parallèle. La [composition générale capturée des sources C/Java](docs/build.md#captured-source-composition-binding)
  est qualifiée dans ses cinq catégories ciblées. Les [modèles hôtes C/Java](docs/build.md#host-movement-model-binding)
  rejoignent le catalogue natif avec leur prédiction, leur sampling et leurs
  enveloppes. Leurs [capacités avancées](docs/build.md#host-movement-capabilities-binding)
  sont exposées. Le [parcours fluide mixte](docs/build.md#mixed-fluent-chain)
  relie la composition du profil à l’arrivée ou à l’arrêt observé sur C++ et Java.
  Le [suivi conditionnel natif](docs/build.md#conditional-guide-following)
  sélectionne la translation sous la même autorité. Le
  [transport C/Java](docs/build.md#conditional-guide-following-binding)
  exerce ce choix depuis le profil, la demande et le trajet mixte.
  Les [observations hôte de translation](docs/build.md#guide-program-host-observations)
  alimentent la recette sélectionnée dans le suivi C++. Le
  [transport C/Java](docs/build.md#guide-program-host-binding) conserve la
  source jusqu’au remplacement du suivi ou à la fermeture.
  Les [recettes de regard du programme](docs/build.md#guide-program-facing)
  rejoignent la même autorité et la validation physique en C++ et Java.
  Le [tableau de couverture réconcilié](docs/build.md#binding-contract-coverage)
  et l'[usage des chaînes natives](docs/kernel.md#native-dsl-usage) décrivent
  les entrées actuelles. Le [registre statique et sa délégation Java](docs/build.md#java-search-delegation)
  sont qualifiés dans leurs lots, ainsi que les [clés par couche](docs/build.md#java-search-layers).
  Le [retrait du service incrémental C autonome](docs/build.md#legacy-incremental-query-retirement)
  s'appuie sur les requêtes et factories JNI ainsi que les lots et sessions du
  paquet C installé. La [capture JNI des registres](docs/build.md#legacy-context-registry-retirement)
  qualifie commandes, reçus et réparations sous autorité engagée.
  Le [socle natif par couche](docs/build.md#native-repair-layers) est qualifié.
  La [génération et façade Java
  incrémentale](docs/kernel.md#java-incremental-parity-audit) sont qualifiées.
  Le [catalogue Java autonome](docs/build.md#java-movement-catalogue) est
  qualifié. Les [sous-chaînes de profil](docs/build.md#profile-subchains-parity-jni90)
  couvrent aussi la réparation commune sous le plafond existant. Les
  [ouvertures de profils publiés](docs/build.md#published-profile-openings-jni91)
  qualifient Ground, Volume et mixte sous Windows. Les [fenêtres JNI92](docs/build.md#regional-public-windows-jni92)
  rejouent les plafonds et rappels déclaratifs et géométriques sur la façade
  publique. Le [raffinement JNI93](docs/build.md#regional-live-guide-jni93)
  y transfère aussi le parcours complet sur guide vivant. Le
  [guide unique JNI94](docs/build.md#regional-route-owner-jni94) remplace la
  copie de banc. Le [plafond du monde](docs/build.md#regional-world-aggregate-limit)
  couvre des fenêtres et plans concurrents sur le paquet Windows. La
  [source hôte JNI95](docs/build.md#regional-host-movement-source-jni95)
  passe via le guide public. Les [transferts de 4 et 12 fenêtres](docs/build.md#regional-host-source-rolling)
  terminent sous la même autorité avec un pic stable dans la fixture.
  [JNI96](docs/build.md#regional-local-raw-retirement-jni96) retire
  l'ouverture brute après transfert de ses preuves. La
  [reprise hôte JNI97](docs/build.md#regional-host-source-restart-jni97)
  rejoint le but initial en direct et en mode réparable. La
  [source profilée JNI98](docs/build.md#regional-profiled-source-jni98)
  vérifie le modèle exact et les limites résolues dans les deux modes.
  La [reprise profilée sur port référencé](docs/build.md#regional-profiled-source-port-restart)
  préserve les révisions, le budget et l'autorité en direct et en mode
  réparable. La [lecture paginée publique](docs/build.md#regional-route-public-pages)
  réutilise le cache et les quotas du guide. La
  [fabrique de monde régional hôte](docs/build.md#regional-live-world-public)
  conserve le propriétaire et le plafond entre deux révisions. Le
  [registre du guide](docs/build.md#regional-guide-registry-jni99)
  garde sa sélection lors d'une reprise et conserve le crédit initial.
  La [réparation JNI100](docs/build.md#regional-repair-raw-retirement-jni100)
  conserve ses plafonds et ses preuves après le retrait de l'ouverture
  brute du banc. La [résidence agrégée publique](docs/build.md#regional-world-public-resident)
  suit les plans sous le plafond du monde. L'[inspection JNI101](docs/build.md#regional-direct-selected-lookup-jni101)
  vérifie les ports d'un guide direct contre le profil. Le
  [transfert coordonné JNI102](docs/build.md#java-coordinated-regional-transfer-jni102)
  conserve les deux permis sous l'autorité Java. La
  [preuve conjointe JNI103](docs/build.md#java-joint-regional-peer-jni103)
  qualifie le passage Volume avec un pair en maintien. Le
  [freinage conjoint](docs/build.md#java-regional-pair-brake-jni103)
  qualifie la révocation jusqu'aux deux reçus. L'[inventaire régional](docs/build.md#regional-jni-parity-audit)
  couvre les propriétaires et la [révision JNI104](docs/build.md#regional-repair-refresh-jni104)
  expose l'adoption du guide réparable avant la reprise. La
  [révision JNI105](docs/build.md#regional-host-source-domain-jni105)
  qualifie la déclaration Ground ou Volume des sources hôtes. La
  qualification Linux du paquet actuel reste ouverte.
  Le [calendrier JNI106](docs/build.md#coordination-schedule-search-registry-jni106)
  utilise le registre sélectionné sous Windows jusqu'au rejeu
  observé, avec fermeture du registre après sélection du chemin.
  Le [contrôle JNI107](docs/build.md#jni-permit-match-107) vérifie
  la commande et l'observation sous le permis déjà engagé, jusqu'au
  règlement de la protection.
  L'[inspection JNI108](docs/build.md#java-public-population-inspection-jni108)
  expose les réglages préparés et les compteurs de l'index, avec
  alias indépendant sous plafond et sans renouvellement du crédit.
  Le [rejeu JNI109](docs/build.md#jni-replay-open-progress-109)
  expose la progression calculée à l'ouverture sous le crédit
  initial, avec validation Windows jusqu'aux reçus.
  La [projection C/Rust](docs/build.md#coordination-replay-open-progress-rust)
  vérifie la même progression et le même règlement sur le banc
  Windows, avec la largeur et la mutabilité contrôlées à la génération.
  La [lecture JNI110](docs/build.md#java-resolved-movement-lookup-jni110)
  expose par clé le mouvement effectif après surcharge côté planification
  ou réparation, et vérifie son accord avec l'exécution.
  La [lecture par indice JNI111](docs/build.md#java-resolved-movement-origins-jni111)
  expose les origines de définition, d'objectif et de génération
  et retire l'ancien terminal d'inspection interne.
  La [capture JNI112](docs/build.md#java-resolved-model-capture-jni112)
  expose le modèle effectif, avec son propre handle borné et une preuve
  d'utilisation physique après fermeture du profil et du modèle hôte initial.
  La [résolution commune](docs/build.md#resolved-movement-reference-jni112)
  vérifie aussi la révision avant la prise de référence par le steering
  et le connecteur d'arrêt, avec les plafonds de leurs appels.
  La [copie des ports JNI113/C](docs/build.md#session-composition-port-copy-jni113)
  qualifie la capacité et la révision de composition depuis les paquets
  Windows, la copie directe Java et le refus de recouvrement côté C.
  La [copie de trajet C](docs/build.md#installed-session-path-copy)
  partage le même refus avant écriture et avant débit. Les copies de
  session sont inscrites au périmètre de qualification des paquets.
  Les [cinq témoins Java](docs/build.md#installed-dsl-parity-witnesses)
  passent sur le paquet Windows et sont sélectionnés par la commande
  de qualification commune sur les deux plateformes.
  Les [fenêtres régionales hôtes](docs/build.md#installed-regional-host-window-witnesses)
  vérifient aussi le domaine du profil capturé et le retrait du premier
  chargement lorsque la seconde région est refusée.
  Le [raccord JNI114](docs/build.md#regional-acquisition-failure-order-jni114)
  conserve `WORK_LIMIT` et `MEMORY_LIMIT` face à un retour hôte invalide,
  et garde les véritables exceptions hôtes dans le rapport.
  Les [fournisseurs Ground et Volume](docs/build.md#geometry-provider-resource-order-jni114)
  vérifient aussi cet ordre, avec leurs cas de ressources dans la
  qualification commune des paquets.
  Les [rappels MovementSource](docs/build.md#movement-source-resource-order-jni114)
  partagent l'admission du résultat dans le propriétaire natif, avec
  une preuve installée pour le travail, le scratch et les causes hôtes.
  La [préparation et le steering](docs/build.md#preparation-steering-resource-order-jni114)
  vérifient le même ordre dans leurs propriétaires, avec leurs cas de
  ressources sélectionnés par la qualification commune des paquets.
  Le [lissage, le suivi et l'échantillonnage Ground](docs/build.md#guidance-resource-order-jni114)
  exercent ce contrôle jusque dans le rapport de lissage, la proposition
  de commande et le sink Ground.
  Le [modèle et le monde de mouvement](docs/build.md#physical-callback-resource-order-jni114)
  partagent l'admission des résultats avant décodage, avec conservation
  des refus de préparation et d'observation et des causes hôtes réelles.
  Les [acquisitions de steering et de contingence](docs/build.md#steering-contingency-resource-order-jni114)
  préservent les refus de recette, de travail et de scratch jusqu'au
  rapport de préférence ou de préparation.
  Le [lissage direct et les créneaux](docs/build.md#direct-smoothing-schedule-refusal-jni114)
  vérifient la révision du guide et l'absence de sélection après refus.
  Les [sources et fabriques de recherche](docs/build.md#search-callback-resource-order-jni114)
  préservent le diagnostic et le retrait des états après refus de quota.
  Le [registre de steering possédé côté C](docs/build.md#c-steering-registry)
  accepte désormais les calculs et validations hôtes et les utilise dans
  un suivi Ground admis. Les callbacks gardent les crédits/scratch natifs.
  Sa [façade Java](docs/build.md#java-steering-registry), son suivi et ses
  [phases locales C/Java](docs/build.md#java-registered-steering-phases) sont
  qualifiés dans leurs lots. Les [recherches](docs/kernel.md#java-incremental-parity-audit)
  et le [smoothing C/Java](docs/kernel.md#java-smoothing-registry) disposent de leurs
  registres ; la parité globale des bindings reste ouverte.
  Le [catalogue partagé Java](docs/build.md#java-movement-catalogue) expose
  versions/snapshots, sélection fluide, surcharges et détention native dans les
  profils. Ses parcours physiques et les anciennes listes sont qualifiés dans
  leur lot, sans annoncer toute la parité publique C++.
  Le [suivi fluent natif](docs/build.md#native-profile-following-chain)
  possède ses clés/poids/axes et le cap existant de raccord de guide. La
  [politique native de reprise](docs/build.md#native-recovery-policy) distingue
  les seuils de raccord des tolérances physiques et conserve l'arrêt observé
  avant reprise. Le [raccord du suffixe engagé](docs/build.md#engaged-phase-retarget)
  conserve l'autorité, l'endpoint et l'échéance pour les modèles admissibles.
  Le [redémarrage explicite C++](docs/build.md#explicit-navigation-restart) ouvre
  une nouvelle requête après arrêt confirmé, avec nouveau contexte si remesh
  sans mapping, connector validé et admission distincte. Les capacités
  protégées/poses et la parité de ces nouvelles chaînes restent ouvertes.
  Le [steering fluent natif](docs/build.md#native-profile-steering-subchain) complète
  ses trois blocs dans le même propriétaire ; leur [façade C/Java](docs/build.md#fluent-profile-sections-binding)
  est qualifiée. Le [programme natif possédé de gardes/recettes](docs/build.md#owned-steering-program)
  est qualifié dans son périmètre ; le [choix typé natif du profil](docs/kernel.md#profile-steering-program)
  impose maintenant recette ou programme à l'ouverture/continuation. Son
  [transport C complet](docs/build.md#steering-program-phase-transport) est qualifié,
  puis son [owner/préférence Java](docs/build.md#java-steering-program-owner).
  Les [couches et chaînes de profil Java](docs/build.md#java-profile-steering-choice)
  conservent maintenant ce choix entier. Les [phases physiques Java du programme](docs/build.md#java-steering-program-phases)
  sont qualifiées en direct/paquet Windows/Linux ; le grand chaînage natif
  agent/monde/but et sa parité restent ouverts, sans fermeture de cette obligation globale.
  L'[acquisition native de la seule branche choisie](docs/kernel.md#steering-observation-acquisition)
  prépare ce transport, sans deuxième sélection ni observations inactives imposées.
  La [complétion des sections capturées](docs/build.md#captured-profile-completion)
  conserve leurs douze blocs et origines dans le même propriétaire natif. Suivre
  explicitement la couverture des réglages, quotas, callbacks, diagnostics
  et opérations d'exécution, y compris via les entrées Java directes.
  L'[audit T168](docs/build.md#binding-contract-coverage) distingue les chemins
  et écarts réels. Le [raccord recherche/chemin](docs/build.md#java-request-configuration)
  qualifie les snapshots natifs sous permissions sur Windows/Linux x64 ;
  les autres blocs et le chaînage général restent ouverts.
  Le [raccord T169](docs/build.md#java-movement-request) expose aussi sélection,
  objectifs et génération restrictive en Java, sous permissions, avec plans
  trois domaines et réparations qualifiés sur Windows/Linux x64. Les autres
  écarts de l'audit restent ouverts.
  Le [rangement Java T172](docs/architecture.md#java-family-packages) devient
  prioritaire à la demande utilisateur : mécanismes runtime/transport communs
  et contrôles directionnels sont [extraits et qualifiés](docs/build.md#java-binding-runtime-packages).
  Les [valeurs communes P14](docs/build.md#java-shared-value-packages) ne sont
  plus imbriquées dans Ground ; imports, adaptateurs et parité Java/C sont
  qualifiés Windows/Linux. Le [smoothing P15](docs/build.md#java-smoothing-family)
  sépare aussi contrat, borrow et codec ; phases/contacts sont communs aux
  domaines, avec régressions ciblées sur les deux OS. La [composition steering
  P16](docs/build.md#java-steering-family) sépare contrat/owner de recette,
  gardes et codec ; neuf tâches ciblées passent par OS. Les [cibles/modes et
  snapshots P17](docs/build.md#java-steering-modes) sont aussi rangés, avec
  observation physique commune, dix tâches ciblées par OS et consommateurs
  hors serveur qualifiés. Le [propriétaire commun P18](docs/build.md#java-plan-execution-owners)
  sépare aussi contrats plan/exécution, implémentations natives, borrows et
  following, avec 21 tâches ciblées par OS. Les [déclarations communes
  P19](docs/build.md#java-movement-declarations) rejoignent movement et leur
  codec partagé ; douze tâches ciblées par OS et consommateurs hors serveur
  passent. Les [façades physiques P20](docs/build.md#java-physical-motion-contracts)
  séparent phase/trajectoire, following orienté et options de leurs owners/codecs ;
  seize tâches ciblées passent par OS. La [coordination P21](docs/build.md#java-coordination-proof-contracts)
  sépare les preuves de groupe et la protection des permis ; populations et
  preuves communes sont possédées par l'évitement, huit tâches ciblées par OS
  et adaptateurs hors serveur passent. Les [demandes P22](docs/build.md#java-request-family-packages)
  sont sous navigation/configuration avec codecs internes ; les choix de
  recherche communs sont indépendants de Ground/Session. Quatorze tâches par
  OS et adaptateurs hors serveur passent. Le [profil P23](docs/build.md#java-profile-owner-contract)
  sépare contrat/builder, owner natif et terminaux de domaine typés, avec pin
  de préparation/callback et vingt tâches ciblées par OS. Les déclarations et
  [codecs de préparation P24](docs/build.md#java-preparation-family) sont communs :
  profils/Volume ne dépendent plus de la requête de séquence Ground.
  La [validation physique P25](docs/build.md#java-host-validation-contracts)
  est un contrat commun ; hosts et adaptateurs Ground/Volume ont leur famille.
  Les [entrées P26](docs/build.md#java-provider-inputs) rangent requêtes/codecs
  des trois domaines et préparation/recherche hôte commune ; forwards retirés.
  Les [sessions P27](docs/build.md#java-session-ownership) séparent contrats,
  résultats communs et propriétaires natifs, sans façade/autorité supplémentaire.
  Les [providers P28](docs/build.md#java-provider-ownership) sont des contrats
  de famille ; ouvertures Mixed séparées du transport et pin du profil Ground
  spécialisé corrigé avant C. Les [régions/champ P29](docs/build.md#java-regional-field-ownership)
  terminent le rangement des dernières familles racine : six tâches ciblées
  par OS, directes/paquet, avec propriété et réparation conservées. La
  composition durable et le chaînage restent ouverts ; aucun point global
  n'est fermé par ces lots.
  Les [recettes de steering T172](docs/build.md#steering-recipe-execution-binding)
  sont possédées en C++/Java et consommées physiquement en Ground/Volume, avec
  profils résolus, continuation sous grant restant et fermeture des sources
  avant effet. Cinq catégories direct/paquet Windows/Linux sont qualifiées.
  Le [choix détenu par la configuration C++ P30](docs/build.md#native-profile-steering-recipe)
  est désormais qualifié : héritage/permissions/partage, préférences et phases
  physiques sol/volume/continuation, cinq nouvelles catégories et régressions
  ciblées Windows/Linux, contrôle mémoire Linux. Le [raccord C/Java P30](docs/build.md#profile-steering-recipe-binding)
  expose maintenant ce choix par profil et demande, avec pin de l'owner,
  origines, ABI 5, fermeture avant effets et conditions sol/volume.
  Vingt-trois contrôles C et quatorze tâches JVM ciblés par OS passent.
  Le [profil possédé C++ P31a](docs/build.md#native-profile-composition)
  compose désormais les snapshots statique/réparation ; la création initiale
  C/Java délègue à ce builder. Neuf tests natifs, vingt contrôles C et sept
  tâches JVM ciblés par OS passent. Les [demandes couplées P31b](docs/build.md#native-profile-requests)
  sont désormais résolues par ce propriétaire C++, avec plafonds combinés,
  snapshots et inspections partagés : onze tests natifs, vingt-trois contrôles
  C et treize tâches JVM ciblés par OS. Le grand chaînage possédé reste à
  compléter en C++ :
  couches communes/profils complètes, sélection conditionnelle durable et
  chaîne robotique générale restent ouvertes.
  Le [raccord Java T170](docs/build.md#java-request-sections) expose les autres
  sections, avec effets des surcharges dans les trois domaines et paquets
  Windows/Linux qualifiés. Le [raccord local T170](docs/build.md#profile-local-steering-java)
  applique aussi le steeringAvoidance résolu au modèle sélectionné, jusqu'à
  l'arrivée Ground/Volume et la continuation observée : cinq catégories C/Java
  par OS, paquets compris. T170 est conclue ; les autres écarts du binding
  et le DSL général restent ouverts.
  La qualification de chaque chaîne passe par un hôte de test générique
  en C++ et via le binding Java, puis par les adaptateurs de jeu concernés.
  La [première demande Ground T139](docs/build.md#java-robotics-dsl-control)
  ouvre le plan natif, expose son annulation et conserve le contrôle de
  l'exécution. Le profil natif résolu se réutilise entre demandes Ground.
  T139 est qualifiée sur le parcours Ground. Le corpus compare les phases,
  les refus, les callbacks, le lissage, le suivi linéaire et les reçus
  d'exécution. Le raccord des autres domaines, les opérateurs et les
  conditions restent ouverts.
  [T140](docs/build.md#shared-native-navigation-profile) raccorde Volume
  et Ground au même profil résolu dans le transport et les bindings.
  La parité C++/Java Volume est qualifiée jusqu'au reçu d'arrivée.
  [T141](docs/build.md#mixed-navigation-profile) ouvre aussi les demandes
  mixtes depuis le profil résolu. Les traces C++ et Java concordent
  jusqu'à l'arrivée dans trois repères, et les liaisons restent fixes au
  lissage du profil résolu. [T142](docs/build.md#incremental-navigation-profile)
  raccorde les sessions Ground et Volume au profil commun. Six traces C++
  et Java concordent, de la fermeture à l'arrivée après réouverture.
  Le [service de pose du monde](docs/kernel.md#world-pose-program)
  permet de partager les modèles du catalogue pour T143. Le suivi
  orienté et l'évitement s'ouvrent depuis le [profil commun statique](docs/build.md#resolved-oriented-following)
  pour Ground et Volume. Les [sessions Ground et Volume](docs/build.md#resolved-oriented-session)
  séparent la pose de planning de la pose du monde courant lors des réparations.
  Les [plans mixtes orientés](docs/build.md#resolved-oriented-mixed) réutilisent
  un binding dans le repère du trajet. La [parité orientée Ground](docs/build.md#oriented-following-parity)
  compare la pose et la vitesse de commande, l'avancement observé et
  la libération après perte de la preuve.
  La [sélection conditionnelle T144](docs/build.md#conditional-steering-preference)
  choisit une préférence dans le noyau pour C++ et Java. La [préparation
  physique d'une phase](docs/build.md#conditional-steering-phase) applique
  le choix avec les preuves et le propriétaire existants.
  [T145](docs/build.md#java-local-steering-continuation) enchaîne une
  phase locale Ground ou Volume en C et Java sous l'autorité et le
  budget d'ouverture. [T147](docs/build.md#composable-steering-guards)
  combine les prédicats de support et de vitesse avec `all`, `any`
  et `not` pour la préférence, l'ouverture et la continuation.
  [T151](docs/build.md#spring-steering-binding) ajoute les réglages
  du ressort aux évaluations, compositions et phases locales C/Java.
  Les continuations réutilisent les valeurs retenues à l'ouverture.
  Le [join natif révisable T146](docs/kernel.md#mixed-revisable-source)
  répare une liaison Ground–Volume avec le propriétaire existant.
  La [session mixte C et Java](docs/build.md#java-mixed-revisable-profile)
  ouvre le profil résolu, renvoie les deux transferts et répare leur
  validation sous les mêmes contrats de snapshot et de reçus.
  Le [banc T22a](docs/build.md#java-binding-probe) compare les trois transports
  sur Windows/Linux x64. La [préparation Ground T22b/P02](docs/build.md#java-ground-preparation)
  et l'[exécution T22b/P03](docs/build.md#java-ground-execution) passent depuis
  le JAR Java 25 sur les deux plateformes. La [préparation Volume T66](docs/build.md#java-volume-preparation)
  couvre le trajet direct et le détour avec parité C/Java, quotas et durée
  de vie des callbacks. L'[exécution Volume T67](docs/build.md#java-volume-execution)
  vérifie les jonctions, l'arrivée, le freinage et les reçus incertains en C
  et Java. Le [paquet local T68](docs/build.md#java-local-package) assemble
  le JAR et sa bibliothèque sur Windows/Linux x64 et les qualifie hors
  de l'arbre de compilation. La [session Ground T69](docs/build.md#c-ground-incremental-planning)
  couvre en C la réparation et l'autorité observée sur les deux plateformes.
  Le [binding de session Ground T70](docs/build.md#java-ground-session)
  couvre la même réparation en Java, y compris le remplacement des arènes
  et les reçus. La [session Volume T71](docs/build.md#volume-revisable-session)
  partage ce propriétaire en C et Java et vérifie le blocage, la réouverture
  et le reçu en attente. [T72](docs/build.md#binding-incremental-strategies)
  qualifie LPA*, D* Lite et D* dans les deux bindings et le départ canonique
  mobile. [T73](docs/build.md#binding-observed-stop-resumption) expose
  l'action incidente et la reprise depuis un arrêt observé, avec ou sans
  connecteur. [T74](docs/build.md#binding-atomic-repair-departure) expose
  l'adoption conjointe du graphe réparé et du départ canonique. Le
  [guide mixte T90](docs/build.md#mixed-navigation-binding) prépare et
  exécute les deux ports et la traversée Volume sous une autorité en C
  et Java. [T91](docs/build.md#group-start-binding) qualifie la preuve de
  départ d'un groupe synchrone et le règlement de ses reçus individuels.
  [T92](docs/build.md#group-stop-binding) qualifie le freinage et le
  maintien groupés depuis une frontière réglée en C et Java.
  [T108](docs/build.md#java-external-avoidance) vérifie les trajectoires
  face aux voisins indépendants en C et Java et raccorde la preuve au
  pilote Paper. [T109](docs/build.md#java-plan-smoothing) raccorde
  les passes de lissage natives aux plans statiques Ground et Volume
  en C et Java. [T110](docs/build.md#java-session-smoothing) qualifie
  le lissage après réparation et nouveau départ, avec permission
  liée à l'épisode et reçu de l'ancienne autorité préservé.
  [T111](docs/build.md#java-mixed-smoothing) raccorde le lissage
  mixte en conservant les transferts et leurs frontières.
  [T112](docs/build.md#java-host-smoothing) raccorde une passe hôte
  seule ou composée, avec emprunt et essais bornés.
  [T113](docs/build.md#java-regional-route) raccorde le guide, le raffinement
  borné d'un pas et son reçu observé. [T114](docs/build.md#java-regional-continuation)
  enchaîne deux transferts sous la même autorité dans l'ABI 3.
  [T115](docs/build.md#java-regional-geometry) charge le détail des providers
  Ground et Volume dans ces fenêtres jusqu'à l'arrivée observée.
  [T116](docs/build.md#java-regional-renewal) raccorde le renouvellement du permis
  Ground et Volume après un écart, et vérifie le reçu d'arrêt en cas de refus.
  [T117](docs/build.md#java-regional-restart) qualifie le départ régional depuis
  un arrêt observé et conserve le but initial après l'édition du monde.
  [T118](docs/build.md#java-regional-repair) qualifie l'exclusion d'un port après
  preuve physique et le passage par un port parallèle sous la même autorité.
  [T119](docs/build.md#java-steering-preferences) raccorde les termes de
  steering pondérés et la composition distance, tangente et cap.
  [T120](docs/build.md#java-steering-extended) raccorde les autres variantes
  de composition de préférences avec les mêmes contrôles natifs.
  [T121](docs/build.md#java-steering-targets) expose les huit résolveurs de
  cibles avec observations possédées, fenêtres et tirages sous quotas.
  [T122](docs/build.md#java-steering-phase) qualifie la préparation physique
  et le reçu d'une phase locale orientée Ground et Volume.
  [T123](docs/build.md#java-path-following) qualifie le suivi linéaire et
  le raccord local après écart, avec arrêt observé si le raccord échoue.
  [T124](docs/build.md#java-oriented-following) qualifie le cap indépendant
  Ground, la prévision Volume et le balayage de la pose jusqu'au reçu observé.
  [T125](docs/build.md#java-shared-avoidance) qualifie le voisinage indépendant
  partagé entre deux autorités et les arrêts sur preuve périmée ou insuffisante.
  [T126](docs/build.md#java-phase-permit) qualifie l'emprunt des engagements
  confirmés et l'écho distinct du permis de phase dans les reçus.
  [T127](docs/build.md#java-permit-protection) qualifie la protection hôte,
  la révocation et la libération sur avance terminale ou freinage vérifié.
  [T128](docs/build.md#java-session-group-proof) qualifie les preuves de départ
  et de freinage pour un groupe mixte Plan Ground et Session Volume, avec
  refus sur révision du monde physique et règlement par chaque autorité.
  [T129](docs/build.md#java-shared-group-population) partage l'index immuable
  entre tentatives de départ ou de freinage en C et Java, avec parité physique
  et mesure des crédits, du résident et des octets temporaires.
  [T130](docs/build.md#minecraft-shared-trace-population) partage aussi un index
  par pas pour les deux preuves de trace sur Paper, avec refus d'époque
  divergente et arrivées observées sous les deux autorités.
  La parité des autres capacités du kernel reste à qualifier.
- [x] Réaliser et qualifier configuration commune/profils/requêtes et mouvements
  hôtes selon l'ordre approuvé dans [D05](docs/navigation.md) ; préciser les champs
  surchargeables, la fusion et l'application des changements.
  [Résolution des sections de navigation qualifiée](docs/kernel.md#navigation-composition) :
  remplacement typé, autorisations, provenance et instantanés immuables. Catalogue
  commun des déclarations/capacités : sélection explicite et principes de
  surcharge/version/quotas approuvés dans T13. Le [catalogue immuable](docs/kernel.md#movement-catalogue)
  et la [résolution native des profils/requêtes](docs/kernel.md#movement-profile-resolution)
  sont qualifiés. [Studio migré et ancien registre retiré](docs/studio.md#movement-profiles) :
  fin de T13, dans les services Ground/Volume existants. Les futures familles
  conservent leurs propres contrats ; ce catalogue n'est pas un property bag.
- [x] Remplacer les factories publiques walk/jump/dash/flight par les builders
  et déclarations hôtes, interprétés/composés par des primitives génériques.
  Corriger les démonstrations pour consommer cette API ; supprimer les alias,
  fichiers et enregistrements remplacés. [Preuves et limites](docs/kernel.md#declarative-movement) :
  premier interpréteur à une portion, pas la composition multi-phase complète.
- [x] Composer plusieurs phases de mouvement déclarées, leurs conditions et
  jonctions complètes, sans duplication de physique ni perte des garanties de corps.
  [Préparation](docs/kernel.md#movement-phases), [autorité d'exécution, jonctions
  non stationnaires et interruption](docs/kernel.md#sequence-authority) qualifiées
  sur l'hôte supporté de test. L'[arrêt aérien](docs/studio.md#free-control-native)
  dispose ensuite de sa qualification native ; les modèles physiques d'autres
  hôtes et Studio multi-phase restent à qualifier.
- [x] Qualifier les builders C++ de composition : corps, géométrie/requêtes hôtes,
  mouvements, configuration et choix des services réels, sans option factice.
  [Première surface native qualifiée](docs/kernel.md#navigation-composition) pour
  les services Ground/Volume/A* existants et sources avancées. Les futurs services
  de smoothing/steering/évitement et les autres recherches gardent leurs propres
  contrats/qualifications ; ils ne sont pas annoncés disponibles par ce builder.
  Le [consommateur Studio Ground](docs/studio.md#shared-composition) utilise cette
  composition et son autorité de séquence ; son pipeline dupliqué est retiré.
- [x] Livrer et qualifier les stratégies demandées Dijkstra, A*, LPA*, D* Lite,
  D*, avec contrats de mises à jour et mémoire incrémentale explicites.
  [A* et Dijkstra sélectionnables](docs/kernel.md#dijkstra) sont qualifiés dans
  le noyau statique partagé. LPA* dispose du raccord natif à sources fixes
  décrit ci-dessous ; [D* original est réalisé](docs/kernel.md#original-dstar)
  avec sa récurrence propre. [Audit final T15](docs/kernel.md#incremental-family) :
  cinq stratégies réelles, contrats de ressources/versions et raccords natifs
  dans leurs domaines déclarés ; aucun remesh ou multi-agent qualifié par cette ligne.
  Fractionner advance ne qualifie pas une réparation après modification du monde.
  [Contrat T15 approuvé](docs/kernel.md#incremental-family) : graphe révisable, sessions isolées et lots
  partagés. [Contrat de graphe et lots natifs qualifiés](docs/kernel.md#search-changes) ;
  [session LPA* native](docs/kernel.md#lpa-session) testée sur graphes et package,
  avec cycles nuls et limites numériques explicites. Les [vues physiques natives
  Ground/Volume](docs/kernel.md#movement-graph) partagent une source canonique fixe :
  blocage/réouverture, réparation et arrivée physiquement observée sont testés.
  [D* Lite enregistré et qualifié](docs/kernel.md#dstar-lite) répare depuis un
  départ canonique mobile sur graphes dirigés, avec clés/km exacts. Les quatre
  parcours physiques Ground/Volume passent dans le builder ; le
  [départ physique mobile](docs/kernel.md#mobile-navigation) est désormais raccordé :
  ID/état complet, changement seul ou combiné au snapshot, arrêt observé puis
  réparation et arrivée native, autorité existante conservée. Remesh reste ouvert ;
  D* original utilise les mêmes contrats et le même propriétaire de composition.
  Les preuves flottantes générales ne sont
  pas déduites des oracles finis.
  [Assemblage physique commun](docs/kernel.md#path-preparation) extrait et testé
  avec chemins statiques/réparés, sans recopier leur préparation ou inventer des
  correspondances d'IDs. La qualification native fixe ne ferme pas toute la famille.
  [Accès entrant Volume optimisé et mesuré](docs/kernel.md#volume-incoming-variants) :
  suppression d'une réénumération entre variantes, sans cache retenu, mêmes
  propositions/chemins et physique ; sa preuve de performance est distincte du raccord.
  [Frontières snapshots/autorité caractérisées](docs/kernel.md#snapshot-authority) :
  admission périmée, interruption observée, reçus, isolation et vies sur graphe
  physique de test. Le propriétaire public haut niveau P09–P12 est ensuite approuvé
  et réalisé dans T15, dans le périmètre natif décrit ci-dessous.
  Les [ressources incrémentales de configuration](docs/kernel.md#incremental-configuration)
  sont résolues dans les couches existantes et qualifiées ; le service haut niveau
  est désormais [raccordé au solveur et à l'autorité existante](docs/kernel.md#navigation-session) :
  cinq catégories natives avec snapshots, profils, reçus inconnus et interruptions
  observées sont qualifiées. Le départ mobile a sa qualification ciblée ci-dessus ;
  remesh et autres familles restent ouverts.
  [Domaine additif commun qualifié](docs/kernel.md#additive-cost) : coûts d'arcs
  binary64 sommés exactement dans A*/Dijkstra/LPA* et préparation physique,
  résultats publics arrondis une fois. Il remplace la métrique d'accumulation
  arrondie et ses anciennes gardes de terminaison, retirées du code.
  Oracles indépendants, refus numériques/PMR et surcoûts mémoire/CPU mesurés ;
  Les garanties générales hors des contrats/scopes déclarés restent ouvertes.
- [ ] Qualifier les mêmes contrats en 2D, 2,5D et 3D, y compris repères, corps,
  relief/niveaux, capacités et transitions de domaine supportées. Les tests Ground
  [sur paliers superposés](docs/kernel.md#ground-physical-levels) qualifient
  une descente physique au bord et un repère translaté à verticale −Z.
  Les essais de [rampe et de marche](docs/kernel.md#ground-physical-relief)
  isolent les limites de génération et de profil, avec montée observée.
  Le [parcours mixte Ground–Volume](docs/kernel.md#ground-volume-transitions)
  qualifie les liens physiques explicites, les vitesses aux jonctions et une
  seule autorité sous translation. Le [parcours 2D](docs/kernel.md#planar-physical-navigation)
  qualifie les détours pour deux empreintes fixes et le refus hors plan.
  [T93](docs/build.md#dimensional-ground-binding) qualifie en C et Java
  les mêmes validations d'ancres et de balayage, les supports superposés,
  la montée sur une rampe et l'arrivée sous une autorité par corps.
  La [matrice T148](docs/build.md#dimensional-qualification) relie les preuves
  des trois dimensions. Rampe et marche conservent leurs observations
  natives en +Y et −Z translaté. C et Java observent la même durée de
  rampe dans ces repères et refusent un passage physiquement obstrué.
  Le [raccord cardinal](docs/kernel.md#mixed-frame-movement) qualifie la
  conversion des poses et vitesses des sources aux axes différents.
  Le [raccord non cardinal T60](docs/kernel.md#noncardinal-movement-frames)
  qualifie un trajet Ground–Volume–Ground, une fenêtre régionale et
  les limites d'erreur distinctes pour les positions et les vitesses.
  [T94](docs/build.md#rotated-mixed-binding) transporte ces repères et
  les vitesses aux deux ports dans les bindings C et Java.
  Le [trajet mixte Studio](docs/studio.md#studio-mixed-journey) relie les deux
  providers, la physique, l'édition et la fenêtre Windows. La
  [reprise aérienne](docs/studio.md#studio-mixed-resume) repart de la pose
  observée, dans le Volume ou via un raccord déclaré. Le
  [parcours coordonné T80](docs/studio.md#studio-mixed-group-transactions) exerce
  le calendrier et les jonctions sol–vol–sol sous une autorité par corps,
  avec un second corps en maintien. Le [lissage T81](docs/studio.md#studio-mixed-smoothing)
  compose deux passes entre les ports d'un guide individuel et qualifie
  la réception sur appui ainsi que la conservation du guide après refus.
  Le [suivi T82](docs/studio.md#studio-mixed-following) adapte la vitesse
  entre les ports du même trajet et vérifie l'arrêt sur refus.
  Le [lissage coordonné T84](docs/studio.md#studio-coordinated-mixed-smoothing)
  compose les passes avant l'admission du calendrier mixte et vérifie
  les refus sur quota, horizon et séparation. Le
  [calendrier T85](docs/studio.md#studio-mixed-itineraries) vérifie deux
  itinéraires mobiles sérialisés, les maintiens et les reçus à leur horloge
  commune. Le [créneau T86](docs/studio.md#studio-joint-mixed-itineraries)
  réunit deux itinéraires aux phases alignées avec ports propres, séparation
  continue et repli séquentiel. La
  [coordination T87](docs/studio.md#studio-staggered-mixed-calendar)
  exerce les jonctions décalées, le maintien d'une arrivée anticipée
  et le repli séquentiel en cas de conflit dans Studio. Le
  [lacet T62](docs/studio.md#studio-yaw-planned-journeys) qualifie
  les empreintes tournantes sur une carte, en Ground ou Volume.
  Les orientations générales et les jonctions dans les autres
  hôtes cibles restent ouvertes.
- [ ] Classer les 126 entrées steering et définir les compositions compatibles.
  [Classement exhaustif](docs/navigation.md#steering-composition) disponible ;
  [premier lot natif](docs/kernel.md#steering-preferences) `stop/seek/arrive`,
  composition pondérée, quotas et configuration/profils qualifiés. La réalisation
  physique hôte réutilise préparation et autorité existantes sur support/en vol.
  [Cibles cinématiques T16e.1](docs/kernel.md#steering-kinematic-targets) qualifiées
  en calcul/configuration/builder : quatre primitives supplémentaires
  flee/match-velocity/pursue/evade, snapshots et paramètres explicites sous quotas.
  Leur [réalisation physique/visuelle T16e.2](docs/kernel.md#steering-realization)
  est qualifiée sur l'hôte holonome de forces : huit scènes, cinq catégories par
  OS et sous instrumentation Linux, traces identiques sur ce corpus. La poursuite
  oscille encore ; stabilité/naturalité générales restent ouvertes,
  sans qualification Studio interactive ou Minecraft par ces figures. La
  [régulation relative T16f](docs/kernel.md#steering-relative-range) ajoute
  maintain-range/maintain-band et FOLLOW, avec douze parcours physiques à trois
  pas et limites de bande souple explicites. La [couverture par intention](docs/steering_coverage.csv)
  distingue les préférences natives, les recettes composées, les
  responsabilités hôtes et les capacités différées. [D66](docs/kernel.md#steering-multi-axis)
  qualifie le calcul de STRAFE et FACE_TARGET avec la distance et les limites
  résolues par profil. [D67](docs/kernel.md#steering-oriented-execution)
  qualifie leur réalisation simultanée sur une phase locale au sol et en
  volume, avec contrôle continu du corps et reçus sous l'autorité existante.
  [D68](docs/kernel.md#steering-guide-junctions) vérifie trois phases
  orientées au sol et en volume sous la même autorité, avec pose finale
  fixée et refus avant publication si le corps touche un obstacle.
  [D69](docs/kernel.md#oriented-path-following) qualifie le builder C++ de
  suivi orienté et la recette CIRCLE_STRAFE sur un arc au sol et en volume.
  [D70](docs/kernel.md#owner-oriented-following) qualifie la sélection
  par profil et l'admission par Plan/Session, avec monde courant distinct,
  révision du guide, repère et refus sans transfert. Les autres recettes
  d'orbite restent à qualifier.
  [D71](docs/kernel.md#velocity-facing) ajoute FACE_VELOCITY au registre,
  avec projection, freinage sans direction et arrêt/reprise sous la même
  autorité. [D72](docs/kernel.md#predicted-facing) qualifie LOOK_AHEAD
  avec prévision hôte bornée, refus périmé et validation du corps
  entier sur les arcs d'essai via Plan et Session.
  [T24a](docs/kernel.md#independent-facing-orbit) ajoute la cible de regard
  indépendante au même suivi orienté. ORBIT_WHILE_FACING conserve la
  trajectoire linéaire de l'arc fourni et contrôle le corps tournant.
  [T24b](docs/kernel.md#adaptive-independent-facing) raccorde le regard
  indépendant au choix de vitesse du suivi adaptatif. Le guide fourni
  est qualifié en Ground et Volume. [T24c](docs/kernel.md#oriented-following-avoidance)
  combine l'évitement avec ce suivi sous attestation de couverture du
  corps tournant et contrôle des permis. Le replanning de la cible de
  translation reste ouvert.
  [T24d](docs/kernel.md#moving-frame-steering-target) qualifie MOVE_TO_OFFSET
  sur une cible instantanée d'un repère mobile en Ground et Volume.
  [T24e](docs/kernel.md#relative-pose-steering) qualifie MAINTAIN_RELATIVE_POSE
  avec lacet au sol, roulis en volume et refus par balayage orienté.
  La prévision de pose et le balayage en rotation 3D arbitraire restent ouverts.
  [T24f](docs/kernel.md#direct-steering-avoidance) qualifie SEEK_WHILE_AVOIDING
  sur une phase locale Ground et Volume avec acteur indépendant, refus et
  permis. [T24g](docs/kernel.md#planar-avoidance) qualifie la sélection de
  vitesse dans un plan hôte pour l'approche directe et le suivi guidé.
  [T24h](docs/kernel.md#reachable-avoidance) qualifie la sélection sous
  une borne de variation de vitesse en plan et en volume, avec contrôle
  de l'extrémité résolue, survitesse et budget.
  [T24i](docs/kernel.md#local-steering-continuation) qualifie l'enchaînement
  sous la même autorité dans l'hôte d'essai, avec repli physique et
  règlement par reçus. [T24j](docs/studio.md#local-force-steering)
  raccorde les phases de translation et leur repli au banc de forces
  de Studio. [T24k](docs/studio.md#local-steering-desktop) expose les
  observations et la cible dans la fenêtre, avec freinage et révocation
  distingués. Les rotations et contacts mixtes locaux restent ouverts.
  [T24l](docs/kernel.md#steering-plane) ajoute la correction normale
  composable sur un plan hôte, avec consignes signées, profils et
  refus physique hors support.
  [T24m](docs/kernel.md#direct-steering-setpoints) ajoute les consignes
  directes de direction et de vitesse au registre. La réalisation et
  le freinage sont observés en Ground et Volume, avec évitement et
  refus hors support.
  [T24n](docs/kernel.md#steering-acceleration) compose les consignes
  d'accélération dirigées et vectorielles avec les autres axes, puis
  vérifie leur réalisation, le maintien de vitesse et les refus.
  [T24o](docs/kernel.md#steering-brake) ajoute une décélération de
  steering, avec repos observé et refus avant effet en cas de collision
  ou de couverture insuffisante.
  [T24p](docs/kernel.md#steering-coast) ajoute une translation passive
  attestée par l'hôte, observée au sol et en volume dans le banc
  analytique, avec refus sur dynamique ou couverture insuffisante.
  [T24q](docs/kernel.md#steering-terminal-speed-limit) ajoute un
  plafond terminal par intention, avec contrôle du domaine atteignable,
  de l'évitement et de l'état terminal résolu par l'hôte.
  [T24r](docs/kernel.md#vertical-steering) compose montée, descente,
  altitude et profondeur avec un datum et un axe hôte, en conservant
  la translation tangentielle et les contrôles physiques.
  [T24s](docs/studio.md#hover-under-gravity) qualifie le maintien d'un
  point 3D et le retour dans sa bande sous gravité dans le banc de
  forces Studio, avec référence datée et reçus d'une même autorité.
  [T24t](docs/kernel.md#anchor-boundary) qualifie la récupération
  radiale et la limite continue autour d'une ancre, appliquée
  jusqu'au freinage et au reçu dans l'hôte de forces Ground et Volume.
  [T24u](docs/kernel.md#steering-region-target) choisit une cible
  dans une région hôte et qualifie l'approche sur support et en
  volume, le maintien sur place et les refus physiques.
  [T24v](docs/studio.md#spatial-avoidance) qualifie l'éloignement
  d'un point, la sortie d'une zone de consigne et le détour hôte
  autour d'un volume exclu, avec arrêt observé en Ground et Volume.
  [T24w](docs/kernel.md#waypoint-cursor) compose la patrouille et
  l'aller-retour avec les arrivées observées Ground et Volume.
  Un refus de trajet conserve le point courant.
  [T24x](docs/kernel.md#steering-exploration) compose la dérive bornée,
  le confinement et le tirage de destinations avec les contrôles
  Ground et Volume, sur une graine et des crédits explicites.
  [T24y](docs/kernel.md#local-flock) compose séparation, cohésion et
  alignement à partir du voisinage partagé. Le groupe filtre la
  préférence, et l'évitement continue de considérer les autres corps.
  [T159](docs/build.md#flock-preference-binding) expose ce calcul en C
  et Java et qualifie la preuve de trajectoire face à un voisin hors groupe.
  [T160](docs/build.md#batched-flock-binding) partage l'encodage de la table
  Java sur un lot et compare les coûts jusqu'à 128 corps observés.
  [T24z](docs/kernel.md#formation-reference) résout le centre et les
  emplacements d'une formation révisée. Le suivi physique qualifie
  la réaffectation et le refus d'approche en Ground et Volume.
  [T158](docs/build.md#observed-formation-center-binding) expose le centre
  cinématique en C et Java et le raccorde à la préparation physique.
  [T25a](docs/kernel.md#local-queue) compose le suivi du prédécesseur,
  l'écart entre gabarits et la limite terminale. Les reçus qualifient
  le freinage, l'attente et la reprise sur support et en volume.
  [T161](docs/build.md#local-queue-binding) expose la paire de file
  en C et Java et raccorde sa limite au préparateur physique.
  [T25b](docs/kernel.md#observed-yield) compose cession, refuge et
  attente jusqu'à libération. Ground et Volume reprennent sous la
  même autorité après preuve de couverture et règlement du reçu.
  [T162](docs/build.md#observed-yield-binding) expose ces décisions en
  C et Java, y compris le maintien dû à un voisin hors interaction.
  [T25c](docs/kernel.md#passing-side) compose les côtés de passage
  et le maintien latéral avec le guidage. Ground et Volume franchissent
  l'obstacle du côté demandé et refusent le côté obstrué.
  [T163](docs/build.md#lateral-steering-binding) rend la correction
  normale directement composable en C et Java.
  [T25d](docs/kernel.md#steering-guide-sections) qualifie le suivi
  longitudinal, le recentrage et le passage entre sections de couloir
  sous la même autorité. L'hôte contrôle le corps entier et le repli.
  [T164](docs/build.md#section-steering-binding) expose la cible
  datée et la correction de section en C et Java.
  [T25e](docs/kernel.md#traffic-steering) qualifie le dépassement d'un
  corps plus lent et l'insertion entre deux corps observés. Ground et
  Volume ajustent la vitesse, vérifient les marges et règlent le repli.
  [T165](docs/build.md#observed-traffic-binding) expose les cinq
  étapes en C et Java avec preuve face au voisin indépendant.
  [T25f](docs/kernel.md#steering-fields) partage un champ de destination
  sur un graphe borné et compose des champs hôtes datés avec le suivi
  tangent. Le découpage en tuiles et la réparation du champ restent ouverts.
  [T166](docs/build.md#host-field-surface-binding) expose les
  échantillons de champ et de surface en C et Java.
  [T167](docs/build.md#java-shared-destination-field) partage aussi la table
  Ground/Volume en C/Java, avec copies, révisions, quotas et préparation
  physique propre au lecteur sur Windows/Linux x64.
  [T25g](docs/kernel.md#surface-steering) qualifie le maintien d'une
  distance signée, la garde sur une pente et la progression en contact
  continu sur une paroi fixe. Les transitions de contact restent ouvertes.
  [T25h](docs/kernel.md#angular-steering) qualifie l'attitude fixe,
  le suivi d'une rotation observée et le taux seul, en lacet sur
  support et en roulis en volume sous la même autorité.
  [T25i](docs/kernel.md#facing-while-moving) qualifie l'approche,
  le retrait, le recul et la translation indépendante avec regard
  sur support et en volume, jusqu'au repli après expiration.
  [T25j](docs/kernel.md#circular-orbit) qualifie le rayon projeté et
  la progression autour d'un point fixe en Ground et d'une cible
  mobile sur un plan incliné en Volume, avec refus et repli observés.
  [T25k](docs/kernel.md#variable-radius-orbit) qualifie la contraction
  et l'expansion datées du rayon, le passage à la borne en cours de
  phase et la poursuite sous la même autorité.
  [T25l](docs/kernel.md#elliptic-orbit) qualifie un tour complet en
  Ground et sur plan incliné en Volume, la réduction au cercle, le
  refus d'une phase bloquée et le repli après expiration du centre.
  [T25m](docs/kernel.md#moving-frame-orbit) qualifie le transport
  d'une orbite circulaire sur support et d'une ellipse en Volume,
  avec translation et rotation du repère, refus et repli observés.
  [T25n](docs/kernel.md#bounded-interception) qualifie le calcul
  à horizon borné, une rencontre observée sur support et en Volume,
  le refus physique et le repli si la cible expire.
  [T25o](docs/kernel.md#accelerated-target-lead) qualifie la position
  et la vitesse prévues sous accélération bornée, les phases Ground
  et Volume et le freinage si le modèle accéléré expire.
  [T25p](docs/kernel.md#moving-target-rendezvous) qualifie la réduction
  conjointe des écarts de position et de vitesse, le déplacement commun
  sous la même autorité en Ground et Volume, et le repli après expiration.
  [T25q](docs/kernel.md#moving-target-follow-offset) qualifie le maintien
  d'un décalage local sur un repère mobile par composition, avec refus
  d'une continuation expirée ou bloquée et freinage sous la même autorité.
  [T152](docs/kernel.md#lead-and-escort-steering) qualifie LEAD et ESCORT
  par décalage observé devant la cible ou du côté demandé, en Ground et Volume.
  [T153](docs/kernel.md#anchor-and-guard-steering) qualifie ANCHOR et GUARD
  dans les deux domaines, avec maintien au repos, dérive et retour dans le rayon.
  [T154](docs/kernel.md#formation-ring-placement) qualifie SURROUND et ENCIRCLE
  en C++ avec occupation observée, affectations révisées et anneau coordonné.
  [T155](docs/build.md#formation-slot-binding) expose la sélection et la
  résolution des affectations en C et Java, avec quotas et préparation
  physique d'une cible attribuée. [T156](docs/build.md#coordinated-formation-binding)
  qualifie l'anneau coordonné de trois corps en Ground et Volume via Java.
  [T157](docs/build.md#constant-formation-lookup) supprime la copie du
  roster lors de la résolution, avec un coût de transport constant
  jusqu'à 128 corps vérifiés.
  [T25r](docs/kernel.md#observed-target-trail) qualifie la cible à distance
  curviligne dans la trace hôte bornée et son suivi au virage en Ground et
  Volume, avec refus physique et repli après expiration.
  [T150](docs/kernel.md#damped-elastic-steering) qualifie en C++ le
  ressort amorti et le suivi radial élastique, avec terme tangent,
  observations Ground et Volume et refus avant publication.
  [Shortcuts physiques T16b](docs/kernel.md#physical-shortcuts) qualifiés :
  permissions/version d'entrée, passages obligatoires, corps/dynamique/coût exact,
  quatre parcours natifs et cinq régressions Studio Volume.
  [Chaînes T26a](docs/kernel.md#smoothing-chains) qualifiées en C++ avec
  ordre par profil, jonctions remappées, ressources partagées et publication
  Plan/Session. [Catmull–Rom T26b](docs/kernel.md#catmull-rom-smoothing)
  qualifie le raccord par nœuds internes, l'exécution Volume seule et en
  chaîne, et la conservation de l'entrée sur refus. Le
  [gradient projeté T26c](docs/kernel.md#projected-gradient-smoothing)
  qualifie le déplacement borné et l'exécution Volume, seul et avec
  Catmull–Rom. [Sélection Studio T26d](docs/studio.md#studio-smoothing-selection)
  qualifiée pour la clé unique, la chaîne, l'édition et les permissions,
  avec arrivée observée en Volume. Les autres passes de U24 restent ouvertes.
  La [spline cubique naturelle T171](docs/kernel.md#natural-cubic-smoothing)
  qualifie ses conditions C² réalisées sous tolérance publique, les nœuds libres
  bornés, Ground/Volume, refus et ressources. Le [transport C/Java](docs/build.md#natural-cubic-binding)
  qualifie sélection/réglages typés, profils, inspection, emprunt contraint,
  réalisation physique et paquets isolés Windows/Linux. T171 est close pour
  ce périmètre ; Studio et les autres familles de U24 ne le sont pas.
  [Publication par les owners T16c.1](docs/kernel.md#owner-smoothing) qualifiée :
  transaction de proposition, rapports canoniques conservés, admission/autorité
  existantes, refus/epochs/retrait et ressources bornés.
  [Consommation Studio T16c.2](docs/studio.md#studio-smoothing) qualifiée : profils/
  permissions, proposition inspectée puis transférée, refus sans repli, éditions,
  parcours physiques sol/vol et scénarios desktop Windows, prolongés par le
  raccord du steering de suivi décrit ci-dessous.
  [Raccord physique T16d.1](docs/kernel.md#phase-admission-policy) qualifié :
  proposition de vitesse aux frontières des phases, observation réelle, validation
  physique, événements/epochs/reçus et ressources. Le [service natif T16d.2](docs/kernel.md#path-following-native)
  et son builder sont qualifiés sur l'hôte de forces : cible bornée, permissions,
  famille de vitesses et continuation physique, arrivées sol/3D et quotas.
  Le [raccord profils/owners T16d.3](docs/kernel.md#owner-following) est qualifié :
  section commune/profil/requête, poids partagés sous quotas, admission explicite
  du dernier guide dans Plan/Session ; huit parcours natifs et leurs refus/epochs/
  ressources passent sur l'hôte déclaré. Le [modèle Studio du suivi](docs/studio.md#studio-following-model)
  est raccordé : sept parcours physiques positifs et cinq catégories CPU, avec
  portées de génération distinctes des capacités et refus physique conservé.
  Formulaire compilé ; [huit scénarios graphiques avec suivi](docs/studio.md#freinage-et-temps-représentable--t16d40)
  passent (aller/retour/interruption/édition sol et vol), avec captures inspectées
  et correction physique d'un freinage sous-résolution du temps. Les
  [clics du formulaire](docs/studio.md#formulaire-du-suivi--t16d41) sont vérifiés
  au sol à la largeur par défaut ; [mesures et FlameGraph du pipeline](docs/studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4)
  conservés sur les deux parcours, avec limites explicites de déroulage des piles.
  T16d.4 est qualifiée dans ce périmètre ; cela ne clôt pas cette famille complète.
  Le [raccord local T28a](docs/kernel.md#guide-recovery) reprend un
  guide Ground ou Volume depuis la frontière réellement observée
  sous la même autorité. La [reprise après arrêt T28b](docs/kernel.md#stop-replanning)
  qualifie le départ canonique ou hors graphe dans une vue
  résidente. Le [raccord régional T28c](docs/kernel.md#regional-frontier-recovery)
  qualifie le renouvellement du permis sous la même autorité.
  Le [recalcul régional T28d](docs/kernel.md#regional-stop-replanning)
  reprend après un arrêt dévié jusqu'à la destination initiale par
  un autre port. La [reprise locale Studio T28e](docs/studio.md#studio-deviation-recovery)
  qualifie le raccord, le freinage et la relance Ground et Volume.
  La [reprise mixte T83](docs/studio.md#studio-mixed-automatic-recovery)
  raccorde le vol sans changer d'autorité ou repart d'un arrêt observé
  sous les crédits cumulés. Elle couvre la descente perturbée, l'annulation
  et le refus de couverture ou de travail.
  La [reprise régionale T78](docs/kernel.md#regional-resumption-after-world-edit)
  ajoute l'adoption d'une révision physique après l'arrêt, avec un
  connecteur validé et un pic de détail stable sur 4 et 12 régions.
  Le [banc régional de forces](docs/studio.md#studio-regional-force-handoff)
  qualifie le permis, le repli et le détour physique après l'arrêt.
  Le [scénario régional Studio](docs/studio.md#studio-regional-recovery-desktop)
  qualifie sous Windows et Linux la fermeture, l'arrêt, le détour physique
  vers le même but, l'annulation et le plafond de résidence. T28e est close
  pour les parcours de développement décrits.
  Autres stratégies d'orientation, coordination, autres primitives/compositions, suivi de parcours,
  autres familles de smoothing et leurs consommations Studio restent ouverts ; pas de clôture
  des 126 intentions ou d'un produit complet déduite de ce premier lot.
- [ ] Préparer et qualifier la composition multi-agent : observations/corps,
  résultats/validité temporelle, limites individuelles et partagées, état isolé,
  évitement et admission des commandes sous une autorité par corps. Cette cible
  réaffirmée guide les tranches actuelles ; les tests de requêtes intercalées
  ne sont pas une qualification de coordination. Pas de moteur par provider.
  Le [premier service de voisinage observé](docs/kernel.md#observed-neighbors)
  partage un snapshot immutable et interroge les enveloppes sous quotas, avec
  refus de couverture/troncature et lectures concurrentes qualifiées. T17a est
  terminée : diagnostic dense conservé, essai d'inlining rejeté pour ses compromis.
  Le [backend privé de projection](docs/kernel.md#velocity-projection) prépare
  T17b : cinq catégories natives/instrumentées, résidus sous tolérance explicite
  et oracle indépendant. Le [calcul ORCA par paire](docs/kernel.md#orca-pair-constraints)
  est qualifié pour les sphères initialement séparées à vitesses constantes.
  Le [raccord de population D57](docs/kernel.md#orca-population) qualifie la
  sélection locale, la couverture complète et la prédiction externe sous borne
  de déplacement déclarée. Le [contrôle continu D58](docs/kernel.md#avoidance-admission)
  s'exécute avant commande avec la trajectoire physique préparée. Deux phases
  positives sol/volume et un refus malgré une proposition D57 sont vérifiés.
  Le [raccord D59](docs/kernel.md#following-avoidance) active l'évitement par
  profil et consomme les snapshots successifs dans Plan/Session. Deux parcours
  observés sur support et en volume qualifient la première tranche T17b en
  responsabilité entière. [L'admission ordonnée D60](docs/kernel.md#ordered-coordination)
  qualifie des croisements sur support et en volume contre une phase déjà
  appliquée, sous garantie de suivi et d'horloge par l'hôte. Le
  [permis D61](docs/kernel.md#coordination-permits) qualifie l'application et
  les reçus liés au permis, ainsi que l'arrêt après libération d'une phase
  dépendante sur l'hôte synchronisé. La [contingence D62](docs/kernel.md#coordination-contingency)
  qualifie un freinage préparé et le maintien à l'arrêt, avec preuve des
  deux branches jusqu'à la fin de la phase dépendante. Le
  [goulet D63](docs/kernel.md#coordination-corridor) qualifie un échange à
  cinq créneaux prescrits avec refuge et le refus sans dégagement.
  [D64](docs/kernel.md#coordination-group) qualifie le départ et les pas
  simultanés sur l'hôte synchronisé, avec observations et reçus individuels.
  [D65](docs/kernel.md#coordination-group-lifecycle) qualifie l'abandon avant
  effet et la demande d'arrêt en cours de phase avec règlement à l'endpoint
  au repos. La tranche T17c est qualifiée sur l'hôte synchronisé. La
  [sélection bornée D97](docs/kernel.md#coordination-slot-search) choisit
  les cinq créneaux du goulet pour les deux rôles de refuge. Le
  [curseur D98](docs/kernel.md#coordination-slot-replay) lie ces créneaux
  aux observations et aux reçus avant de passer au suivant. T20a est
  qualifiée pour les routes déclarées et les créneaux sérialisés.
  Le [freinage D99](docs/kernel.md#coordination-group-braking) vérifie la
  bascule anticipée de tout le groupe, son maintien et les reçus à une
  frontière commune sur l'hôte synchronisé. Le
  [retrait D100](docs/kernel.md#coordination-permit-revocation) ferme une
  offre et conserve la protection déjà engagée jusqu'à son endpoint
  observé. Le [freinage mixte D101](docs/kernel.md#coordination-mixed-braking)
  maintient les membres arrêtés pendant les avances des autres jusqu'à
  la frontière commune. La [fenêtre D102](docs/kernel.md#coordination-switch-window)
  protège plusieurs frontières déclarées sous le même permis. Les
  [protections simultanées D103](docs/kernel.md#coordination-simultaneous-permits)
  composent deux échéances et les branches communes, avec retrait et
  règlement individuels sur l'hôte synchronisé. Les intervalles continus
  de bascule et les autres hôtes restent ouverts.
  Le [modèle Studio D104](docs/studio.md#coordinated-volume-model) qualifie
  deux corps dans le même Volume sous Windows et Linux. Le
  [raccord de la reprise et des éditions D106](docs/studio.md#coordinated-volume-edits)
  conserve les deux hôtes et leur horloge. La
  [fenêtre coordonnée D107](docs/studio.md#coordinated-volume-desktop)
  qualifie T21a sur deux agents Volume. Le [parcours Ground T37](docs/studio.md#coordinated-ground-desktop)
  raccorde deux routes avec appuis observés au même conducteur et qualifie
  le maintien, l'arrêt de créneau, les refus avant effet et l'édition.
  La [reprise T38](docs/studio.md#coordinated-deviation-recovery) exerce
  le freinage groupé et le nouveau calendrier depuis les arrêts observés
  sous crédits cumulés. [T39](docs/studio.md#coordinated-braking-clock)
  qualifie le pas décimal pour l'arrêt de tous les corps, y compris
  près de la fin d'un créneau sur une horloge translatée. Le freinage
  décimal avec un pair en avance nominale et les raccords en mouvement
  restent ouverts. [T40](docs/studio.md#studio-simultaneous-coordination)
  qualifie l'avance conjointe sous séparation et le retour aux avances
  individuelles en cas de conflit. Les [fenêtres T41](docs/studio.md#studio-rolling-coordination)
  qualifient les trajets au-delà de l'horizon d'admission dans une
  scène fermée, sous crédits cumulés. Le [pilote CPU T50](docs/studio.md#studio-three-agent-coordination)
  qualifie trois agents Ground et Volume avec contention, quota
  et reçu individuel différé. Le [sous-groupe T51](docs/studio.md#studio-bounded-subgroups)
  ajoute des propositions explicites et qualifie l'avance de deux
  membres pendant le maintien du troisième. La [génération T52](docs/studio.md#studio-automatic-subgroups)
  propose les sous-groupes sous plafond et retrouve deux créneaux
  sur le banc Volume. Le [partage T53](docs/studio.md#studio-slot-input-reuse)
  réduit les préparations répétées. Le [lot T54](docs/studio.md#studio-single-pass-neighborhood)
  réduit le coût du voisinage dans ces preuves en conservant
  les balayages. Le [pilote T55](docs/studio.md#studio-larger-physical-groups)
  qualifie quatre et cinq corps Volume sous quotas, avec
  maintien et reçu différé. Le [banc Ground T56](docs/studio.md#studio-larger-ground-recovery)
  qualifie quatre corps, le maintien sous appui, les reçus
  différés et la reprise après arrêt observé. Les passages
  régionaux de groupes plus grands et l'échelle de production
  restent ouverts. La
  [preuve sur une trajectoire hôte D108](docs/kernel.md#external-avoidance-trace)
  prépare l'évitement d'un voisin indépendant. Le
  [transport C et Java T108](docs/build.md#java-external-avoidance)
  expose cette preuve et les refus de fraîcheur, de couverture et de quota.
  Le [banc Paper](docs/build.md#minecraft-external-avoidance) prouve
  chaque pas avant publication avec le corps d'un voisin immobile
  observé et règle les reçus des deux autorités. Le
  [voisin mobile T149](docs/build.md#minecraft-mobile-neighbor) avance
  sous une borne hôte et une hitbox observée. Le banc qualifie les
  arrivées et les refus avant effet sur conflit ou dépassement de
  borne, avec libération des autorités après constat du repos. Le
  [raccord physique D109](docs/studio.md#external-force-admission)
  exerce le détour, le freinage et le refus avant effet dans le banc
  Studio. Le [voisin régional T59](docs/studio.md#studio-regional-external-actor)
  qualifie trois corps coordonnés et un voisin autonome en Volume,
  avec interception, perte ou révocation de couverture et freinage
  confirmé sous une nouvelle preuve. Le [repli D110](docs/studio.md#external-nominal-fallback)
  rejoint le point d'arrêt déjà prouvé si la borne reste valide.
  La [fenêtre Volume D111](docs/studio.md#external-volume-desktop)
  qualifie T21b sur trois scènes de passage, de conflit et de perte
  d'observation. Le [détour T36a](docs/studio.md#external-departure-detour)
  reprend le même but après un refus avant effet, sous la même observation
  et les grants restants. Le [détour T36b](docs/studio.md#external-transition-detour)
  attend l'arrêt confirmé après un préfixe appliqué, puis repart au même
  instant depuis la pose observée. [T138](docs/studio.md#external-shifted-stop)
  qualifie l'arrivée, l'annulation, le quota épuisé et la perte d'observation
  après un arrêt qui change la pose et l'heure. Le filtre couvre le voisin
  affine de Studio. Les autres hôtes et modèles de voisin restent ouverts.
- [x] Fixer les objectifs mesurables : mémoire, CPU, échelle multi-agent,
  très longue distance, précision et domaine de la première tranche.
  L'[enveloppe T88](docs/kernel.md#measured-navigation-envelope) fixe les
  plafonds déterministes du corpus et caractérise les temps Debug sur
  les deux OS. Elle couvre 2 044 unités en natif, deux corps en mixte
  et jusqu'à 16 corps sur le banc régional Studio. Le FlameGraph et
  les mesures répétées sont archivés avec leur périmètre.
  [T89](docs/kernel.md#studio-force-trajectory-bounds) réduit le temps du
  rejeu mixte Debug à crédits, octets et résultat physique constants.
  Les [seuils T63](docs/kernel.md#reference-performance-thresholds)
  vérifient les coûts par propriétaire du corridor à 512, de deux trajets
  régionaux à 2 044 unités et de trois corps sur huit passages.
  Les temps répétés et les cas de refus accompagnent ces seuils de corpus.
  Le [banc T64](docs/studio.md#studio-regional-population-scale)
  exécute 3, 8 et 16 corps sur Ground et Volume et isole les
  crédits de séparation. Le détail reste partagé. Les fenêtres
  individuelles Ground représentent la plus forte résidence mesurée.
  Le [partage Ground T65](docs/studio.md#studio-ground-shared-samples)
  réduit les fenêtres de 1 955 328 à 10 752 octets à 16 corps
  dans le même banc, avec la table et l'index sous le quota partagé.
  [T131](docs/studio.md#studio-long-regional-group) qualifie huit corps
  sur 32 passages Ground et Volume, avec pics de détail et de fenêtres
  stables, reçu différé et arrêt au repos sur plafond de travail Ground.
  [T133](docs/kernel.md#ground-compact-span-count) retire deux parcours
  du détail Ground et économise 616 869 crédits sur les 32 passages.
  [T134](docs/kernel.md#ground-watershed-updates) réemploie les cases
  consommées du watershed et économise 1 215 192 crédits de plus.
  [T135](docs/kernel.md#ground-raster-span-pool) retire le chaînage
  anticipé des spans raster. Le quota standard atteint 29 passages
  et le parcours complet revient à 32 886 515 crédits.
  [T136](docs/studio.md#studio-equivalent-regional-detail) partage le
  détail des deux fenêtres finales. Le parcours Ground complet
  revient à 32 001 756 crédits et les tickets restent indépendants.
  [T137](docs/kernel.md#ground-local-topology-reuse) partage la
  topologie locale sous égalité exacte des entrées. Les huit
  corps terminent les 32 passages sous le plafond standard, à
  4 646 500 crédits, avec les mêmes preuves et les mêmes reçus.
  La [référence Ground/Volume](docs/kernel.md#long-distance-baseline) mesure
  des trajets préparés jusqu'à 512 unités de portée et isole les coûts de
  recherche, de construction et de validation. L'[index local Ground](docs/kernel.md#ground-proposal-index)
  réduit les crédits de recherche à 512 de 69,6 % et conserve la validation
  physique. [T132](docs/kernel.md#ground-proposal-gap-threshold) réduit
  de 16 à 20 % le temps isolé des offres sans ajouter d'octets ni
  modifier les crédits. La [fenêtre régionale](docs/kernel.md#regional-movement-window)
  charge deux sources et prépare un passage physique sous quota. Le
  [raccord à l'exécution](docs/kernel.md#regional-movement-execution)
  libère les régions après reçu résolu et mesure une résidence stable sur
  les fenêtres d'essai. La [rotation native au repos](docs/kernel.md#native-regional-rolling)
  maintient le pic PMR sur 4 et 12 fenêtres Ground ou Volume. Le
  [relais en mouvement](docs/kernel.md#moving-regional-handoff) conserve
  le propriétaire dans le corpus analytique avec repli hôte et quota
  cumulé. Les [relais natifs](docs/kernel.md#native-moving-regional-handoff)
  exécutent les détours courbes Ground et Volume sous la même autorité,
  mesurent un pic stable sur 4 et 12 fenêtres et vérifient le freinage
  après révocation du permis. Le [raffinement de la destination locale](docs/kernel.md#regional-local-destination)
  charge une seule région et peut prolonger le même trajet jusqu'à
  l'ancre intérieure. La [sélection abstraite des ports](docs/kernel.md#regional-route-topology)
  réutilise A*/Dijkstra et raffine les itinéraires natifs jusqu'à l'arrivée.
  Le pic physique reste stable entre 4 et 12 fenêtres, avec une mesure
  séparée des résumés. Le [recalcul après refus de raffinement](docs/kernel.md#regional-route-repair)
  sélectionne un port parallèle après un `noPath` local établi et conserve
  l'autorité en mouvement. Le [banc de portée et précision](docs/kernel.md#regional-route-scale)
  sépare les budgets sur 188, 508 et 2 044 unités, avec un pic physique
  stable. Il exerce une grande translation représentable et le refus d'une
  ancre hors tolérance. Le [relais entre domaines et la couverture perdue](docs/kernel.md#regional-mixed-coverage)
  qualifient Ground–Volume–Ground sous la même autorité et un freinage
  après 32 passages confirmés. La [reprise T46](docs/kernel.md#regional-availability-recovery)
  exerce le retour d'une région Ground ou Volume sur une nouvelle
  révision, sans fenêtre ni recherche résidente pendant l'attente.
  Le [pilote Studio T47](docs/studio.md#studio-regional-availability)
  attend cette publication après le reçu d'arrêt et reprend vers
  le même but dans le scénario Volume.
  Le [parcours glissant T48](docs/studio.md#studio-rolling-regional-detail)
  règle les deux corps avant l'attente, puis reprend les deux
  itinéraires Ground ou Volume quand le détail natif est publié.
  Le [prêt de détail T49](docs/studio.md#studio-rolling-detail-handoff)
  évite six reconstructions sur huit passages avec attente,
  sous le même pic régional dans les deux domaines.
  Le [banc intercalé T29](docs/kernel.md#shared-regional-residence)
  mesure la résidence de deux corps sur 12 fenêtres chacun, avec
  détail commun, arrêt sélectif et refus sous plafond. Les objectifs
  de performance du produit et l'admission conjointe à cette échelle
  restent ouverts. Le [transfert T30a](docs/kernel.md#coordinated-regional-transfer)
  lie les permis régional et coordonné au même reçu et conserve
  les fenêtres jusqu'au règlement. Le [goulet T30b](docs/kernel.md#coordinated-regional-passage)
  sélectionne un ordre physiquement admissible pour deux corps,
  confirme leurs arrivées et règle un reçu inconnu ou un retrait.
  Le [transfert sous forces T31a](docs/studio.md#studio-coordinated-regional-force)
  vérifie la trajectoire réelle et le maintien du pair avant les
  deux permis. Le [scénario Studio T31b](docs/studio.md#studio-regional-passage)
  qualifie les deux traversées sous forces avec l'ordre déterminé
  par le calendrier, et le règlement du reçu inconnu et du retrait.
  Le [pas régional commun T32](docs/studio.md#studio-regional-pair-step)
  conserve les deux corps, leurs reçus et les protections après un
  refus de préparation. Le [règlement T33a](docs/studio.md#studio-regional-pair-decline)
  permet aux deux autorités de proposer leur interruption ordonnée.
  Le [freinage T33b](docs/studio.md#studio-regional-pair-stop) vérifie
  un arrêt et un maintien sous une horloge commune dans le banc hôte.
  Le [repli Studio T33c](docs/studio.md#studio-regional-pair-fallback)
  règle le permis après les deux reçus et mesure le travail depuis
  le refus nominal. Le
  [premier corpus T34a](docs/studio.md#studio-regional-course)
  enchaîne deux puis huit passages sur un Volume Studio partagé,
  avec résidence des fenêtres stable et résumés séparés.
  Le [détail natif T34b](docs/studio.md#studio-regional-native-course) est
  chargé à la demande, partagé et compté sous le même plafond que les fenêtres
  sur les deux longueurs. Les refus, le reçu inconnu et la restitution sont
  qualifiés dans ce corpus Volume. Le [filtrage partagé T35](docs/studio.md#studio-regional-box-index)
  réduit le travail du détail et du contrôle physique en présence de solides
  éloignés, avec un coût d'index mesuré séparément. Le
  [parcours Ground T42](docs/studio.md#studio-regional-ground-course)
  enchaîne deux puis huit passages coordonnés au sol, charge le détail
  Ground partagé sous quota et exerce le reçu retardé et le freinage.
  La [reprise T43](docs/studio.md#studio-regional-closure) exerce une
  fermeture de port avec arrêt conjoint et détour Ground ou Volume.
  La [publication de collision T79](docs/studio.md#studio-regional-collision-publication)
  adopte la nouvelle révision après l'arrêt et la restitution du détail.
  Le créneau commun qualifie les raccords, la traversée jusqu'aux buts
  d'origine et le refus avant départ si un raccord est bloqué.
  La [transaction conjointe T44](docs/studio.md#studio-regional-joint-transaction)
  exerce le calendrier régional simultané sur deux et huit passages
  Ground et Volume, avec retour à l'ordre individuel en cas de conflit.
  Le [rattachement T57](docs/studio.md#studio-regional-group-binding)
  qualifie une transaction physique à trois sur deux fenêtres par
  corps, avec maintien et reçu inconnu. Le [pilote T57](docs/studio.md#studio-regional-group-course)
  enchaîne les créneaux complets à trois sur deux puis huit passages Volume.
  La résidence des tuiles reste celle de la paire. Les [créneaux partiels T57](docs/studio.md#studio-regional-partial-course)
  qualifient la séparation, les maintiens locaux, les reçus et la
  résidence sur Ground et Volume. Le [freinage partiel T58](docs/studio.md#studio-regional-partial-brake)
  qualifie la fermeture après transfert, le maintien, le refus atomique
  par grant et la reprise dans ces deux domaines.
  Le [freinage régional T45](docs/studio.md#studio-regional-joint-brake)
  qualifie l'arrêt des deux corps pendant le créneau commun, le
  règlement des baux et la reprise depuis les deux états observés.
  L'échelle multi-agent,
  le monde hôte dynamique et les objectifs de production restent ouverts.
- [x] Implémenter et qualifier la première tranche verticale choisie ensemble,
  avec trois à cinq catégories ciblées et mesures CPU/mémoire pertinentes.
  Parcours demandés : marche/dash/sauts entre plateformes et vol avec obstacles
  3D. [Contrats approuvés](docs/navigation.md), [Ground et Volume qualifiés](docs/studio.md#volume-studio)
  dans l'hôte de développement ; aucun objectif global de performance déduit.
- [x] Reprendre les bases du Studio de test existant sur ce nouveau socle,
  qualifier ses deux parcours initiaux dans le périmètre Windows/D3D11.
  [Première tranche réalisée](docs/studio.md) : fenêtre/docking, inspection et
  capture bornée sous Windows, puis [preview Ground 3D](docs/studio.md#ground-preview)
  qualifiée en rendu/quotas et [parcours Ground observé](docs/studio.md#ground-journey)
  avec aller/retour/interruption, contrôles, profil CPU et ressources qualifiés.
  [Éditions Ground](docs/studio.md#scene-edits) et [vol éditable](docs/studio.md#volume-studio)
  qualifiés, modèles CPU sur Windows/Linux.
- [x] Qualifier l'intégration Minecraft ; les bindings gardent leur action
  dédiée ci-dessus.
  Le [banc Paper T23a](docs/build.md#minecraft-ground-probe) compile et
  vérifie son contrat de terrain hors serveur sur Windows et Linux x64.
  Le [banc Ground sur serveur](docs/build.md#minecraft-ground-server)
  qualifie l'arrivée, le refus sur mur et l'arrêt sous Windows x64.
  La [réparation Paper T75](docs/build.md#minecraft-ground-terrain-repair)
  vérifie la fermeture et la réouverture sur la même source D* Lite,
  puis l'arrivée du corps depuis l'observation du départ.
  La [fermeture en mouvement T76](docs/build.md#minecraft-ground-closure-in-motion)
  qualifie l'arrêt observé sous le grant engagé quand le terrain change.
  La [reprise T77](docs/build.md#minecraft-ground-resumption-after-reopening)
  confirme le raccord depuis cet arrêt hors graphe et l'arrivée
  après réouverture sur les serveurs Windows et Linux.
  Le [départ coordonné T95](docs/build.md#minecraft-coordinated-ground)
  qualifie deux corps sur support, avec refus avant effet sur croisement,
  voisin indépendant, observation périmée et quota. Le
  [freinage groupé T96](docs/build.md#minecraft-coordinated-braking)
  ajoute l'arrêt progressif, le maintien, le reçu retardé et le refus
  avant interruption. Le [parcours Volume T97](docs/build.md#minecraft-volume-server)
  qualifie le détour, le refus et l'arrêt d'un mannequin à gravité
  neutralisée sur les deux plateformes. Le [guide mixte T98](docs/build.md#minecraft-mixed-server)
  qualifie le décollage, la réception et les refus avant effet sur
  les deux plateformes. Le [calibrage T99](docs/build.md#minecraft-connected-flight)
  mesure les commandes de vol du joueur connecté, le neutre et la
  révocation. Le [vol déclaré T100](docs/build.md#minecraft-connected-native-flight)
  qualifie une trajectoire du joueur sous l'autorité native,
  les refus pour collision et couverture et le reçu inconnu.
  La [recherche de traces T101](docs/kernel.md#sampled-movement-search)
  qualifie le détour et ses jonctions dans le noyau C++.
  Le [raccord C/Java T102](docs/build.md#sampled-search-binding)
  qualifie le même détour, les quotas et la durée de vie du plan.
  Le [détour connecté T103](docs/build.md#minecraft-connected-flight-route)
  qualifie le trajet direct ou en trois phases, les refus avant
  effet et le reçu inconnu après repos. La
  [capture T104](docs/build.md#minecraft-partial-volume) qualifie
  les composantes de dalle et d'escalier en Volume ainsi que le
  passage et le refus avant effet sur une dalle réelle.
  Le [contrat Ground T105](docs/build.md#minecraft-partial-ground)
  qualifie la montée et l'arrêt d'un joueur connecté sur une dalle
  et sur la marche basse d'un escalier droit, ainsi que le refus
  sans effet sous plafond ou avec une hauteur de marche réduite.
  Le [trajet T106](docs/build.md#minecraft-player-mode-boundaries)
  qualifie les trois phases sol–vol–sol du joueur sous une
  autorité native, les refus avant effet et le reçu inconnu
  après retour au repos. Les [gabarits T107](docs/build.md#minecraft-player-body-profiles)
  qualifient un passage admis ou refusé sur la même géométrie
  et l'invalidation avant effet après agrandissement.
  [U23](docs/navigation.md#player-input-and-gaze) dispose d'un
  [banc Studio T27a](docs/studio.md#player-directional-input)
  pour les diagonales et le déplacement relatif à la caméra, avec
  reçus observés sur support. [T27b](docs/studio.md#anticipatory-player-gaze)
  qualifie le regard anticipé avec un saut Ground et un parcours
  mixte en Studio. [T27c/P02](docs/build.md#minecraft-player-input-contract)
  qualifie la remise au neutre et les actions sur les classes du client
  26.1.2. [T27c/P03](docs/build.md#minecraft-player-transport) compile
  les adaptateurs Fabric/Paper et exerce la corrélation hors connexion.
  Le [banc connecté](docs/build.md#minecraft-connected-client) observe
  l'avance, le déplacement latéral, la diagonale et l'arrêt demandé sur Paper.
  La [révocation en mouvement](docs/build.md#minecraft-player-revocation)
  confirme la libération du port et l'arrêt du joueur sur Paper. Les
  [mesures des deux horloges](docs/build.md#minecraft-player-kinematics)
  corrèlent les positions Paper aux applications clientes, même regroupées.
  Le [modèle de sol plat](docs/build.md#minecraft-player-ground-state)
  reconstruit la vitesse horizontale des paires concordantes. Le
  [binding de séquence déclarée](docs/build.md#ground-declared-sequence)
  expose la préparation et l'autorité existantes à l'hôte. Un
  [pas natif et son interruption](docs/build.md#minecraft-player-native-phase)
  passent sur le joueur connecté. Les
  [cas négatifs](docs/build.md#minecraft-player-native-faults) qualifient
  le refus pour collision et la révocation du port après une avance
  dont le reçu reste inconnu. Le [saut sous consigne du banc](docs/build.md#minecraft-player-jump-observation)
  qualifie le regard avant l'appel, la réception et le repos sur
  Paper. Le [modèle de trace hôte](docs/kernel.md#sampled-host-movement)
  raccorde les états discrets au builder et à l'autorité C++. Le
  [binding C et Java](docs/build.md#ground-sampled-sequence) prépare
  et exécute des séquences mixtes sous la même autorité. La
  [prédiction Minecraft](docs/build.md#minecraft-player-jump-prediction)
  concorde avec 24 ticks Paper sur sol plat. Le [saut admis et sa réception obstruée](docs/build.md#minecraft-player-native-jump)
  ferment T27c pour le sol uniforme. Le [franchissement T27d](docs/build.md#minecraft-player-native-gap)
  qualifie deux appuis coplanaires, le refus sur obstacle et le
  refus hors de portée sur Paper. Les [réceptions T27e](docs/build.md#minecraft-player-native-height)
  qualifient un bloc de différence vers le haut ou le bas et
  le refus d'une face trop haute. T104 à T107 complètent le
  corpus de référence Paper/Fabric 26.1.2 avec les formes
  partielles sèches, les changements de mode et les deux gabarits.
- [x] Qualifier le desktop Studio Linux avec ses prérequis X11/GL.
  Le [lanceur Gradle et le binaire produit](docs/studio.md#desktop-linux-t23b)
  passent sous Xvfb avec Mesa logiciel. Dix contrôles de fenêtre et cinq
  parcours graphiques, avec inspection des captures. La qualification
  des pilotes matériels et les interactions manuelles restent distinctes.

Les actions de conception sont des portes de décision, pas huit fonctionnalités
équivalentes. Aucun pourcentage de maturité n’est déduit de cette liste.
Ce fichier porte le backlog global. [objectif.md](objectif.md) décrit uniquement
la tâche en cours ; les [réalisations](docs/developpement.md) sont documentées
dans `docs/`. Les anciennes pages de tickets, dettes, stratégie et passation
ne sont pas recréées.
