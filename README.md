# RGN — refonte depuis zéro

Le [DSL C++ et les bindings Java](docs/build.md#binding-dsl-milestone) sont
qualifiés sur Windows et Linux x64 dans le périmètre U25. Le [backlog](remaining.md)
compte **27 points qualifiés**, dont 22 points de refonte, quatre
nouvelles capacités et la [qualification de performance U07](docs/kernel.md#u07-performance-qualification).
La [matrice native U30](docs/build.md#native-platform-matrix) suit la
qualification du SDK C++, C et Java sur les six couples Windows, Linux
et macOS en x64 et ARM64.
Studio expose l'[inspection des franchissements](docs/studio.md#departure-link-inspection).
Le [classement des destinations](docs/navigation.md#ranked-navigation-destinations)
est qualifié dans le DSL C++, en Java et dans [Studio](docs/studio.md#studio-ranked-destinations).
Les [contrats des propriétaires](docs/kernel.md#navigation-owner-qualification)
et les [capacités physiques en 2D, 2,5D et 3D](docs/kernel.md#physical-dimensions-qualification)
sont qualifiés sur les deux plateformes, ainsi que les
[rôles des compositions de steering](docs/navigation.md#steering-role-compatibility).
La [coordination multi-agent](docs/studio.md#multi-agent-qualification-baseline)
clôt la qualification fonctionnelle de la refonte. Les [trajets partiels](docs/navigation.md#partial-navigation-scale)
sont disponibles dans le DSL C++, en Java et dans Studio.

Les [fabriques publiques du DSL](docs/build.md#jni-public-factory-cutover)
partagent leurs propriétaires JNI, jusqu'aux suivis orientés et aux permis
Ground/Volume. Le [lot JNI67/C29](docs/build.md#preparation-c-abi-retirement)
retire les sept exports C de préparation générique couverts par JNI. Le
[dernier banc C/FFM historique](docs/build.md#legacy-c-ffm-retired) est
retiré. Les comparaisons de parité JNI utilisent le noyau C++ et
le paquet C indépendant reste exercé par Rust.
Le [profil Ground spécialisé](docs/build.md#jni-specialized-ground-profile)
résout son catalogue et ouvre ses plans via JNI. Ses trois exports C historiques
sont [retirés en C30](docs/build.md#specialized-ground-c-abi-retirement).
Le [lot C31](docs/build.md#profile-openings-c-abi-retirement) retire six autres
ouvertures C de profils sans consommateur.
Le [lot C32](docs/build.md#steering-recipe-phase-c-abi-retirement) retire quatre
terminaux C de steering par recette.
Le [lot C33](docs/build.md#plan-execution-c-abi-retirement) retire douze entrées
C de plan, de session, de suivi et d'exécution devenues orphelines.
Le [lot C34](docs/build.md#permit-protection-c-abi-retirement) retire l'ancien
propriétaire C de protection des permis, désormais exercée par JNI.
Le [retrait Java des populations FFM](docs/build.md#java-ffm-population-retirement)
unifie les appels de trace et de guidage sur les snapshots partagés JNI.
Les [deux surcharges pondérées de steering](docs/build.md#jni-weighted-steering)
passent par JNI avec leurs rapports et seuils publics.
Les [trois formes de composition directe](docs/build.md#jni-direct-steering)
utilisent le même terminal C++ depuis JNI.
Les [sélections et gardes autonomes](docs/build.md#jni-steering-selection)
complètent la bascule de la façade `Steering` sur JNI.
La [table générique de destination](docs/build.md#jni-destination-table)
utilise le résultat natif partagé et des callbacks limités à la construction.
Le [champ de destination Ground](docs/build.md#jni-ground-destination-field)
conserve sa géométrie et ses callbacks dans un propriétaire JNI partagé.
Le [champ Volume](docs/build.md#jni-volume-destination-field) rejoint ce
propriétaire et permet le retrait du transport Java FFM des champs de destination.
Les [préférences de champ autonomes](docs/build.md#jni-field-steering) passent
par JNI et partagent la conversion d'observation avec Ground et Volume.
Les [guides latéraux, voies et corridors](docs/build.md#jni-steering-guide)
partagent aussi l'admission fixe des préférences sur JNI.
Les [cibles fixes et la pose](docs/build.md#jni-fixed-steering-targets)
utilisent les mêmes projections de cible et d'attitude sur JNI.
Les [collections et l'échantillonnage](docs/build.md#jni-steering-target-collections)
complètent le raccord JNI du service de cibles.
La [fabrique publique du registre de lissage](docs/build.md#jni-smoothing-registry-public-factory)
partage le propriétaire JNI des plans et des sessions.
La [capture de modèle du catalogue](docs/build.md#jni-catalogue-model-owner)
relève du propriétaire JNI. Les anciens propriétaires Java FFM du catalogue
et des modèles sont retirés.
Le [JAR du produit Java](docs/build.md#ffm-test-source-set) se construit sans
jextract. Les projections C/FFM sont compilées avec leurs bancs.
Le [refus de session sans réparation](docs/build.md#profile-session-repair-preflight)
intervient dès la vérification du profil, avant la préparation de géométrie.
La [séparation native des bindings](docs/architecture.md#binding-native-product-boundaries)
précise les dépendances restant à retirer du paquet Java.
Le [chargeur JNI](docs/build.md#binding-independent-revisions) vérifie sa
propre révision. Les bancs FFM vérifient C35 à partir de l'export C.
Le [lot C35](docs/build.md#binding-advanced-parity-c35) retire sept anciennes
entrées sans consommateur et vérifie la parité des propriétaires avancés.
Le [précontrôle public des sources](docs/build.md#jni-public-source-selection)
vérifie les rôles et transferts sur un profil statique ou réparable avant
la préparation géométrique.
Le [lot JNI81](docs/build.md#jni-public-contingency) ajoute une branche de
secours ou une fenêtre ordonnée aux permis coordonnés publics.
Le [lot JNI82](docs/build.md#jni-public-neighbor-snapshot) expose les
observations et les requêtes de voisinage sur l'index partagé avec l'évitement.
Le [lot JNI83](docs/build.md#jni-host-neighbor-index) accepte aussi un index
de voisinage fourni par l'hôte et valide sa réponse avant publication.
Le [calendrier JNI84](docs/build.md#jni-coordination-schedule) sélectionne
et relit les créneaux natifs sur les routes déclarées.
Le [rejeu JNI85](docs/build.md#jni-coordination-replay) contrôle leur début
et avance après les reçus confirmés par les autorités de mouvement existantes.
Un [banc Rust indépendant](docs/build.md#coordination-replay-java-rust)
retrouve la même trace sur un créneau simultané à deux agents.
Le [paquet JNI](docs/build.md#binding-separate-native-products) installe sa
propre bibliothèque sur Windows et Linux. Les bancs C/FFM utilisent leur
cible de vérification et le paquet conserve les quotas qualifiés.
Le [profil sur source physique](docs/build.md#jni-source-managed-profile)
passe par JNI pour l'inspection, le planning et la publication physique.
Les [adaptateurs Java FFM orphelins des profils](docs/build.md#java-ffm-profile-adapters-retired)
sont retirés des JAR Windows et Linux.
Les [anciens propriétaires Java FFM du plan, de l'exécution et du steering](docs/build.md#java-ffm-plan-owners-retired)
sont aussi retirés. Les preuves Java de groupe passent directement par JNI.
Le [pilote Java/Rust de SearchChangeSet](docs/build.md#search-change-java-rust-probe)
partage la lecture bornée du noyau et vérifie la régénération sur le même
contrat C++. Le [banc de factory statique](docs/build.md#search-factory-java-rust-probe)
ajoute une sélection synchrone d'algorithme par l'hôte sous le même contrat
de recherche natif. Son [état de requête Rust](docs/build.md#search-rust-query-state-probe)
pilote le solveur C++ et exerce l'annulation, les refus et la copie complète
du chemin depuis les callbacks issus de `SearchQuery`.

La [création du registre de steering JNI](docs/build.md#jni-steering-registry-factory)
consomme maintenant les limites du SDK et des contrôles générés depuis le C++.
**20 catégories ciblées Windows/Linux** passent, avec recettes, programmes et
consommateurs physiques Ground/Volume. La bascule des fabriques publiques et
le retrait C/FFM restent ouverts.

La [source de graphe fini](docs/build.md#declared-movement-source) appartient
au kernel C++. La recherche échantillonnée Java conserve les mêmes modèles,
propositions et contrôles physiques via JNI.

Les [contrats JNI de contexte et de Volume](docs/build.md#jni-context-volume-package)
se compilent et se lancent sur le JAR et la bibliothèque installés sans jextract.
Les [contrats de géométrie et de fournisseur externe](docs/build.md#external-volume-c-abi-retirement)
suivent le même chemin. C36 retire les deux exports C du fournisseur externe.
Le [lot C37](docs/build.md#geometry-query-c-abi-retirement) retire ensuite
les six exports C d'import Ground et de consultation Volume.
Le [lot C38](docs/build.md#ground-query-c-abi-retirement) retire quatre
consultations Ground couvertes par le paquet JNI.
Le [lot C39](docs/build.md#resident-geometry-c-abi-retirement) retire six
fabriques et ouvertures de géométries résidentes du banc C après validation
de leurs consommateurs sur JNI.
Le [lot C40](docs/build.md#context-registry-c-abi-consolidation) conserve par
domaine une seule ouverture C pour les contextes construits Ground, Volume et mixtes.
Le [lot C41](docs/build.md#host-movement-source-c-abi-retirement) retire
l'ancien raccord C des sources de mouvement hôtes et qualifie leurs profils
et parcours sur le paquet JNI.
Le [lot C42](docs/build.md#destination-fields-c-abi-retirement) retire les neuf
exports C des tables et champs de destination. Les contrôles de quotas des
consommateurs JVM passent par leurs propriétaires JNI.
Le [lot C43](docs/build.md#field-steering-c-abi-retirement) retire cinq
préférences autonomes du banc C et vérifie leurs quotas sur le paquet JNI.
Le [lot C44](docs/build.md#steering-guide-c-abi-retirement) retire cinq
adaptateurs C de guides latéraux et de couloir après leur qualification sur
le paquet JNI.
Le [lot C45](docs/build.md#traffic-steering-c-abi-retirement) retire quatre
adaptateurs C de circulation après la qualification du paquet JNI.
Le [lot C46](docs/build.md#flock-formation-c-abi-retirement) retire cinq
adaptateurs C de flock et de formation. Les appels JNI de place attribuée
sont qualifiés de 1 à 128 acteurs.
Le [lot C47](docs/build.md#autonomous-targets-c-abi-retirement) retire huit
adaptateurs C de cibles autonomes et vérifie les quotas sur le paquet JNI.
Le [lot C48](docs/build.md#standalone-steering-c-abi-retirement) retire sept
entrées C de steering autonome et préserve les comparaisons de recette
et de programme avec des résultats attendus par scénario.
Le [lot C49](docs/build.md#steering-program-observation-c-abi-retirement)
retire les cinq entrées C qui demandaient à l'hôte le nombre de branches.
Le programme natif fournit cette cardinalité aux bancs qui restent.
Le [lot C50](docs/build.md#steering-program-phase-c-abi-retirement)
retire les huit entrées C de phases par programme et par registre. Les cinq
catégories de registre sont accessibles sur le paquet JNI installé.
Le [lot C51](docs/build.md#steering-program-owner-c-abi-retirement) retire le
propriétaire C des programmes. Le paquet JNI couvre la composition, les
couches de profil et le suivi conditionnel des plans et sessions.
Le [lot C52](docs/build.md#group-proof-c-abi-retirement) retire les six preuves
C de départ, d'arrêt et de trace. Le [lot C53](docs/build.md#steering-phase-c-abi-retirement)
retire les phases C, leur snapshot et les propositions et reçus avec permis.
Le [lot C54](docs/build.md#trajectory-borrow-c-consolidation) raccorde le suivi
orienté C au prêt générique et qualifie le prêt Java sur son paquet JNI.
Le [lot C55](docs/build.md#standalone-oriented-c-abi-retirement) retire les
ouvertures C de suivi orienté autonome Ground et Volume.
Le [lot C56](docs/build.md#oriented-world-c-abi-retirement) retire le pont de
pose historique des contextes et des sessions mixtes. Le paquet JNI exerce
les mondes courant et de planning avec leurs rappels propres.
Le [banc Java/Rust](docs/build.md#generated-execution-rust-parity) utilise
la même autorité de mouvement jusqu'au règlement du reçu et à la fermeture.
Le [lot C57](docs/build.md#trajectory-c-abi-retirement) termine le transfert
du prêt de trajectoire vers le paquet JNI et simplifie les validateurs C.
Le [lot C58](docs/build.md#smoothing-registry-c-abi-retirement) transfère le
registre et les passes hôtes de lissage vers les bancs JNI du paquet.
Le [partage des dispositions wire](docs/build.md#binding-shared-wire-layout)
rend la compilation du paquet JNI indépendante de l'ancien transport C.
Le [lot C59](docs/build.md#integrated-smoothing-c-abi-retirement)
retire les entrées C de lissage intégré vérifiées sur le paquet JNI.
Le [lot C60](docs/build.md#profile-section-request-c-abi-consolidation)
vérifie les choix de stratégies de profil sur le paquet JNI sans projection FFM.
Le [lot C61](docs/build.md#profile-inspection-c-abi-retirement) transfère
l'inspection des sections et de la provenance de réparation au paquet JNI.
Le [lot C62](docs/build.md#profile-section-resolver-c-abi-retirement) retire
le résolveur C des sections de profil et qualifie les fabriques hôtes sur JNI.
Le [lot C63](docs/build.md#profile-catalogue-c-abi-retirement) transfère sur
JNI les preuves d'assemblage du catalogue possédé et des couches de réparation.
Le [lot C64](docs/build.md#standalone-catalogue-c-abi-retirement) retire le
catalogue C autonome après validation des captures JNI, de leurs plafonds
et de la durée de vie des modèles hôtes.
Le [lot C65](docs/build.md#movement-request-c-abi-retirement) retire les
entrées C dédiées aux demandes de mouvement. Le paquet JNI couvre leurs
permissions, leurs plafonds et les rapports avec réparation.
Le [lot C66](docs/build.md#profile-request-c-abi-retirement) retire le
résolveur C général des demandes de profil. Le paquet JNI couvre
l'héritage, la provenance et le travail cumulé de réparation.
Le [lot C67](docs/build.md#configured-profile-ground-c-abi-retirement)
retire la création configurée et l'ouverture Ground historiques. Les
preuves physiques passent par le paquet JNI et le C conserve l'assemblage.
Le [lot C68](docs/build.md#volume-mixed-profile-c-abi-retirement)
retire les ouvertures de profils Volume et mixte historiques. Le paquet
JNI couvre leurs refus, quotas, ports et réparations.
Le [lot C69](docs/build.md#repair-profile-c-abi-retirement) unifie
l'assemblage C des profils avec réparation et vérifie le routage par
ses appels aux providers. Le [lot C70](docs/build.md#profile-assembly-shortcuts-retirement)
retire trois raccourcis des bancs et conserve leur assembleur commun.
Le [lot C71](docs/build.md#steering-recipe-shortcuts-retirement) qualifie
les recettes intégrées sur JNI et garde le registre C et ses rappels.
Le [lot C72](docs/build.md#planar-controls-shortcuts-retirement) qualifie les
commandes planaires dans le paquet JNI et garde le rapport détaillé pour la
comparaison C/FFM.
Le [paquet C hors JVM](docs/build.md#installed-search-binding) expose A* et Dijkstra sur un graphe fourni par un hôte Rust. Il expose aussi
[l'exécution déclarative](docs/build.md#installed-execution-binding) avec
reçus, confirmations d'arrivée et d'arrêt.
Le [Volume sparse](docs/build.md#installed-volume-binding) se construit
depuis un hôte Rust et expose ses cellules dans le repère local.
La [session Volume](docs/build.md#installed-volume-session) relie ce
Volume à la réparation, puis aux commandes et reçus natifs depuis Rust.
Le [catalogue et les profils C](docs/build.md#installed-session-movement-profiles)
partagent les modèles sélectionnés entre sessions. LPA*, D* Lite et D*
sont qualifiés sur ce parcours.
La [session Ground C](docs/build.md#installed-ground-session) réutilise le
même profil et la même autorité. Le client Rust vérifie le repère du maillage,
les rappels hôtes, la réparation et l'admission sous Windows.
La [session mixte du paquet C](docs/build.md#installed-mixed-session)
réunit Ground et Volume derrière une autorité. Rust qualifie les ports,
le transfert déclaré, la réparation et l'arrivée dans le repère monde.

Le backlog global reste **17/22** ; cette qualification ne couvre pas les
terminaux et propriétaires restants.

RGN prépare un petit kernel C++ de navigation multi-agent : mouvements fournis
par l’hôte, comportements naturels, configuration commune et par profil,
stratégies enregistrables et faible mémoire, y compris à très longue distance.
Minecraft est le premier hôte d'essai. Son banc consomme le binding
compilé depuis [platform-test/minecraft](platform-test/minecraft).
La [refonte JNI directe](docs/architecture.md#jni-binding-refoundation) raccorde
maintenant les [valeurs publiques et le chargement](docs/build.md#jni-public-values).
Les [owners JNI de modèles et préparation](docs/build.md#jni-movement-owners),
le [catalogue](docs/build.md#jni-catalogue-owner), la
[sélection](docs/build.md#jni-selection-owner) et les
[choix de steering](docs/build.md#jni-steering-choice-owner) sont raccordés aux
[profils JNI natifs](docs/build.md#jni-profile-owner). Ces profils construisent,
partagent et dérivent les vraies configurations C++, avec inspection copiée et
captures explicites de modèles/choix ; leur lot interne passe 40/40 contrôles
ciblés Windows/Linux. Le [contrôle des types de collections](docs/build.md#jni-erased-input-types)
protège les conversions JNI partagées.
Le [volume sparse JNI](docs/build.md#jni-volume-owner) possède sa vraie géométrie
partagée et ses requêtes ; son lot ciblé passe 20/20 contrôles Windows/Linux avec
les régressions profils. Le [Volume externe JNI](docs/build.md#jni-external-volume)
utilise maintenant le même contrat C++ et les mêmes contextes/plans, sans SVO
reconstruite ; son lot passe 60/60 catégories ciblées avec ses régressions directes.
La [chaîne JNI Volume/profil/contexte/requête/plan statique](docs/build.md#jni-context-plan-owners)
prépare maintenant de vraies séquences physiques ; 30/30 catégories ciblées
Windows/Linux passent avec les régressions directes. Le
[raccord Ground JNI](docs/build.md#jni-ground-owners) réutilise cette même chaîne :
raster/import/reuse/pages, sampler multi-états et vue de topologie sous budget ;
34/34 catégories ciblées passent. La [composition JNI Ground/Volume](docs/build.md#jni-source-composition)
partage ces propriétaires, capture ports/transferts/placements et acquiert le sampler
par corps ; son lot passe 34/34 catégories ciblées avec ses régressions directes.
La [source physique hôte JNI](docs/build.md#jni-movement-source) partage le catalogue
natif et prépare ses vrais parcours avec 40/40 catégories ciblées passant sur les
deux OS. Les [sessions physiques JNI](docs/build.md#jni-physical-session) raccordent
maintenant LPA*/D* Lite/D*, les changements de graphe partagés et les vraies
réparations Ground/Volume/source hôte ; leur lot et ses régressions directes
passent 40/40 catégories Windows/Linux. L'[autorité JNI](docs/build.md#jni-execution-authority)
raccorde aussi admission, commandes/reçus, interruption et preuves natives dans
cette même session, avec 30/30 catégories ciblées passant. La
[reprise après arrêt JNI](docs/build.md#jni-stop-recovery) utilise les preuves natives
et les connecteurs physiques existants ; 30/30 catégories ciblées passent avec
ses régressions directes. Le [smoothing JNI](docs/architecture.md#jni-smoothing)
raccorde maintenant registre, passes intégrées/custom et publication physique
aux mêmes plans/sessions. Sa qualification ciblée figure dans [docs/build.md](docs/build.md#jni-smoothing).
Le [registre de steering JNI](docs/architecture.md#jni-steering-registry) et ses
consommateurs de profils raccordent les six axes, validateurs et programmes natifs,
avec snapshots complets et quotas partagés. Le [suivi physique JNI de session](docs/architecture.md#jni-following-world)
compose ces mêmes propriétaires avec les capacités réellement fournies par l'hôte,
les permissions et le grant d'exécution retenu. L'[exécution statique JNI](docs/architecture.md#jni-static-execution)
partage les mêmes conversions et commandes avec la session, en conservant le grant
d'origine du plan. Les [terminaux steering/coasting/frontière JNI](docs/architecture.md#jni-steering-execution)
utilisent ce même contrat et les vrais modèles/programmes natifs ; leur lot et
ses régressions directes passent 80/80 catégories ciblées Windows/Linux.
Les [populations/index et requêtes JNI](docs/build.md#jni-avoidance-population)
partagent leurs vrais owners et alimentent maintenant le steering indépendant ;
30/30 catégories ciblées passent avec leurs régressions directes.
Les [engagements/alternatives et inputs coordonnés JNI](docs/build.md#jni-coordinated-inputs)
raccordent les branches et fenêtres natives à build/continue steering, avec
30/30 catégories ciblées passant sur les deux OS. La registration physique des
permis, les autres terminaux coordonnés, registres de recherche custom et
basculement du DSL public restent requis.
La priorité demandée est maintenant une [génération multilangue depuis les contrats C++](docs/architecture.md#generated-language-bindings),
avant d'ajouter davantage de glue manuscrit. L'audit est documenté ; le générateur
dispose d'une [première preuve owner/uint64 ciblée](docs/build.md#generated-owner-probe).
Une [preuve valeurs/callbacks empruntés](docs/build.md#generated-callback-probe)
passe maintenant 20/20 catégories ciblées avec ses régressions. Le
[chaînage natif et partage des profils](docs/build.md#generated-profile-probe)
passe 30/30 catégories ciblées avec ses régressions directes. La
[fermeture vérifiée d'autorité](docs/build.md#generated-execution-probe) passe
60/60 catégories ciblées avec ses régressions directes. La première
[famille générée dans le produit](docs/build.md#generated-change-bindings),
NativeChanges, passe 30/30 catégories ciblées Windows/Linux et les contrôles de
compatibilité **JNI3/C25**. Collections bornées et snapshots natifs partagés y
sont raccordés. La [famille des factories statiques](docs/build.md#generated-search-factories)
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
publiques attendent encore leurs contextes connectés ; DSL et retrait C/FFM restent ouverts. Les chemins C/FFM encore consommés coexistent dans la
même bibliothèque ; cette refonte ne constitue pas encore un SDK JNI complet.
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
La cible est une API de builders C++ haut niveau : l'hôte décrit corps,
mouvements et monde 2D/2,5D/3D ; RGN compose recherche, smoothing, steering,
évitement/ORCA et coordination. Dijkstra, A*, LPA*, D* Lite et D* font partie
du périmètre demandé. Ces services ne sont pas tous implémentés ; les
[frontières déclaratives](docs/navigation.md#rappel-du-brainstorm--déclarations-et-builders)
gouvernent leur composition et les démonstrations.

**L’ancien moteur et ses bindings Java sont supprimés.** Le [socle C++/Gradle](docs/build.md)
et les [services natifs](docs/kernel.md) sont disponibles : géométrie partagée,
A*/Dijkstra, providers Ground/Volume, mouvements déclaratifs, préparation multi-phase,
autorité observée et [builder commun/configuration résolue](docs/kernel.md#navigation-composition).
La [première composition fluide native de profils](docs/kernel.md#native-profile-subchains)
relie routing/réparation et passes de smoothing sous quotas explicites.
Le [raccord fluent natif du steering](docs/build.md#native-profile-steering-subchain)
compose aussi les réglages, la recette et l'évitement dans ce même profil, avec
[sa façade Java](docs/build.md#fluent-profile-sections-binding).
Son [transport C borné](docs/build.md#native-profile-composition-transport) et sa
[façade Java de profils](docs/build.md#java-profile-subchains) sont disponibles.
Le [terminal Java pour source physique hôte](docs/build.md#java-source-profile)
compose un profil sans sélection ; la [source physique Java](docs/build.md#host-physical-source-java)
raccorde callbacks hôtes, contexte, diagnostics et parcours statiques/réparables
aux propriétaires natifs existants.
Les [contrôles planaires complets](docs/build.md#complete-planar-controls)
exposent aussi le repère et les diagnostics natifs en Java, avec consommateur
Minecraft vérifié hors serveur.
Les [rotations cardinales exactes](docs/build.md#exact-placement-rotations)
et les quaternions partagent désormais un descripteur C/Java consommé par les
placements mixtes, sources composées et régions. ABI actuelle **25** ; les
anciens consommateurs C doivent recompiler et migrer le callback RgnValidatePhase.
La [validation physique avec trajectoire native](docs/build.md#shared-physical-trajectory)
expose en Java samples complets, enveloppes d'intervalle et frontière de référence,
avec les crédits/scratch de l'appel et une vue limitée au callback.
Le [propriétaire C commun des modèles](docs/architecture.md#shared-movement-model-owner)
prépare le raccord générique : captures de catalogue et traces utilisent le même
handle que les callbacks hôtes ; fermeture et prêts restent explicites.
Les [insertions Java communes](docs/architecture.md#java-shared-model-insertion)
acceptent aussi ces captures et traces dans les catalogues/profils ; les snapshots
conservent les capsules de callbacks initiales après fermeture des entrées.
Le [terminal de préparation générique C](docs/build.md#generic-movement-preparation)
compose ces modèles avec endpoints déclarés/requêtes hôtes, pose et diagnostics natifs ;
sa [façade Java générique](docs/build.md#java-generic-movement-preparation) est
qualifiée avec modèles partagés, queries live, diagnostics et reçus natifs.
Les [modèles hôtes](docs/build.md#host-model-physical-context) disposent désormais
des vrais crédits/scratch et de sampleInWorld avec observation/pose du monde.
Les capacités restantes restent dans l'audit de parité.
Le [candidat individuel C](docs/build.md#prepared-movement-transport) permet
maintenant préparer/inspecter/échantillonner avant admission, sur un monde live
avec refus/couverture/provenance physiques ; sa [façade Java](docs/build.md#java-prepared-movement)
expose le même candidat, le monde live et ses diagnostics, sans autorité de commande.
Le [transport C d'engagement conservé](docs/build.md#retained-movement-engagement-transport)
et sa [façade Java](docs/build.md#java-movement-engagement) permettent d'interroger
le modèle après fermeture du plan, sans prolonger son autorité. La capture Java
conserve le modèle hôte et ses stubs, sans ajouter de racine de plan ou géométrie.
Les [ressources géométriques C](docs/build.md#geometry-resource-transport)
exposent construction, lecture et partage GroundMesh/Volume entre contextes,
avec fermeture indépendante du handle. Leurs [façades Java](docs/build.md#java-geometry-resources)
sont qualifiées avec parcours physiques statiques et incrémentaux. Le
[partage mixte](docs/build.md#shared-composition-geometry) consomme les mêmes
ressources après fermeture des handles. L'[import de topologie Ground](docs/build.md#host-ground-topology-import)
est qualifié depuis les doubles locaux jusqu'aux reçus simples/mixtes, sans
rasterisation. Le [transport C d'un Volume hôte](docs/build.md#host-volume-transport)
et sa [façade Java](docs/build.md#java-volume-provider) sont qualifiés sans rebuild
SVO, jusqu'aux reçus physiques simples/mixtes. La fermeture de ce provider externe
refuse tant que des captures le retiennent.
Les [opérations géométriques natives](docs/build.md#native-geometry-values)
exposent aussi vecteurs, enveloppes, repères Ground et helpers planaires en Java,
avec consommation physique jusqu’aux reçus ; le grand DSL reste en cours.
Le [choix de réparation par couche natif](docs/kernel.md#native-repair-layers)
compose commun/profil/requête avec une provenance distincte du snapshot interne.
La [session incrémentale Java directe](docs/build.md#public-incremental-query)
expose maintenant graphes et batches. Le [registre incrémental Java direct](docs/build.md#public-incremental-registry)
compose aussi factories complètes et délégation. Sa [capture Java](docs/build.md#captured-java-incremental-registry)
est qualifiée jusqu’aux commandes/reçus et réparations Ground/Volume/mixte ; les
[couches common/profile/request et leur provenance Java](docs/build.md#java-repair-layers)
sont qualifiées dans leur lot. Le grand chaînage complet reste en cours ; ses contrats viennent du C++.
Le [registre de smoothing C](docs/build.md#smoothing-registry-transport)
compose maintenant plusieurs passes nommées avec le service natif, sous quotas,
sur plans et sessions. Sa [façade Java et l'inspection des réglages](docs/build.md#java-smoothing-registry)
sont qualifiées jusqu'aux commandes/reçus Ground/Volume/mixte dans leur lot.
Le [catalogue de mouvements possédé C](docs/build.md#movement-catalogue-transport)
versionne et partage le catalogue C++ existant avec sélection explicite par profil ;
ses parcours mixtes statiques/réparables sont qualifiés. Ses
[stubs Java et layouts C/FFM](docs/build.md#movement-catalogue-ffm) sont qualifiés ;
la [façade publique du catalogue](docs/build.md#java-movement-catalogue) raccorde
maintenant `movements(catalogue.select(...))` aux mêmes profils et parcours
Ground/Volume/mixte, avec versions et quotas explicites.
La [table de destination générique](docs/build.md#generic-destination-table)
expose le même champ C++ sur un graphe révisable hôte, sans retenir ses callbacks,
avec ses compteurs complets ; les champs physiques Ground/Volume partagent son propriétaire.
Le [raccord de source physique hôte C](docs/build.md#host-physical-source-transport)
expose aussi MovementSource par le contexte partagé, avec profil sans sélection
concurrente et parcours statiques/réparables ; son
[protocole FFM/layouts](docs/build.md#host-physical-source-ffm) est qualifié,
avec sa [façade physique Java](docs/build.md#host-physical-source-java) qualifiée.
La [source/requête JNI publique](docs/build.md#public-static-query) et le
[paquet C installé](docs/build.md#installed-search-binding) exposent la recherche
statique avec rappels hôtes et copie bornée. Le [banc C/FFM autonome](docs/build.md#legacy-static-query-retirement)
est retiré. Les [constructeurs intégrés du banc C](docs/build.md#legacy-context-registry-retirement)
restent exercés en Ground, Volume et mixte.
Le [registre/factories Java direct](docs/build.md#public-static-registry)
est qualifié dans son lot ; sa [rétention dans les contextes Java](docs/build.md#captured-java-search-registry)
et les diagnostics par plan sont qualifiés. La [délégation Java](docs/build.md#java-search-delegation)
compose maintenant des factories vers les solveurs C++ sur la même source et
les mêmes ressources ; ses parcours physiques Ground/Volume/mixte sont qualifiés
dans leur lot. Les [clés commune/profil/requête Java](docs/build.md#java-search-layers)
rejoignent désormais le même résolveur natif, avec permissions et origines conservées.
La [façade JNI de graphes, lots et requêtes incrémentales](docs/build.md#public-incremental-query)
et le [paquet C installé](docs/build.md#legacy-incremental-query-retirement)
couvrent les changements partagés, la réparation et la copie de chemin.
Les [registres injectés dans les contextes](docs/build.md#legacy-context-registry-retirement)
sont exercés sur JNI, jusqu'aux commandes et reçus Ground, Volume et mixtes.
Le [registre incrémental Java direct](docs/build.md#public-incremental-registry) est qualifié ;
sa [capture Java](docs/build.md#captured-java-incremental-registry) est également qualifiée.
Les [couches de réparation et leur provenance Java](docs/build.md#java-repair-layers)
sont raccordées ; [l'audit incrémental P40c](docs/kernel.md#java-incremental-parity-audit)
ne ferme pas le grand DSL.
Le [registre de steering personnalisé C](docs/build.md#c-steering-registry)
utilise les callbacks hôtes dans les compositions et le suivi admis.
Les [préférences personnalisées Java](docs/kernel.md#java-steering-registry)
exposent aussi contributions, axes, recettes et programmes. Le
[suivi Java personnalisé](docs/kernel.md#java-following-registry) retient
leurs callbacks jusqu'à la destruction ou au remplacement de sa politique.
Le [raccord aux phases locales C/Java](docs/build.md#java-registered-steering-phases)
est qualifié dans son lot ciblé, avec registre emprunté par opération.
La [requête native possédée](docs/kernel.md#native-agent-request) relie déjà
profil, corps, monde et but aux ouvertures statique et réparable existantes.
Le [contexte capturé C++](docs/kernel.md#native-navigation-context) permet
le chaînage autonome des requêtes sans recopier providers ou registries par agent.
Chaque demande peut choisir [le domaine de ses deux extrémités](docs/kernel.md#agent-endpoint-domains).
Le profil fixe les [domaines autorisés au routage](docs/kernel.md#profile-routing-domains).
Le [parcours fluide mixte](docs/kernel.md#mixed-fluent-chain) relie le profil
à l'arrivée ou au freinage observé via les mêmes propriétaires C++ et Java.
Son [transport C de contexte et requête](docs/build.md#native-context-transport)
partage maintenant le setup Ground/Volume entre plans. La [chaîne Java native](docs/build.md#java-native-context-chain)
expose ces mêmes owners, snapshots et quotas, avec callbacks conservés jusqu'à fermeture.
La [composition générale capturée C/Java](docs/build.md#captured-source-composition-binding)
expose les domaines optionnels, ports/transferts arbitraires et le sampler par corps
multi-états, sous les plafonds natifs explicites.
Les profils C et Java exposent les intervalles de transfert sous gravité et les
changements de vitesse des phases. [Validation](docs/build.md#profile-gravity-transfer-binding)
Les [modèles de mouvement hôtes](docs/build.md#host-movement-model-binding)
rejoignent le même catalogue. Leur programme atteint le validateur et
les commandes d’exécution. Leurs [capacités cubiques et de reciblage](docs/build.md#host-movement-capabilities-binding)
restent disponibles dans l'ABI 16 actuelle.
Le [suivi fluent C++](docs/kernel.md#native-profile-following-chain) possède
clés, poids et axes, avec le cap de raccord de guide existant. La
[politique de reprise native](docs/kernel.md#native-recovery-policy) ajoute les
seuils publics et la décision arrêt/replanification/attente, derrière les reçus
d'arrêt. Le [raccord en phase](docs/kernel.md#engaged-phase-retarget) corrige
les modèles autorisés sous la même autorité et la même échéance. Le
[redémarrage explicite C++](docs/kernel.md#explicit-navigation-restart) compose une
nouvelle requête possédée depuis un arrêt confirmé, avec validation du connector
et admission distincte. Le [suivi/reprise de profil C/Java](docs/build.md#profile-following-recovery-bindings)
expose les sous-chaînes natives et leurs diagnostics.
Le [raccord afterStop sur JNI](docs/build.md#legacy-context-opening-retirement) possède
la preuve d'arrêt et partage le modèle de connector déjà résolu, avec nouvelle
requête/admission explicites. L'[assemblage commun typé C/Java](docs/build.md#common-profile-assembly)
expose aussi la reprise commune sous les mêmes owners et quotas
natifs. Les [mondes orientés C/Java](docs/build.md#java-oriented-context-worlds)
exposent les services de pose/suivi live et de snapshot sous les mêmes owners.
Les [ports multiples Volume natifs](docs/build.md#native-volume-ports) peuvent
être composés par le join et réparés sur la même source. La
[composition native sous profil résolu](docs/build.md#native-source-composition)
prépare maintenant Ground/Volume et leurs transferts par le même service pour
les plans et sessions. Les [ouvertures mixtes à profil C/Java](docs/build.md#profile-composition-transport)
utilisent ce même service natif, comme les [entrées historiques sans profil](docs/build.md#raw-composition-transport).
Le transport mixte ne construit plus de graphe ; les modèles immuables partagés
gardent leurs générations distinctes. La surface générale à ports/contexte est
maintenant exposée sur JNI dans son lot ciblé. Le chaînage général reste
en cours.
Le [programme conditionnel natif de steering](docs/kernel.md#owned-steering-program)
possède ses gardes et recettes ; le [profil natif impose maintenant ce choix](docs/kernel.md#profile-steering-program).
Son [owner C et son acquisition de données via FFM](docs/build.md#steering-program-transport)
sont qualifiés. Son [choix dans les couches et profils C](docs/build.md#profile-steering-choice-transport)
est raccordé. La [préparation et continuation physiques C](docs/build.md#steering-program-phase-transport)
utilisent la même autorité native. Le [propriétaire et la préférence Java du programme](docs/build.md#java-steering-program-owner)
sont qualifiés, ainsi que ses [couches et chaînes de profils Java](docs/build.md#java-profile-steering-choice).
Son [raccord aux phases physiques Java](docs/build.md#java-steering-program-phases)
est qualifié : intent typé, acquisition choisie, même autorité et arrêt observé.
L'[acquisition native à la demande](docs/kernel.md#steering-observation-acquisition)
fournit seulement les observations de la branche choisie, dans le même profil.
Le [regard conditionnel du suivi C++ et Java](docs/build.md#guide-program-facing)
compose ces observations avec la pose physique, les jonctions protégées et ORCA.


[Studio](docs/studio.md#volume-studio) utilise ces services pour des parcours
éditables au sol et en espace libre. La [scène mixte](docs/studio.md#studio-mixed-journey)
recherche et exécute un trajet sol–vol–sol avec la même autorité.
Commandes, corps réellement observé, interruption, maintien sous gravité,
éditions et refus sont qualifiés dans l'hôte de développement décrit.
Fenêtres Windows/D3D11 et [rendu Linux X11/GL sous Xvfb](docs/studio.md#desktop-linux-t23b)
vérifiés. Les modèles CPU passent sur Windows et Linux. Le
[banc Ground sur serveur Paper](docs/build.md#minecraft-ground-server)
confirme l'arrivée, le refus d'un trajet obstrué et l'arrêt sur Windows x64.
Le [banc de réparation Paper](docs/build.md#minecraft-ground-terrain-repair)
confirme aussi la fermeture, la réouverture et l'arrivée dans la même
session sur Windows et Linux x64.
La [scène coordonnée](docs/studio.md#coordinated-volume-desktop) montre deux
corps Volume observés, leurs guides, les reçus et les éditions après arrêt commun.
La [scène avec voisin indépendant](docs/studio.md#external-volume-desktop)
montre le passage, le refus avant effet et l'arrêt après perte du capteur.
Le [steering local dans Studio](docs/studio.md#local-steering-desktop)
montre un changement de cible au sol ou en volume, le freinage après
perte du signal et le reçu en attente si sa preuve est révoquée.

Le [catalogue immuable de mouvements](docs/kernel.md#movement-catalogue) possède
les clés/durées et partage les modèles sous quotas. La [résolution des profils
et requêtes](docs/kernel.md#movement-profile-resolution) est disponible dans le
builder commun. [Studio consomme ces profils](docs/studio.md#movement-profiles)
sans ancien registre parallèle ; T13 est qualifiée dans ce périmètre.

La [sélection Dijkstra](docs/kernel.md#dijkstra) utilise le même noyau statique
qu'A*, avec ses quotas et contrôles ; les parcours natifs Ground/Volume et le
package sont qualifiés pour les deux stratégies.

La [première session LPA*](docs/kernel.md#lpa-session) répare des graphes dirigés
à IDs stables, sous quotas et mises à jour explicites. Les tests de graphe et
le package passent. Les [graphes physiques natifs Ground/Volume](docs/kernel.md#movement-graph)
réutilisent la préparation commune et sont testés jusqu'à l'arrivée observée
après blocage/réouverture, sur une source canonique fixe.
Le [raccord NavigationSession](docs/kernel.md#navigation-session) compose ces
services dans le builder commun : inputs possédés, profils et quotas résolus,
réparation et unique autorité observée. Cinq catégories natives et leurs
régressions sont qualifiées sur Windows/Linux. Les reçus inconnus et l'arrêt
restent indépendants de l'annulation du planning.

[D* Lite](docs/kernel.md#dstar-lite) est maintenant sélectionnable dans le même
registre incrémental. Le solveur réutilise son état après changement de départ
canonique et répare des graphes dirigés. Le [départ mobile de NavigationSession](docs/kernel.md#mobile-navigation)
résout l'état complet depuis la source : progression réellement observée,
réparation et exécution du suffixe Ground/Volume passent dans le builder commun.
[D* original](docs/kernel.md#original-dstar) est également sélectionnable, avec sa
récurrence et ses records propres dans le propriétaire incrémental commun.
La famille demandée est qualifiée dans [le périmètre T15](docs/kernel.md#incremental-family) ;
remesh, Studio dynamique et coordination restent ouverts.

Le [domaine de coût commun](docs/kernel.md#additive-cost) additionne exactement
les valeurs binary64 fournies par l'hôte, puis arrondit les résultats publics une
fois. A*, Dijkstra, LPA* et préparation physique partagent ce calcul ; les anciennes
gardes d'arrondis sont retirées. Mémoire et CPU supplémentaires sont mesurés,
sans annoncer une coordination déjà disponible.

Le premier [steering composable](docs/kernel.md#steering-preferences) fournit
`stop/seek/arrive` et leurs préférences pondérées, configurables par profil,
consommées par le builder commun et préparées/exécutées dans les tests physiques.
Les [cibles cinématiques](docs/kernel.md#steering-kinematic-targets) ajoutent
`flee/match-velocity/pursue/evade`, observations empruntées avec repère/validité
et paramètres typés par profil. Leur [réalisation physique et traces observées](docs/kernel.md#steering-realization)
sont qualifiées sur l'hôte de forces Ground/Volume : huit scènes, cinq catégories
par OS. La poursuite présente encore des oscillations ; suivi stable, Studio
interactif et Minecraft ne sont pas qualifiés par ces figures. La
[régulation de distance relative](docs/kernel.md#steering-relative-range) ajoute
`maintain-range/maintain-band` et la recette FOLLOW : paramètres publics,
contrôle d'intervalle et douze parcours physiques à trois pas. La bande reste
une préférence souple, avec un excès fini observé dans deux cas. La
[couverture des 126 intentions](docs/steering_coverage.csv) distingue les
préférences natives, les recettes, les responsabilités hôtes et les
capacités différées. Le [steering multi-axes](docs/kernel.md#steering-multi-axis)
calcule la distance, la tangente et le cap dans le même appel. La
[phase locale orientée](docs/kernel.md#steering-oriented-execution)
exécute cette composition sur les hôtes d'essai sol et volume après
validation du balayage du corps. Les [jonctions orientées](docs/kernel.md#steering-guide-junctions)
conservent la même autorité sur trois phases de rotation vérifiées.
Le [suivi orienté du builder C++](docs/kernel.md#oriented-path-following)
compose distance, tangente et cap sur un arc au sol et en volume.
Le [profil de suivi orienté](docs/kernel.md#owner-oriented-following)
sélectionne cette composition dans Plan et Session, avec admission
par le monde physique courant.
[FACE_VELOCITY](docs/kernel.md#velocity-facing) suit la direction
de la vitesse observée et freine la rotation sans direction valide.
[LOOK_AHEAD](docs/kernel.md#predicted-facing) suit un déplacement
prévu par l'hôte avec un horizon borné par le profil.
Les [champs de steering](docs/kernel.md#steering-fields) partagent le
guidage vers une destination et composent des vecteurs hôtes datés,
y compris leur projection sur le support courant.
Le [raccord d'admission de phase](docs/kernel.md#phase-admission-policy) permet
de réaliser une vitesse proposée depuis l'observation réelle, avec validation
physique complète et conservation de l'autorité. Le [service natif de suivi](docs/kernel.md#path-following-native)
dispose maintenant d'un builder, de permissions et d'une sélection bornée de
vitesses physiquement revalidées. Le [raccord des profils et owners](docs/kernel.md#owner-following)
compose maintenant ce service après smoothing, avec partage des poids et admission
explicite dans Plan/Session. Le [modèle Studio du suivi](docs/studio.md#studio-following-model)
est raccordé et qualifié sur CPU Windows/Linux, avec activation explicite,
permissions et diagnostics distincts. Huit scénarios graphiques sol/vol et les
contrôles manuels du formulaire au sol sont qualifiés ; le
[pipeline CPU est mesuré et profilé](docs/studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4)
sur les deux parcours de développement, avec limites explicites des piles/PMR.
La [spline cubique naturelle](docs/kernel.md#natural-cubic-smoothing) est
sélectionnable et composable en C++ et [via les bindings C/Java](docs/build.md#natural-cubic-binding).
Ses nœuds libres peuvent bouger sous borne publique ; la réalisation physique
vérifie les raccords d'accélération et préserve les états protégés. Tests ciblés
et paquets Windows/Linux qualifiés. Ce transport exige l'ABI 4 et la reconstruction
conjointe de la bibliothèque, du JAR et des clients C/C++.

Le [premier smoothing physique](docs/kernel.md#physical-shortcuts) raccourcit les
séquences sous permission hôte, préserve les passages obligatoires et revalide
corps/dynamique/coûts. La [publication par les plans/sessions](docs/kernel.md#owner-smoothing)
est qualifiée, y compris quatre parcours natifs Ground/Volume exécutés sous
l'autorité existante. [Studio consomme le même flux](docs/studio.md#studio-smoothing),
avec permissions explicites et inspection séparée du plan, du candidat lissé
et du corps observé ; le suivi consomme ensuite ce dernier guide commun.
Le [catalogue des 126 intentions](docs/navigation.md#steering-composition) est
classé ; il ne représente pas 126 algorithmes déjà implémentés.

Le [voisinage observé](docs/kernel.md#observed-neighbors) dispose d'un snapshot
partagé, requêtes d'enveloppes sous quotas et refus sans résultats tronqués.
Le diagnostic CPU des corpus denses est conservé avec ses compromis ; l'essai
d'inlining n'a pas été retenu. Les [implémentations des familles](docs/architecture.md#séparation-des-stratégies-et-de-leur-backend--d54)
sont séparées sous `algorithms/`, avec leurs backends partagés.
Le [service privé ORCA](docs/kernel.md#orca-population) réutilise le voisinage
pour calculer une vitesse dans le modèle linéaire. Il traite les acteurs
externes par une borne de déplacement et vérifie la couverture des voisins
atteignables. Le [contrôle continu D58](docs/kernel.md#avoidance-admission)
qualifie l'admission de phases préparées sur les hôtes de test, y compris le
refus d'une trajectoire accélérée. Le [suivi par profil](docs/kernel.md#following-avoidance)
utilise un snapshot à jour à chaque frontière dans Plan et Session. Le
[premier raccord de coordination](docs/kernel.md#ordered-coordination) peut
contrôler la trajectoire contre une phase déjà appliquée si l'hôte maintient
son engagement physique. Le [permis D61](docs/kernel.md#coordination-permits)
lie cette preuve à l'application et au reçu. L'hôte de test synchronisé
qualifie le refus avant effet et le freinage différé après un passage protégé.
Une [branche de freinage préparée](docs/kernel.md#coordination-contingency)
autorise aussi un arrêt anticipé à un instant défini quand les deux
trajectoires sont compatibles avec le passage. Les acteurs externes gardent
leurs bornes de déplacement. Un [goulet avec refuge](docs/kernel.md#coordination-corridor)
est qualifié avec des créneaux explicites sur support et en volume.
Un [départ groupé synchronisé](docs/kernel.md#coordination-group) qualifie
aussi une rotation de trois corps, avec vérification continue des phases
et reçus individuels. L'[abandon et l'arrêt du groupe](docs/kernel.md#coordination-group-lifecycle)
règlent les départs restés sans effet et les interruptions à la frontière
au repos. Le choix en ligne des créneaux et le freinage anticipé du
groupe restent ouverts.

Le [banc régional natif](docs/kernel.md#regional-route-scale) exécute jusqu'à
128 fenêtres Ground ou Volume sous quotas. Le [binding régional C et Java](docs/build.md#java-regional-route)
recherche le guide et raffine chaque pas à la demande, depuis une déclaration
ou [les providers Ground et Volume](docs/build.md#java-regional-geometry). Il
[enchaîne plusieurs fenêtres](docs/build.md#java-regional-continuation)
sous la même autorité jusqu'à l'arrivée observée. Il peut aussi
[repartir d'un arrêt confirmé](docs/build.md#java-regional-restart) vers le
but initial. Le [parcours coordonné Studio](docs/studio.md#studio-regional-native-course)
enchaîne deux à huit passages Volume avec un détail partagé entre deux corps.
Le [parcours Ground](docs/studio.md#studio-regional-ground-course) exerce
les mêmes longueurs avec des appuis continus et des rasters chargés à la demande.
La [reprise après fermeture d'un passage](docs/studio.md#studio-regional-closure)
confirme les deux arrêts avant de prendre un détour en Ground ou Volume.
Le [calendrier régional simultané](docs/studio.md#studio-regional-joint-transaction)
choisit un créneau commun sous preuve de séparation et charge le détail sous quota.
Le [freinage dans ce créneau](docs/studio.md#studio-regional-joint-brake)
vérifie la séparation jusqu'aux deux arrêts, puis reprend vers les mêmes buts.
Le [scénario Volume d'attente](docs/studio.md#studio-regional-availability)
rend ses fenêtres pendant l'arrêt et reprend après la publication du détail.
Le [parcours glissant à deux corps](docs/studio.md#studio-rolling-regional-detail)
exerce la même attente entre passages au sol et en vol.
[Les créneaux partiels](docs/studio.md#studio-regional-partial-course)
font traverser un sous-groupe pendant que les autres corps tiennent
leur pose dans leur tuile courante.
Les fenêtres et le détail sont rendus après les reçus, sous un plafond commun.
Les mesures séparent la résidence des crédits de construction. Les
[bancs T176](docs/studio.md#multi-agent-qualification-baseline) posent
les limites de population, de couverture et de travail qualifiées.
La navigation très longue distance garde ses objectifs de résidence, de coût et
de précision dans ces qualifications.

## Définir avant de reconstruire

Le [cahier des charges](cahier_des_charges.md) sépare les exigences décidées et
les propositions. [L’organisation C++/Gradle](docs/architecture.md) est approuvée.
La qualification continue sur les contrats de support et de navigation ouverts.
Chaque choix technique nécessite trois sources solides et une discussion de ses
limites.
Le [banc Java](docs/build.md#java-binding-probe) compare FFM généré,
FFM manuel et JNI sur une préparation physique du kernel.
Le [premier trajet Ground en Java](docs/build.md#java-ground-execution)
utilise le corps et le monde fournis par l'hôte jusqu'à l'arrivée
ou l'arrêt observé.
La [préparation Volume en Java](docs/build.md#java-volume-preparation)
et son [exécution observée](docs/build.md#java-volume-execution) réutilisent
le propriétaire Ground et passent les contrats C/Java sur Windows et Linux x64.
Le [trajet sol–vol–sol en C et Java](docs/build.md#mixed-navigation-binding)
compose deux ports déclarés sous une seule autorité native.
Le [paquet Java local](docs/build.md#java-local-package) rassemble le JAR,
la bibliothèque native et leurs notices pour chacune de ces plateformes.

Les [règles de travail et conventions](AGENTS.md) sont regroupées en un seul fichier.
L’objectif Codex suit [la tâche courante](objectif.md) ; les réalisations sont
documentées dans [docs](docs/developpement.md). Le [backlog](remaining.md)
ne réutilise aucun ancien pourcentage.

## Matériaux conservés

- [Steering proposé par l’utilisateur](docs/edgn/steering.txt) : catalogue à
  classifier et composer, pas 126 algorithmes déjà implémentés.
- [Studio](docs/studio.md) : fenêtre, parcours observés et édition Ground/Volume
  dans l'unique module `tools/studio`. Les scénarios historiques sont dans
  les [fixtures](test/fixtures/README.md).
- [FlameGraph et outillage de profilage](tools/profiling/README.md) : versions
  épinglées et installation conservées, sans dépendance du runtime.
- [Fixtures](test/fixtures/README.md), [preuves retenues](test/benchmarks/README.md)
  et [notices tierces](third_party.md), sans qualification du nouveau produit.

L’ancien état reste dans Git, notamment au commit `0558433dc` : pas de nouvelle
copie du moteur dans une archive, un package ou un dossier de secours.
Les arbres locaux de build et références Git ne sont pas effacés par ce lot.

## Vérifier cette transition

```text
./gradlew :rgn-kernel:check
python tools/test/development.py --scope foundation
```

Sous Windows : `gradlew.bat`. Le contrat de build compile un consommateur C++20
du SDK public ; cinq contrôles structurels protègent les sources.
Aucun de ces passages ne qualifie une navigation.
Les [scopes disponibles](tools/test/DEVELOPMENT.md) sont explicites ; le nouveau
graphe Gradle/CMake suit l'organisation approuvée.
