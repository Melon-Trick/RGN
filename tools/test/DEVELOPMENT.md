# Boucle courte de développement

Le [graphe Gradle racine](../../docs/gradle_build.md) compose Engine, Java et
Studio. Les checks natifs y délèguent à ce même runner avec scopes explicites ;
ils ne remplacent pas sa sélection. L'initialisation Java ne redirige que
`:rgn-java`, pour préserver les dossiers de sortie/clean des autres modules.
Le module Java se trouve dans `modules/rgn-java` ; le runner utilise uniquement
le wrapper racine. `java-module-fixtures` sélectionne les cinq seuls consommateurs
C/C++/Studio des CSV partagés déplacés avec Java, sans lancer Gradle ou Python.

`studio-module-layout` sélectionne seulement les deux codecs/éditeurs de scène,
le catalogue de clés, les dépendances épinglées, les deux gardes d'ownership et
le lanceur headless. Il construit `rgn.editor-report` et les deux probes des
codecs. `studio-module-desktop` ajoute la compilation graphique et le seul
contrat d'entrées GUI ; il nécessite un arbre desktop existant. Ces scopes ne
déclenchent pas les campagnes de cartes, CBS ou performances. Le vrai lanceur
graphique se vérifie séparément avec
`modules/rgn-studio/tests/launcher_smoke.py --build-directory <arbre> --output <sortie>`.
Les sources Studio sont dans `modules/rgn-studio` ; les exécutables et sorties
CTest restent dans `<build>/tools/editor`.

`headless-retention` construit seulement `rgn.editor-report` et exécute le seul
CTest `editor-headless-launcher`. Ajouter ses régressions Python exactes avec
`--python-test test_headless_retention.py --python-test test_campaign_evidence.py
--python-test test_development_scopes.py`. Il ne sélectionne aucune campagne de
cartes, Java, CBS ou GUI. La dernière preuve du garde est dans
`<build>/tools/editor/headless-contracts/retained-contracts/latest.zip` ; voir
[son cycle de vie](../../docs/storage_lifecycle.md#Garde-headless-Studio).

`engine-module-package` vérifie la relocalisation du SDK : ownership des packages,
API/ABI C++/C, exports, configuration générée et shader. Il construit seulement
les bibliothèques et quatre probes nécessaires. `engine-module-consumers` ajoute
les deux seuls consommateurs directs Studio-port et Lab-agent-body. Ces scopes
ne qualifient ni les scènes Studio, ni les familles de navigation. Les sources
sont dans `modules/rgn-engine`, les sorties CMake restent sous `<build>/native`.

`motion-package-ownership` sélectionne seulement le garde lexical de frontière
Motion/CBS, après vérification incrémentale du SDK. Pour ses régressions Python,
préciser `--python-test test_motion_control_packages.py` ; ne pas lancer les
autres contrats CBS pour une correction de ce garde. Le garde vérifie les
imports, cycles et propriétaires déclarés ; il ne qualifie pas l'algorithme CBS.

Consigne utilisateur du 26 octobre : tester uniquement le composant modifié et
ses régressions directes. Choisir les scopes explicites avec `--list-scopes` et
vérifier leur sélection avec `--plan`. Le relink d'une bibliothèque partagée ne
justifie pas une campagne native/Java/Studio ou des benchmarks sans rapport avec
le changement. `auto` et `full` restent disponibles pour les campagnes complètes
explicitement demandées ; ils ne sont pas le retour court de développement.
Un passage ciblé ne qualifie que les contrats effectivement exécutés.

`nominal-support-public` construit le corpus C des headings nominaux, le transport
historique de préparation et `rgn_c` ; il exécute ces deux CTests et les deux gardes
de parité/imports Java. Le corpus partagé est
`modules/rgn-java/src/test/resources/nominal-intent-support.csv` : support nominal,
préférence ordinaire, mémoire, travail et annulation, sur trois axes/échelles et
deux stratégies. Aucun Studio, CBS, benchmark ou Java implicite. Rejouer le même
corpus FFM par `:rgn-java:nativeTest -PnativeTestMain=fr.vriege.rgn.JavaNominalIntentSupportTest`,
ou les régressions du propriétaire avec `JavaIntentPreparationTest`, dans le cache
Gradle de l'hôte et avec la bibliothèque native explicitement choisie. Pour changer
la sélection, ajouter seulement `--scope tools --python-test test_development_scopes.py`.

`service-destination` sélectionne cinq seuls contrats : navigation-service,
movement-controller, engine-driven, engine-driven-interruption et lab-physics-branch.
Il couvre la publication terminale partagée ordinaire/pilotée et la rétention
du contrôleur, sans campagne Java, Studio, CBS ou benchmarks. Les tests du
catalogue se lancent séparément par `--scope tools --python-test test_development_scopes.py`.

`service-completion` sélectionne huit seuls contrats directs : driven-motion,
driven-motion-api, engine-driven, engine-driven-interruption,
engine-composite-traffic, engine-moving-formation, engine-setup et
lab-physics-branch. Ce périmètre couvre le reçu privé de publication et son
acquittement après observation physique, les invalidations de cycle de vie et
les consommateurs directs du registre/Service. Aucun Java, Studio, benchmark
ou Python implicite ; pour changer cette sélection, ajouter seulement
`--scope tools --python-test test_development_scopes.py`.
La [preuve de sélection](../../test/benchmarks/reports/service-completion-scope-20261102/README.md)
qualifie le catalogue seulement, indépendamment des résultats natifs.

`lab-physics-branch` construit et exécute uniquement `rgn.lab-physics-branch` :
capture possédée, replay isolé, quotas et refus.
`lab-shared-scene` construit uniquement `rgn.lab-shared-scene` et sélectionne
ses cinq situations de contacts entre trois agents dans un même solveur :
face-à-face, croisement, dépassement, blocage et contact au sol. Ce témoin privé
ne livre aucun mode collectif public ; la préparation/admission interne reste
dans son périmètre qualifié. Composer avec `lab-physics-branch`
si la capture/le propriétaire physique partagé change ; cette composition
préserve les deux targets et les six contrats sans doublon. Aucun Java, Python,
Studio ou benchmark implicite. Pour modifier le catalogue, utiliser seulement
`--scope tools --python-test test_development_scopes.py`. Vérifier le plan avec
un `--path` explicite, par exemple `--path test/lab/tests/shared_scene_tests.cpp`.
`lab-physical-cohort` sélectionne seulement les cinq CTests `lab-physical-cohort-0`
à `-4`, sur le même exécutable : succès, source périmée, quota de lecture,
requête remplacée et claim dupliqué. Chaque catégorie décline six cohortes de
trois Worlds indépendants, aller/retour physiques sous un Service commun.
Composer avec `lab-physics-branch` si les propriétaires partagés du parcours
changent ; le seul nouveau test de cohorte ne nécessite pas les autres contrats.
Pour modifier ce catalogue, garder `--scope tools --python-test test_development_scopes.py`.
Ces sélections ne qualifient pas les contacts dans un World partagé et ne
lancent aucun Java/Studio/CBS/benchmark implicite.
`lab-ground-body` construit son seul consommateur privé et sélectionne cinq
CTests : sphère, capsule fine, capsule large, masse/amortissement et gravité
oblique constante. Chaque catégorie décline trois échelles, avec les vrais
modes typés linear/cubicHermite/gradientDescentNaturalSpline. Les configurations
sont choisies avant création du World ; aucune mutation après publication
n’est qualifiée par cette matrice. Les fichiers de trace sont écrasés dans
leur emplacement de test explicite. Modifier la fixture partagée demande aussi
`lab-physics-branch` et `lab-terminal-profile`, sans autre backend/Studio/Java.
`lab-terminal-profile` ajoute séparément les deux anciens refus physiques :
`lab-terminal-linear` et `lab-terminal-natural`, même exécutable et CLI,
8 pas d’approche/64 de repos, budgets inchangés. Ground doit être activé.
Les sorties explicitement choisies sont écrasées à leur emplacement de test,
sans créer un historique à chaque passage. Composer les deux scopes pour
changer le préparateur ; le scope terminal seul couvre ses deux régressions.
Pour changer cette sélection, ajouter seulement `--scope tools --python-test
test_development_scopes.py` ; aucune campagne Studio/Java ou autre backend.
Il couvre aussi le sélecteur privé d’intention :15 variantes/cinq catégories
(corps, différé, exception, capacité indisponible, requête invalide). Si
`driven_step.h` ou `navigation_driven_motion.cpp` est modifié, utiliser
`--scope driven-intent-selection` : seulement `driven-motion`, `driven-motion-api`,
`movement-controller` et `lab-physics-branch`, sans Java/Python implicite.
Le différé précède le fit et doit restaurer le suivi sans modèle ni origine.
`--scope driven-preparation` couvre les deux contrats privés partagés de
`control/preparation` et leurs consommateurs directs : huit cibles et seize
CTests, dont Engine, service, cinq corps Ground et cinq scènes partagées Lab.
Il exige un arbre configuré avec Lab ; aucun Java/Python implicite.
Pour modifier cette sélection, ajouter uniquement `--scope tools --python-test
test_development_scopes.py` ; ne pas relancer les contrats natifs pour ce seul JSON.
Il inclut les parcours Ground privés : deux allers-retours, un ancien refus,
24 refus d’horizon sur source mobile,12 arrivées déjà au repos et24 arrêts
physiques avec52/72 pas disponibles. Les64 pas neutres explicites sont le
maximum de prévision de repos pour l’exécution ; le diagnostic historique garde
son horizon exact. La durée sélectionnée est certifiée entièrement, avec les
mêmes propriétés finales et sans élargir le plafond de la jambe. Pour le rejeu
explicite de la fixture affectée : `rgn.lab-physics-branch --ground-terminal-journey
<sortie> <smoothing-id> <case-index> <barrier> <neutral-steps> <approach-steps>`.
Les deux derniers paramètres sont obligatoires ; aucun défaut public ajouté.
Pour observer un parcours incomplet : `--ground-progress-journey` prend les mêmes
six paramètres explicites. Au plafond seulement, il prépare Native et une grille
finie sur la même capture, restaure le suivi et ne les applique jamais. Son coût
est conservé dans le ledger de la jambe ; aucune permission ni arrivée n’en découle.
Les deux anciennes entrées restent inchangées. Le seul CTest couvre aussi15 cas
d’observation (trois échelles/cinq catégories) : succès, sortie en échec avec/sans
exceptions, crédits épuisés, mémoire refusée et horloge invalide. Aucun rejeu
Java/Studio n’est nécessaire pour modifier ces seuls helpers privés.
L’entrée historique `--ground-attempt` garde son comportement.

Pour les arbres WSL réutilisés, choisir une fois un `RGN_LAB_TEST_OUTPUT_ROOT`
sous `/tmp` indépendant du scratch d’un lot, puis conserver ce réglage local
entre lots. Attendre la fin effective de CMake avant de lancer le baseline ;
vérifier ses outils en cache et le chemin appliqué. Copier/compacter les
rapports clos avant la sortie du processus WSL ; retirer seulement les familles
possédées vérifiées, sans nettoyer l’arbre CMake ni les autres sorties. Le
[lot du port de scène](../../test/benchmarks/reports/jolt-collective-scene-owner-20261102/README.md)
qualifie cette pratique ; elle n’ajoute aucun writer SDK.

Si le contexte backend commun
est modifié, ajouter ses seuls consommateurs directs `lab-agent-body`,
`lab-update-observation`, `lab-physics-admission`, `lab-ground-physics`.
Pour une modification de sélection, ajouter `--scope tools --python-test
test_development_scopes.py` : 14 tests dans la cohorte du 31 octobre, pas toute
la suite Python. Réutiliser l'arbre configuré ; aucune campagne Java/Studio,
Recast ou benchmark implicite. Ces passages ne livrent pas un mode physique SDK.
Le même contrat de branche couvre aussi l’admission des ressources du worker :
octets déclarés/instances/threads, baux et refus avant backend, partage du terrain
et réponse réelle avec zéro/un thread créé. Il couvre maintenant aussi le
read-set physique possédé : source courante, mutations, identité réutilisée,
observation/version et horloge/quota ; le témoin de confidentialité compile
séparément avec les mêmes arguments natifs. Conserver les quatre consommateurs
directs seulement si `JoltPhysicsContext` ou le cycle de vie World est modifié ; la seule politique de
ressources ou sa fixture se valide par `lab-physics-branch` seul.

La tentative privée `physics/world_attempt.h/.cpp` se vérifie par
`lab-physics-branch` et `lab-physics-admission` : vraie autorité World, application
unique, refus et reçus/exception après le vrai Update. Ce second contrat réutilise
son wrapper de faute existant ; aucune instrumentation du Lab distribué.
Après une modification de sa seule fixture, garder `lab-physics-admission` seul.
Les cinq contrats restent nécessaires si World ou le contexte partagé change.

Pour une modification du pas piloté partagé ou de son point d’injection privé,
`--scope driven-body --scope lab-physics-branch` rejoue les six seuls consommateurs
directs natifs/C/Engine et la branche physique. Pour la seule fixture Lab ou son
offset, garder `lab-physics-branch` seul. Le port `motion/control/driven_step.h`
possède un pas sans anticipation récursive ; le caller possède son preview et
l’admission supérieure. Aucun Python, Java, Studio ou benchmark implicite.

`motion-driver-evaluation` sélectionne seulement `motion-model-api` et
`driven-motion` : adapter de rollout, ajustement, travail et refus.
Le noyau de recherche couvre aussi quatre familles de42 cas non finis
(frontière, axe, overflow des coefficients et refus infini), sept actuateurs,
deux signes et sweeps1/2/4. Le rouge et un changement du seul témoin se valident
par `motion-model-api` seul ; aucun relink n’impose de rejouer les autres scopes.
La porte native précède maintenant toute politique supplémentaire : six refus
sur deux rollouts dans `motion-model-api`, sans rappel ni remboursement. Les
cinq catégories du filtre de support (12 cas chacune) sont dans `driven-motion`.
Son entrée privée `--legacy-contracts-only` conserve la charge historique pour
le profilage ; `--recast-support <test/fixtures/recast-v1.6.0>` vérifie les candidats
sur trois meshes, deux snapshots et les deux sens, sans promettre un trajet
physique complet. Ces entrées ciblées ne déclenchent aucune campagne générale.
Cela couvre aussi `IMotionDriverConstraint` : parité/non-affaiblissement12,
contrainte spatiale18, refus4, scores invalides6 et exceptions/quota6 dans
`motion-model-api`. Ajouter le seul `lab-physics-branch` quand le driver partagé
est extrait ; un changement du seul témoin de politique reste limité au modèle.
 Pour le
seul témoin de modèle ou de substitution, `motion-model-api` construit et
exécute uniquement ce contrat. Ajouter `--scope tools --python-test
test_development_scopes.py` pour les seules régressions des scopes. Aucun
Java, Lab, Studio, Engine général ou benchmark implicite ; le relink de la
bibliothèque ne justifie pas d’élargir la sélection.

`studio-driven-receipt` sélectionne sept seuls contrats : dynamique, parcours
composés, publication d'acteur/groupe, admission, enregistrement et catalogue des
clés. Aucun Java, Lab, Recast, benchmark ou passage GUI implicite. Pour une
modification du seul témoin de parcours, `studio-driven-receipt-journeys` construit
et exécute uniquement `editor-composed-dynamics`. Ajouter `--scope tools
--python-test test_development_scopes.py` pour les seules régressions de sélection.
Les deux scopes réutilisent l'arbre Studio configuré et ses sorties.

`java-driven-receipt` construit seulement la sonde de layout et exécute les
trois gardes de layout/parité/imports Java. Ajouter `--scope tools --python-test
test_development_scopes.py` pour les seules régressions du nouveau scope.
Exécuter séparément `:rgn-java:nativeTest
-PnativeTestMain=fr.vriege.rgn.JavaDrivenReceiptTest` avec les sorties Gradle
existantes de l'OS : cinq origines, anciens résultats, refus et callbacks.
`JavaDrivenReceiptOldAbiTest` est un main optionnel dans une JVM distincte,
uniquement avec une vraie bibliothèque1.140 conservée ; il doit constater le
refus du chargeur avant liaison. Ne pas le lancer avec la bibliothèque courante.
Aucune campagne Studio, Lab, benchmark ou suite Java complète implicite.

`driven-receipt-abi` sélectionne seulement le port C piloté, sonde de layout,
signatures, ancien préfixe ABI1.7 et exports. Aucun producteur natif isolé, Studio,
Lab ou benchmark n’est lancé. Le main Gradle `fr.vriege.rgn.JavaDrivenReceiptAbiTest`
vérifie séparément le catalogue Java et le parcours piloté historique, avec
`nativeTest -PnativeTestMain=...` et les sorties Gradle de l’OS existantes ; cela
ne qualifie que ce parcours minimal ; utiliser le main `JavaDrivenReceiptTest`
pour l'API Java publique du reçu. Pour le scope,
ajouter uniquement `--scope tools --python-test test_development_scopes.py`.

`moving-formation-api` construit et exécute seulement les deux ports C de formation
mobile, historique et corpus de progression partagé. Aucun Java/Studio, Lab ou
benchmark implicite. Le main ciblé `fr.vriege.rgn.JavaMovingFormationTest` se lance
séparément avec `:rgn-java:nativeTest -PnativeTestMain=...`, en réutilisant les
sorties Gradle de l'OS ; il conserve les anciens consommateurs de formation Java.
Pour la sélection, ajouter uniquement `--scope tools --python-test test_development_scopes.py`.

`driven-work` sélectionne seulement le mouvement piloté natif et son port C :
comptage des évaluations réellement effectuées, refus sans mouvement applicable,
attentes sans modèle et prévalidation. Combiner `driven-provenance` pour vérifier
les trois consommateurs Engine directs ; aucun Java, Lab ou Studio implicite.

`driven-provenance` sélectionne seulement les trois contrats Engine de mouvement
piloté, interruption et trafic composite. Il qualifie le certificat fourni par
le propriétaire du pas, sans ajouter modèle isolé, C/Java, Lab ou Studio. Le seul
module Python `test_development_scopes.py` contrôle l’ajout du scope, séparément
avec `--scope tools --python-test test_development_scopes.py`.

`driven-engine-origin` sélectionne ces trois consommateurs Engine, la publication
asynchrone et le port C du mouvement piloté. Il qualifie le reçu à travers les
portes de la façade ; aucun Lab, Java, Studio ou benchmark n'est sélectionné.

`driven-body` sélectionne les cinq consommateurs directs du calcul de corps
piloté : mouvement natif, port C, Engine, interruption et trafic composite.
Il n'ajoute ni Java, ni benchmark, ni les autres familles de prédiction.
Combiner `lab-agent-body` seulement quand les contrats physiques de parking
et d'actionnement sont concernés. Le scope ne qualifie pas la dynamique de
contact du backend hôte ou une capacité générale de parking.

Pour les outils Python, ajouter `--python-test test_development.py` à un scope
Python explicite, par exemple `--scope tools`, et répéter l’option pour ses seuls
consommateurs directs. Fournir le nom exact d’un fichier sous `tools/test`, sans
chemin ni wildcard. Le runner charge ce module directement : aucune découverte
récursive de packages portant un autre test ou le même basename. Les fichiers
sont exécutés dans l’ordre demandé et consignés dans `python_tests` et leurs
stages distincts ; un échec ne déclenche ni autre suite ni retry. Une sortie sans
compte unittest ou avec zéro test ne qualifie pas la sélection. Les skips restent
visibles dans les logs, sans prouver le comportement ignoré.

Pour le seul stockage de publication Gradle, utiliser `--scope tools
--python-test test_publication_storage.py --path buildSrc
--path modules/rgn-java/build.gradle.kts`. Ce test appelle uniquement
`:buildSrc:publicationContractTest`, avec JDK25 et le wrapper existant ; aucun
build SDK natif, `check` Java ou FFM n'en découle. La publication réelle se
qualifie ensuite avec `:rgn-java:verifyPublication` et les sorties Java déjà choisies.
L’option exige des scopes explicites compatibles et leur admission précède tout
inventaire Git. Les autres scopes demandés conservent leurs propres contrôles.
Sans cette option, la découverte Python complète existante reste inchangée pour
les campagnes globales explicitement demandées.

```sh
python tools/test/development.py --scope tools --python-test test_native_include_architecture.py --python-test test_native_source_inventory.py --path modules/rgn-engine/cmake/include_resolution.cmake --jobs 2
```

`ground-route-anchors` sélectionne seulement `rgn.ground-straight-capacity`
et `rgn.ground-path-support` : fidélité des ancres, capacités et support Ground.
Le filtre `rgn.ground-straight-capacity --near-anchors-only` conserve les 1 296
requêtes de points voisins pour une sonde mémoire, sans relancer les anciennes
routes. Ajouter les consommateurs de trajectoires/actions/physique seulement
si le changement les affecte ; aucun passage Java/Studio général n’en découle.

`kinematic-progress` construit et exécute seulement `rgn.kinematic-position` :
composantes perdues, sous-débordement et milieux binaires. Ajouter seulement
les consommateurs directs nécessaires lors d'un changement du helper ; sa
revue et son Memcheck ne qualifient pas le contact physique.

`vector-norm` sélectionne le seul noyau `rgn.vector-norm`, sans provider/Engine :
normes et directions sur toutes les puissances binary32, vecteurs mixtes, normes
débordantes, seuils utilisateur/zéro et conservation des bits ordinaires.
Ajouter les seuls consommateurs de suivi ou physiques affectés par le défaut
observé ; le relink du SDK ne demande pas une campagne Java/Studio globale.

`discrete-frontier` conserve les parcours historiques et les nouvelles réponses
filtrées ; `rgn.controller-frontier --filtered-step-only` limite une sonde mémoire
aux 120 nouveaux cas de représentation/refus/bornes, sans relancer ses anciens
parcours. Ce filtre ne qualifie pas à lui seul la continuation historique ou Jolt.
Le même exécutable accepte `--seam-only` pour le témoin de réponse hôte :72
configurations,36 blocages conservés, retour1 attendu comme limite ouverte.
Ce témoin rouge est distinct du CTest normal ; ne pas le présenter comme un
passage ni modifier les assertions historiques. [Contrat et essais retirés](../../test/benchmarks/reports/ground-seam-contract-20261029/README.md).

Pour l'hôte physique Lab partagé, `lab-ground-physics` sélectionne uniquement
le contrat Engine Ground/Jolt ; `lab-world-regression` ajoute son seul consommateur
historique `procedural_hills`. Aucun test Java, Studio, benchmark ou autre scène
Lab n'est ajouté. Les parcours plats/repos/réveil ne qualifient pas la variante
de coin avec obstacle, conservée en reproduction rouge séparée. Le cache CMake
`RGN_LAB_TEST_OUTPUT_ROOT` permet de posséder les sorties et d'utiliser `/tmp`
pour une campagne WSL, sans copier le SDK ni changer de toolchain.
Le driver du contrat accepte `--barrier [smoothing-id]` sur une sortie explicite :
0 conserve le témoin linéaire, 7/8 comparent les préparateurs de polyligne natifs.
Leur retour non nul conserve les cas refusés, même si les autres parcours arrivent.
La campagne d’une seule fixture ne qualifie pas les autres modes, Studio ou Java.

`lab-agent-body` sélectionne seulement le contrat des entrées et corps physiques
Lab : 75 refus non finis sur les25 scalaires flottants directs, neuf refus sur les
trois composantes de gravité et20 bornes finies,
sphères/capsules, contacts, sommeil/réveil et maintien.
Il couvre aussi320 cas de préparation pure du servo : points fixes, inversion
libre, plafond isotrope, masse et refus typés, sans appliquer de force pendant
cette partie. Le helper et le reçu sont dans `test/lab/include/rgn/test_lab/physics` ;
la façade World reste l’unique propriétaire de l’avance physique.
Le même contrat contient les cinq catégories d’entrées World : mutations des
réglages, terrain réaffecté, sources temporaires et transferts, refus précoce/mesh,
remplacement réussi. Pour modifier ces propriétaires, ajouter leurs seuls
consommateurs physiques directs et `jolt-runtime`. `studio-terrain-inputs`
sélectionne le seul `editor-scene-edit`, dont `Document.generate()` consomme
Terrain ; le test de primitives `editor-scene-geometry` ne couvre pas ce chemin.
`studio-box-geometry` sélectionne séparément ce seul test de primitives pour
les changements du helper de boîtes partagé. Le contrat corporel Lab inclut
aussi cinq catégories de frontières numériques : lattice/étendue, poids,
boîtes dérivées, lookup et admission des cibles d’obstacle. Les trois catégories de masse physique vérifient aussi les refus initiaux,
les remplacements sans perte du monde précédent et les inverses représentables ;
la masse maximale conserve son refus de force selon le pas demandé. Trois catégories
de bornes agent/obstacle vérifient aussi les refus initiaux, les remplacements
conservant le monde précédent et les cibles mobiles finies aux bornes non représentables.
Le contrat inclut aussi trois catégories d’observation d’actuation : valeurs/ownership,
réponse libre avec paramètres réellement lus et contre-exemples aux contacts.
Ces derniers restent une limite du modèle libre. Trois catégories de lecture géométrique
qualifient aussi les refus de requête, sol/murs/plafond contre les contacts
spéculatifs, puis sommeil et source remplacée. La lecture ne crée pas de support
physique ; les précisions sont explicites. Le témoin d’échec Ground la consomme
sans changer les commandes ou transformer un refus en passage. Une extraction
Terrain seule ne demande pas de rejouer les témoins Update/admission ou Jolt.

Le même scope `lab-agent-body` couvre les cinq frontières de parking/réveil :
opt-in absent avec exception du modèle et rollback, capture native sans pas
modèle, repos effectivement observé, réveil par petite consigne et équilibre
libre compensé restant actif. Dix-huit variantes par catégorie, sphère/capsule,
trois échelles et trois intervalles ; les contrôles retenus ne sont pas une
implémentation de parking. Une modification de cette seule fixture demande
ce seul scope ; aucun contrat Ground, Engine/C/Java ou Studio ne s’en déduit.

La configuration d’actuation possède aussi quatre catégories : défauts historiques,
18 choix/72 pas libres,15 refus d’entrée/intervalle et cinq réponses numériques
refusées avant Update,15 transferts/mutations/remplacements. `lab-physics-admission`
compose le lecteur (18 choix/17 refus) et quatre parcours : deux arrivées, clamp
nul gardant son horizon2400 et réponse débordante sans update. Choisir seulement
ce scope quand sa fixture change. Le module Python `test_configuration_catalog.py`
vérifie aussi les49 identités de champs du format Lab ; aucun test Java/Studio
supplémentaire ne découle des constantes générées seules.

Pour une modification de leur construction, ajouter uniquement les deux
consommateurs directs `lab-ground-physics` et `lab-world-regression` ci-dessus.
Les corps réels conservent le plafond cumulatif du scénario fourni ; ces tests
ne qualifient pas les chemins Engine d’autres corps ou la dynamique nette.

`jolt-runtime` sélectionne uniquement le cycle de vie partagé Jolt : baux
concurrents, ordres de destruction, transferts de World, coexistence Lab/Studio,
Factory externe, callbacks d’allocation et refus d’une paire incomplète.
Les parties Lab/Studio sont compilées seulement si leurs propriétaires existent
dans le build configuré. Ajouter leurs consommateurs physiques directs seulement
quand la composition de ces propriétaires change ; une correction du seul test
de bail ne demande pas de rejouer les scènes. [Contrat](../../test/runtime/jolt/README.md).

`lab-update-observation` sélectionne seulement le témoin du vrai update Jolt et
des retours d’erreur après cette avance :288 variantes,252 échecs tardifs,
576 refus avant backend, observation corporelle indépendante. Le wrapping reste
dans le seul test GNU/Itanium64 avec Jolt statique ; autres configurations sont
explicitement skipped. Pour changer le producteur physique, ajouter uniquement
`lab-agent-body`, `lab-ground-physics` et `lab-world-regression`. Après modification
du seul témoin/câblage, rejouer ce seul contrat et sa revue ; le catalogue de
scopes utilise le seul `--python-test test_development_scopes.py` sous `tools`.
Les flags injectés ne prouvent pas l’épuisement réel des caches. La consommation
du temps/refus dans LabRunner appartient au contrat composé ci-dessous. [Preuves et limites](../../test/benchmarks/reports/lab-update-observation-20261029/README.md).

`lab-physics-admission` appelle le même `runLab` que le CLI, via `rgn_lab_runner`,
avec le témoin Jolt de `tests/support`. Le parcours normal vérifie un update réel
par pas déclaré jusqu’au rapport terminal. Le test est soumis à la même capacité
de wrapping que `lab-update-observation`. Les14 parcours de refus composés vérifient
phase/temps, état final fini, dernière frame et événement, dont un intervalle
terminé sans déplacement visible et un refus préalable sans Update. Les591 pas
du parcours normal restent vérifiés. Après changement du seul test, rejouer
ce seul contrat et sa revue ; après changement de PhysicsWorld, ajouter ses
quatre consommateurs directs listés ci-dessus. [Preuves et limites](../../test/benchmarks/reports/lab-step-receipt-20261029/README.md).

Pour la seule admission/publication des observations d'acteurs Studio, choisir
`actor-publication-contract` : `editor-actor-frame` et `editor-actor-motion`,
sans Runner, Jolt, Java ou campagne de benchmarks. Ces deux contrats consomment
le même propriétaire `actors/runtime/motion_publication.cpp`, via les ports
`ILocalAvoidance`/`IPhysicalAvoidance`. Ils vérifient aussi les refus de métadonnées
natives avant synchronisation, sans certifier collisions, contacts ou limites
dynamiques. Ajouter les consommateurs Runner uniquement si la modification
porte sur leur orchestration ou leurs propositions. Le scope
`studio-publication-producers` sélectionne seulement `editor-action-reservations`
et `editor-composed-dynamics` : parcours Runner existants de réservation,
freinage/reprise, formations, trafic et modèles véhicule, avec contrôles des
observations publiées pendant les actions aussi. Il ne sélectionne pas la suite
Studio entière ; modèle de mouvement et balayages ne prouvent pas des contacts
physiques simulés.

Pour la provenance des documents Studio, `studio-document-source` sélectionne
seulement continuation d'action, édition de scène, jobs et les deux familles
d'intents asynchrones. `studio-document-source-windows` ajoute la publication
applicative ImGui. Une identité de document partagée par les snapshots complète
la révision ; elle n'est pas un hachage du contenu. Toute édition publique de
géométrie/configuration doit toujours avancer la révision. Les sorties d'intents
sont volumineuses : mesurer puis compresser/vérifier sur place avant copie,
sans créer de SDK supplémentaire. Aucun benchmark ou test Java n'est sélectionné.

Pour l'adaptateur corporel Studio, `studio-body-contact` exécute seulement les
requêtes géométriques ; `studio-body-support` ajoute leur consommateur de support
retenu. `studio-body-contact-consumers` ajoute le consommateur historique de
rapports/Recast : son résultat ne se déduit pas des deux premiers contrats.
Le [refus historique et les corrections de suivi](../../test/benchmarks/reports/tracking-curvature-capture-20261028/README.md)
gardent leurs preuves et leurs limites. Les balayages de formes
rigides ne qualifient ni une réponse aux contacts ni la physique d'un hôte.
Les [entrées invalides](../../test/benchmarks/reports/body-query-inputs-20261028/README.md)
sont couvertes par les seuls contacts puis support : positions non finies et
calculs non représentables sont refusés avant collision, sans nouvelle campagne
Recast ou Java.

Pour la représentation corporelle, `studio-actor-body` sélectionne seulement
la géométrie et ses refus de données. `studio-body-shape-consumers` compose ce
contrat avec les seuls contacts et trafic ; `studio-body-shape-ui` ajoute la
sélection ImGui sous Windows. Les bornes dépendent de l'identité du corps et
enferment la primitive native ainsi que son maillage. Ces scopes ne lancent
ni les rapports Recast, ni Java, ni une campagne Studio générale.

Les façades Runner/trajectoire/support conservent la collision opaque ; les
consommateurs de requêtes et le point de composition incluent son contrat
complet eux-mêmes. Pour cette frontière de headers, composer seulement
`studio-body-support` et, sous Windows, `studio-body-shape-ui` ; les probes de
compilation et graphes Ninja sont conservés dans les [preuves ciblées](../../test/benchmarks/reports/collision-header-boundary-20261028/README.md).

`tracking-response` sélectionne seulement les nouvelles régressions de borne de
courbure future et de capture terminale exacte, avec variantes de repère/échelle,
sens, cadence et famille de courbe. Ajouter `tracking-preference` pour leurs
consommateurs directs ; `studio-route-trace` conserve les 32 parcours Recast,
leurs assertions et leur plafond initial, y compris les refus attendus.

`tracking-preference` cible seulement les huit contrats du contrôleur/producteur :
préférences et enveloppes, follower, contrôleur, frontière et quatre familles de
look-ahead. `studio-route-trace` rejoue seulement le corpus Recast ordinaire du
test de rapports, avec commandes et observations CSV après chaque pas publié.
Il conserve les assertions et les 1 800 pas originaux : son arrivée incomplète
reste un échec, pas une qualification physique. Les autres modes de rapports ne
créent pas ces CSV. Aucune seconde exécution du contrôleur pour instrumenter.

Avec des scopes explicites, répéter `--path <chemin-relatif>` pour limiter aussi
l'inventaire Git et `diff --check` aux fichiers/répertoires du composant travaillé,
y compris ses nouveaux headers et régressions. Exemple :
`--scope path-tracking --path modules/rgn-engine/src/motion/following --path modules/rgn-engine/tests/path_following_tests.cpp`.
Les chemins sont littéraux, sans glob ni sortie du dépôt. Le rapport marque
`change_inventory=declared-paths` et retient la liste déclarée ; il ne qualifie
pas les modifications hors de cette liste. Cette option ne sélectionne aucun
test : les scopes et leurs gardes restent obligatoires. Sans `--path`, l'inventaire
global reste inchangé ; `auto` exige cet inventaire global. Le timeout s'applique
aussi aux commandes Git préparatoires, sans retry ni cache persistant ajouté.
L’inventaire et le contrôle de whitespace utilisent `diff.autoRefreshIndex=false`
pour chaque commande : un écart de stat ne déclenche plus un rafraîchissement
écrivant l’index et lisant les archives hors périmètre. La comparaison réelle
des fichiers sélectionnés reste active, y compris suppression, rename et
whitespace ; aucune configuration Git du dépôt/utilisateur n’est modifiée.
La lecture de l’index et les métadonnées Git restent nécessaires : une portée
déclarée ne promet pas un temps total proportionnel à ses seuls fichiers.

Depuis la racine, avec Python et JDK 25, réutiliser un arbre CMake déjà configuré :

```sh
python tools/test/development.py --scope actions
python tools/test/development.py --scope bindings
python tools/test/development.py --scope framework
python tools/test/development.py --scope binary32-plane
python tools/test/development.py --scope controller-lookahead
python tools/test/development.py --scope path-tracking
python tools/test/development.py --scope ground-build
python tools/test/development.py --scope float-lattice
python tools/test/development.py --scope incremental
python tools/test/development.py --scope compute-core
python tools/test/development.py --scope formations
python tools/test/development.py --scope coordination
python tools/test/development.py --scope editor-intents
python tools/test/development.py --scope editor-architecture
python tools/test/development.py --scope editor-serialization
python tools/test/development.py --scope editor-actors
python tools/test/development.py --scope full
```

Le scope `bindings` inclut aussi `c-api-test-check` : le contrat de diagnostic C
partagé, avec texte brut, ligne appelante et sélection de stream évaluée une fois.
Son exécutable ne lie que le runtime C.

Le scope `ground-build` regroupe préparation, rasterisation, érosion, partitions,
capacités/stockage, coordonnées, sorties bornées et admission Ground/Engine ;
il inclut la construction numérique des intersections avec oracle rationnel.
Ajouter `--scope bindings --publication` compose les ports et Gradle/FFM dans
un seul graphe, sans reconstruire un second SDK ou compiler Java deux fois.

Le scope `ground-reserved-inputs` vérifie seulement les 17 contrats du lecteur
d'observations figées ; il ne construit aucun monde. `ground-reserved-pinned`
rejoue les 96 observations Ground conservées et les trois consommateurs corpus
historiques du même exécutable. Choisir `--jobs 1` pour cette campagne coûteuse :
un ancien cas links a dépassé 600 s en concurrence, puis passé seul sous le
même plafond. Ne pas déduire une arrivée d'un compteur de routes trouvées.
Ces observations d'octobre ne reconstituent pas les poses exactes de septembre ;
voir les [preuves et limites](../../test/benchmarks/reports/reserved-pinned-20261028/README.md).

Le scope `ground-landing-publication` sélectionne uniquement la chaîne de saut
Ground et son contrat de réception après publication. Ils partagent la fixture
`modules/rgn-engine/tests/include/rgn_test/ground_jump/fixture.h` : préparation, vol hôte,
contact, acquittement et suite de route. Cinq catégories couvrent publication
refusée/remplacée, acquittement en attente et priorité des refus physiques.
Ce scope ne sélectionne ni Java/Studio ni benchmarks et ne certifie pas une
physique de contact arbitraire ou un corps non sphérique.
Les adaptateurs provider emprunté et région possédée par Engine partagent la
même matrice ; le second passe par `replaceGround` et son invalidation.
Le scope `engine-execution-recovery` cible seulement les consommateurs Engine
de suivi/action, d'interruption physique et de récupération asynchrone. Le composer avec le précédent
lorsque la décision commune de replanification après exécution change.

Pour le seul contrat de composition d'actions, `action-composition` sélectionne
uniquement `rgn.engine-action-execution`. Sa fixture partagée rejoue Service et
Engine : trois providers, deux actions, aller/retour, transition sans déplacement,
annulation, remplacement et refus de requête avec récupération explicite.
L'hôte cinématique observe une trajectoire analytique et acquitte explicitement
la réception ; ce scope ne certifie pas les contacts physiques, C/Java ou Studio.

Les deux modes `ground-jump-*-terminal-notifications` couvrent 240 situations par
adaptateur : refus de support, mauvais plancher, cancellation et échec en vol,
avec notification avant/après l'état terminal. L'interruption physique suit le
contrat modèle existant de freinage/repos ; elle ne s'acquitte pas comme un saut
hôte. La fixture modèle conserve ses parcours complets de récupération explicite.

Le scope `ground-replacement-ports` sélectionne six seuls contrats C/ABI :
remplacement monolithique, chaîne de saut C historique, sonde de layout, ancien
layout/consommateur et exports. Son flag Java est désactivé : lancer le main
`fr.vriege.rgn.JavaGroundReplacementTest` via `nativeTest -PnativeTestMain=...`
dans le build Gradle de l'OS. Ce main vérifie le layout complet, les cinq catégories
de remplacement puis la chaîne de saut Java historique ; il ne lance pas la suite globale.

Le scope `ground-action-ports` sélectionne seulement les trois consommateurs C
de la fixture de saut partagée : parcours historique, publication possédée et
notifications terminales. Le main Java correspondant est
`fr.vriege.rgn.JavaGroundActionPublicationTest`, à lancer seul via
`nativeTest -PnativeTestMain=...` dans le build Gradle de l'OS. Il rejoue aussi
le parcours historique Java, sans lancer la suite globale. Les matrices utilisent
le remplacement monolithique natif ; elles ne qualifient pas un provider emprunté
reconstructible, les modèles physiques ou Studio. Le refus de publication est un
quota public de triangles insuffisant, également transmissible par Java.

Le scope `binary32-plane` vérifie la construction numérique privée et son oracle
rationnel, puis rejoue les contrats framework, arrondi affine et position
cinématique. Ces cibles kernel ne lient aucun provider Ground ni Engine ;
ce scope ne qualifie pas le raccordement de la rasterisation.

Le scope `studio-action-settings` cible les réglages hôtes des actions Studio :
préparation/exécution, continuation, codec acteur, réservations d'actions et modèles,
plus les trois gardes du schéma et des clés. Il ne lance ni Java ni benchmarks.
Le scope `studio-action-controls` ajoute seulement le contrôle ImGui de ces réglages
et le build graphique existant ; il requiert `RGN_BUILD_EDITOR=ON` et ne se lance
pas dans le build Linux headless. Les contrôles ne certifient pas les contacts physiques.

Le scope `studio-continuation-validity` cible quatre seuls consommateurs Studio :
observations/admission des acteurs, continuation d'actions, jobs de scène et modèles.
Il vérifie les captures périmées et les continuations fraîches, sans Java, GUI ou
benchmark. Sous Windows avec le build graphique existant, composer
`studio-continuation-publication` pour le seul contrat `editor-input` : publication
réelle via `Application::pollJob`, sans ouvrir une fenêtre, et reconstruction du
binaire modifié. Ce second scope requiert `RGN_BUILD_EDITOR=ON` ; ne pas le lancer
dans l'arbre Linux headless. Ces parcours ne qualifient pas une physique de contact
arbitraire ni toutes les interactions graphiques.

Le scope `controller-lookahead` construit uniquement la matrice native de parcours
physiques retenus : virages serrés, faibles vitesses, deux arrêts/reprises,
sens/repères/échelles et deux cadences. Support balayé avec rayon, dérivées réelles,
source conservée et arrivée au repos sont vérifiés, sans fallback de fitting.
Les quatre familles (linéaire, Hermite, Catmull et naturelle) ont chacune leur
cas CTest de 96 parcours, avec le même plafond de 180 secondes par cas.
Le cas linéaire vérifie aussi192 préférences déjà mobiles : deux échelles, deux plans,
deux cadences, deux densités, deux sens, deux contraintes d’orientation et trois écarts ULP.
Le probe `rgn.controller-lookahead --preparation-only` isole ces préférences ;
il ne remplace pas les parcours physiques du CTest par défaut.
Ce contrat ne qualifie pas les actions, mutations du monde ou contacts hôtes.

Le scope `trajectory-prefix` cible le certificat de préfixe ajusté, ses refus
numériques/topologiques et les parcours du contrôleur sur un petit repli,
avec la lecture de position partagée. Il ne construit ni carte ni Studio/Java.
Composer `--scope path-tracking --scope discrete-frontier --scope controller-lookahead`
pour les consommateurs directs lors d'une modification du guidage commun.

Le scope `path-tracking` cible uniquement le follower et son consommateur contrôleur.
Il vérifie la préparation géométrique, les bornes d'approche produites au même
endroit et les régressions directes de suivi ; aucune campagne Studio/Java ou
de benchmark sans lien n'est déclenchée.

Le scope `discrete-frontier` isole le passage d'un virage retenu par le support :
borne d'approche après avance du curseur, copie/remplacement et rollback du
contrôleur, puis feuille Ground capturée avec ses métadonnées d'origine.
Il varie échelle, orientation, translation, doublons et politiques de prévision.
Ce retour ciblé ne reconstruit pas les cartes et ne qualifie pas les actions ;
composer `--scope path-tracking` rejoue les deux consommateurs historiques.

Le scope `compute-core` construit les deux consommateurs natifs du calcul batch
et vérifie le contrat CPU ainsi que les cartes Recast dungeon/undulating, sans
construire Studio. Ces trois contrats sont communs aux builds avec ou sans
Vulkan ; ils ne sélectionnent pas un GPU implicitement. Composer `--scope bindings --publication` pour les ports et FFM dans le même graphe. Le scope `compute-gpu`
conserve ses consommateurs GPU/Studio et exige la configuration Vulkan et le
matériel correspondants ; un refus matériel ne devient pas un passage.

Le scope `multi-domain-cost` vérifie le coût des routes, les estimations
structurellement dominées et les contrats multidomaines/publication historiques.
Les providers de fixture déclinent Ground/Volume/Surface sans algorithme natif
recopié ; les requêtes partielles, ordres et refus conservent leurs contrats.
Composer `--scope query-execution --scope bindings --publication` pour qualifier
les consommateurs et ports ; ce retour court seul ne valide pas les benchmarks.

Le catalogue est consultable sans Git, compilation ni JDK. Le filtre recherche
les noms de scopes, cibles et contrats CTest ; `--plan` expose la sélection exacte :

```sh
python tools/test/development.py --list-scopes
python tools/test/development.py --list-scopes cohort
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --plan
```

Répéter `--scope` compose plusieurs parcours : une compilation de l'union des
cibles, un lancement CTest de l'union des contrats, puis au plus un graphe Gradle
et une suite Python. Les doublons sont retirés dans l'ordre de la demande ; tous
les contrats et interrupteurs Java/Python sont conservés. `full` impose toujours
la compilation et les tests complets. `auto` doit rester seul et conserve sa
sélection prudente. Enlever `--plan` exécute la commande ; `--publication` ajoute
la vérification Maven quand l'union comprend Java. Le rapport conserve les
scopes demandés, scopes résolus et leur sélection commune.

Cette composition n'est pas une analyse d'impact : choisir les propriétaires du
changement et élargir la qualification selon leur contrat. Pour retrouver les
points d'entrée C++/C/Java et le parcours d'extension, voir le
[guide de contribution SDK](../../docs/sdk_development.md).

`lab-scenario-file` vérifie la capture exacte et répétée des entrées du Lab,
les chemins Unicode, les copies du même fichier et les refus d'I/O. Ce contrat
ne lie ni SDK ni Jolt ; rejouer ensuite un scénario physique lorsque le
consommateur du writer change. Les SDK sans laboratoire n'exposent pas ce scope.

`editor-serialization` construit les consommateurs scènes/acteurs/formations/rapports
et vérifie le [catalogue de clés Studio](../../modules/rgn-studio/serialization/README.md), ses
consommateurs C++/Python, les macros de champs et les frontières/configurations.
Une modification d'un format de politique exige aussi les tests de sa fonctionnalité.
Le garde est également inclus dans `editor-architecture`.

`reservation-catalog-acquisition` construit le noyau d'acquisition des routes,
les prévisions, l'adaptateur Engine, les ports C11 et le layout Java. Il vérifie
les bases complètes avant alternatives, les refus de quota/annulation/source,
le reçu de préparation et les préfixes C antérieurs ; Java/FFM et publication
s'ajoutent dans le même graphe. Ce retour court ne construit pas Studio :
composer ses scopes de coordination/rapports ou utiliser la campagne datée du lot
pour les parcours complets et les anciens catalogues. Un catalogue limité par
les points n'étend aucune garantie CBS aux alternatives non fournies.

`stationary-cohort-core` construit cinq propriétaires natifs et lance huit
contrats : noyau d'ordre, producteur spatial/physique, certificat, propriétaire
public C++ et port C11, avec gardes de configuration et de packages. Composer
`--scope bindings --publication` ajoute le port Java/FFM et sa publication dans
le même graphe. Le scope large `stationary-cohort-preparation` garde ses
consommateurs Studio ; ce retour court ne les qualifie pas à lui seul.

Les scopes qui valident Java ajoutent `rgn.java-import-style` : les types
qualifiés par leur package vont dans les imports, y compris pour Javadoc.
Le contrôle direct est `python tools/lint/check_java_imports.py`.

`arrival-storage` construit le rapporteur Studio et son contrat de placement,
puis vérifie les records compacts, les sous-régions, l'absence de publication
partielle et les refus de quota, avec les gardes de frontière/configuration.

Le contrat de placement exécute aussi 16 cohortes de quatre acteurs : deux placements,
priorité/exact/borné/catalogue, poses/ordres et profils variés. Il conserve les
régions attribuées, les marges, les refus initiaux et l’incompatibilité des permissions
de remplacement dynamique avec les réservations. Ce passage fini ne qualifie pas
une cohorte de 64 acteurs ni les grands flux Ground.
Les quatre variantes de stockage observent un pas ; ce retour ne remplace pas
les arrivées complètes, les replays historiques ni une mesure CPU comparative.

`actor-frame-publication` construit la publication de poses Studio, son scratch
admis et les consommateurs historiques : refus/exception à chaque synchronisation,
échecs d'allocation avant publication, commit sans allocation, limites utilisateur
des traces et du workspace, codec/migration de scène, réservations/actions/modèles,
intentions/arrêt et corpus Recast. Il lance aussi les gardes ABI/Java et la suite
FFM ; `--publication` ajoute la vérification Maven au même graphe. Le desktop est
construit sous Windows ; l'arbre Linux headless utilise la recette de qualification
avec rapporteur, en conservant les mêmes contrats. Ce scope ne qualifie pas une
publication de continuation réservée dans les acteurs ni les grands refus Ground.

`stationary-cohort-policy` reprend le retour de transaction et compile le desktop.
Il teste aussi le vrai panneau ImGui par événements souris : permission absente,
plafonds/modes non accordés, lecture, scène périmée et worker actif, refus d’un
groupe en mouvement, publication unique et quatre arrivées sous les deux modes
ordinaires. Ce scope requiert le build GUI ; le build headless garde le retour
`stationary-cohort-publication` et la campagne élargie de codec/consommateurs.
Chargement et reset ne déclenchent aucune tentative. Il ne qualifie pas le
freinage automatique ni les neuf grands groupes Ground.

Le scope `initial-braking` ajoute le contrat d'arrêt initial explicite, sans
configuration supplémentaire ni déclenchement automatique : conservation de
l'élan à la publication, arrêt réel Ground/Volume, occupation renouvelée après
l'horizon initial, refus sans préfixe, réentrance/exception et reset/rapport.
Il rejoue aussi le composite stationnaire, l'ancien adaptateur et les gardes.
Le témoin de maintien utilise l'ancien port public : un contrôleur en suivi
ordinaire, momentanément immobile, doit conserver sa trajectoire future.
Ce retour ciblé ne qualifie pas une reprise collective ni les neuf grands cas.

`stationary-cohort-publication` vérifie la transaction de cohorte Studio :
préparation native, table privée, capture avant installation et publication
atomique, puis exécution complète de deux routes Recast sous chacun des deux
modes d’intention ordinaires. Il couvre aussi les refus tardifs, contrôles cumulés,
rapports/reset, ancien adaptateur et gardes de frontière. Ce retour court ne
qualifie ni les neuf grands groupes Ground, ni le grant persisté ou le déclencheur
GUI. La qualification élargie et les comparaisons historiques sont séparées.

`reserved-execution` reprend ces consommateurs et ajoute l'adaptateur Studio du
propriétaire natif, ses contrats C++/C et l'exécution complète de routes déjà
réservées : douze variantes de transport, six replays Ground, Volume avec membres
fixes/désactivés, refus de capacité/budget/révocation/publication et migration de
scène. Il vérifie aussi la sélection de pose du contrôle corporel. La physique
publiée doit conserver les états natifs et leur horloge ; autorisation et
acquittement restent distincts. Ce scope ne qualifie ni un ordonnanceur générique,
ni les neuf grands refus Ground, ni une session GUI interactive. Sous Linux
headless, la recette remplace seulement la cible desktop par le rapporteur.

`studio-rested-retarget` reprend les contrats de placement réactif, les corpus
Ground, les contrôles C/Java et le desktop, puis vérifie la transaction de fin
de cohorte au repos, le refus sans publication partielle, les sources périmées,
l'annulation et l'équivalence du prévisionnel terminal natif. L'option reste
explicitement désactivée par défaut ; ce passage ne qualifie pas toutes les foules
ni une physique hôte externe. Les replays complets et les profils sont séparés.

`crowd-outcomes` vérifie la projection commune des événements d'arrivée et des
états terminaux observés, son oracle de foule, la continuation après alerte et
les consommateurs de rapports/lissages. Les alertes et verdicts natifs restent
inchangés ; ce scope ne qualifie pas la progression de toutes les foules.

`actions` construit cinq cibles et leurs dépendances, lance neuf contrats CTest,
puis **toute la suite Java FFM**, les contrats Java, Spotless et Javadoc.
Gradle compile une seule fois ; il réutilise ses classes pour `nativeTest`.
Il n'est donc pas nécessaire de relancer `run_tests.ps1` après ce passage.
`--publication` ajoute les artefacts et leur vérification Maven au même graphe.

Pour le retour court natif, `ground-actions` sélectionne les sauts Ground générés
et le protocole des liens locaux ; `velocity-envelope` sélectionne le certificat
de vitesse/accélération/jerk. Composer avec `controller-lookahead` pour ses quatre
familles, et `ground-motion-corpus` pour les parcours physiques Recast Dungeon
initiaux/édités dans les deux sens. Cette composition exécute huit contrats,
sans campagne Java, Studio ou benchmark implicite. Elle ne qualifie pas à elle
seule la chaîne des sauts générés à travers les ports C et Java.

`ground-actions-c` ne lance que le parcours Ground/actions via les handles C
opaques ; `graph-publication` ne lance que les deux contrats du propriétaire
multidomaine (transactions, snapshots, rollback). Aucun de ces scopes ne lance
Java implicitement. Pour le seul parcours FFM généré, réutiliser le build/cache
Gradle de l'hôte et exécuter `nativeTest` avec
`-PnativeTestMain=fr.vriege.rgn.JavaGroundJumpJourneyTest`, la bibliothèque native
appropriée dans `-Drgn.native.library=...` et les mêmes arguments de répertoire
décrits ci-dessous. La propriété choisit un seul main de test ; son omission
conserve `JavaBindingTestSuite`. Un passage de ce main n'est pas un passage de
la suite FFM complète, de `check` ou de la publication Maven.

`intent-progress` construit un seul contrat natif : mérite des profils de repos
sur une horloge commune et parcours publics à deux/quatre agents sous changement
de repère, échelle et ordre. Il ne qualifie pas les grands cas Studio, qui se
rejouent séparément. Aucun Java/Python implicite ; composer
`intent-preparation-core` pour modifier la politique de sélection des paires.

`intent-preparation-core` construit quatre exécutables : capture/préparation,
copie de contrôleur, remplacement de prévision et transport C. Il rejoue leurs
contrats de worker, durée de vie, quota, read-set et publication, ainsi que quatre
gardes de frontières/configuration/style. Composer `bindings` pour ajouter toute
la suite Java FFM et `--publication` pour Maven dans le même graphe. Ce retour
court ne remplace ni les consommateurs Studio, ni le corpus Recast, ni le gate
de performance requis par un changement de comportement ou de coût.

`framework` vérifie le kernel technique lié sans navigation/Engine, puis ses
consommateurs historiques : budgets des graphes, registres réentrants, mémoire
temporaire des requêtes et scheduler, ABI et Java. Il ne certifie pas les routes
ni les performances de navigation ; ces campagnes restent distinctes.
`float-lattice` vérifie le noyau numérique isolé : flux complet des coordonnées
binary32, zéros signés, subnormaux, infinis/NaN, quatre modes d'arrondi,
première acceptation et exceptions des callbacks. Le contrôleur et l'évitement
partagent ce visiteur ; ce contrat ne qualifie pas leurs arrivées collectives.
Il fait aussi partie de `motion-tracking` et `support-consumers`.

Le contrat `binary32-affine`, inclus dans `framework`, `framework-core` et
`motion-tracking`, vérifie la comparaison exacte d’une borne d’arrondi sans
navigation. `kinematic-position`, dans `motion-tracking`, vérifie les pas
publiés aux milieux binaires, axes/signes/échelles et refus d’endpoints altérés,
avec seulement les modules framework/foundation. Ces contrats ne certifient
pas à eux seuls la progression collective ni les performances.

`deferred-visibility` vérifie le choix explicite de représentation de guidance,
le graphe sous contrat `RouteGraphView`, les graphes finis avec oracle indépendant,
les quotas cumulatifs, les deux sens de suppression d'arêtes et l'ancien préfixe
C. Le SDK Java utilise ce même noyau ; C/Java ajoutent 48 configurations chacun.
Le garde de parité vérifie aussi inscriptions natives et identités C/Java ; ses
mutations refusent les IDs divergents, inscriptions dupliquées et modes non inscrits.
Le défaut matérialisé est conservé. Le mode différé prend en charge CPU LPA/D*
uniquement et refuse batch/GPU sans fallback. Ce scope ciblé ne qualifie pas une
continuation de cohorte, les grands replays ni un gain CPU ; les campagnes externes,
comparatifs et profils restent séparés avant livraison.

`intent-controller-capture`, inclus dans `nearby-arrivals` et `motion-tracking`,
vérifie le propriétaire privé des snapshots : quotas local/partagé exacts,
remplacement fort et auto-capture, refus sans crédit retenu, déplacements,
emprunt constant et destruction du contrôleur avant libération des crédits.
Ce contrat ne qualifie pas une sélection coopérative de trajectoires.

`movement-continuation` valide le propriétaire natif de frames déjà réservées :
captures indépendantes, attentes, ordre d'observation variable, états/révisions
exacts, révocation, refus sans préfixe, callbacks réentrants, horloges et quotas.
Il ajoute le consommateur C11, l'ABI/exports et toute la suite Java FFM avec
Javadoc/Spotless ; `--publication` vérifie aussi les artefacts locaux. Ce passage
ne qualifie ni un ordonnanceur, ni la physique externe, ni les grands groupes
Studio. Voir le [contrat](../../docs/movement_continuation.md).

`intent-forecast-replacement`, inclus dans `nearby-arrivals` et `motion-tracking`,
vérifie la transaction privée de deux trajectoires : certificats contre toute
la cohorte, identité/observations/allocateurs, réservations des deux fins avant
échange, maintien sans réallocation des autres participants, refus mémoire,
annulation et reprise après un témoin impliquant un participant fixe. Ce contrat
ne remplace pas les arrivées complètes, les replays historiques ou les comparatifs.

`framework-core` ne compile et ne teste que le kernel isolé ; utile pour un premier
retour ou le build minimal, il ne remplace pas les consommateurs et bindings.

`incremental-kernel` lie uniquement le kernel de réparation et le framework mémoire,
sans provider, topologie concrète ni Engine. Il vérifie deux représentations du
même graphe, l’oracle exhaustif après mutations, les changements de focus,
l’interruption/reprise et l’admission/libération au ledger. Ce contrat fait aussi
partie de `incremental` ; il ne qualifie pas à lui seul une guidance paresseuse
ou la progression d’une cohorte physique.

`incremental` couvre les politiques LPA* inverse, D* Lite et leurs consommateurs,
les topologies retenues, les providers et adaptateurs Ground/Surface, y compris
Dungeon/Undulating, puis les contrats ABI et toute la suite Java. Ce profil exige
un build avec Ground activé ; les grandes foules et mesures GPU restent des
campagnes distinctes. Les contrats `provider-incremental-control` et
`incremental-execution` vérifient le contrôle coopératif existant jusque dans
la recherche retenue, l’absence de préfixe sur refus et la reprise du contexte ;
ils font aussi partie de `incremental-scale`.
`query-execution` ajoute les lots, politiques, providers Surface, multi-domaine et
service de navigation. Après `framework`, Java n’est pas recompilé dans ce profil.

`ground-guidance` reprend les contrats incrémentaux, les providers Recast,
les bindings/Java et les gardes de configuration, puis vérifie le proposant
natif d’occupations immobiles, les buffers privés de route, l’évitement existant
et le propriétaire d’arrivées Studio. Ce scope qualifie ces contrats ; le nouveau
proposant n’est pas encore une option produit Studio/C/Java. Ses compositions
physiques privées et profils restent des campagnes séparées.

`stationary-guidance-public` complète `support-consumers` avec le transport C11
et les variantes Java FFM du proposant natif public. Le contrat conserve les
observations immuables, quotas cumulatifs, refus sans préfixe et exceptions hôtes.
Le transport est admis au ledger ; ce scope ne valide pas l’intégration de cette
guidance à Studio, une arrivée collective ou un gain CPU.

`studio-stationary-guidance` construit les deux propriétaires d'arrivée, le
rapporteur et le desktop. Il vérifie la permission indépendante, la persistance,
48 variantes de reprise, les refus avant freinage, le budget partagé de
préparation/fitting, le support concurrent et sa capture par le worker natif.
L'exécution conserve des diagnostics cumulatifs et un parcours borné des corps
immobiles ; le quota de préparation ne devient pas une expiration de plan.
Les campagnes de trajectoires, les anciens refus, le corpus externe, les bindings
et les profils doivent compléter ce retour ciblé avant une qualification produit.
Voir [le contrat Studio](../../docs/studio_stationary_guidance.md).

`studio-movement-preparation` complète ce périmètre par les préparations natives
ordonnées, le transfert du contrôleur initial et son rejeu, les grants conservés
entre frames, les révocations après le dernier oracle et le rollback de cohorte
sous quota cumulé. Il reprend aussi domaines et cadence des réservations pour la
migration du schéma de scène 6. `studio-movement-preparation-headless` exécute les
mêmes contrats sous une configuration sans desktop ; il omet explicitement la
cible GUI indisponible, sans supprimer de test. Aucun de ces scopes ne démontre
la résolution des neuf grandes foules, une session GUI ou un gain CPU.

`stationary-cohort-preparation` réunit les consommateurs de préparation native
et Studio, Recast édité aller/retour, les gardes C/Java et FFM/publication. Il ajoute
le producteur spatial conditionnel privé : 48 croisements et 48 occupations
futures, marge explicite, source/annulation tardive, quotas cumulatifs, exceptions
et refus sans préfixe. Le certificat continu ajoute 96 variantes conditionnelles,
les attentes/occupations finales, centres décalés, tangence, horloges absolues et
4 096 comparaisons cartésiennes du balayage partagé. Il vérifie son quota cumulatif
sans allocation de scratch, y compris avec ledger plein ou allocations scalaires
refusées. `stationary-cohort-preparation-headless` conserve les mêmes
tests et omet seulement la cible desktop indisponible. Aucun de ces scopes ne
qualifie une nouvelle récupération collective Studio, les neuf grands refus
Ground, une session GUI ou la mémoire globale du certificat. Les replays,
profils et comparatifs de benchmark complètent cette boucle de développement.

`support-ownership` complète `ground-guidance` avec le contrat natif `motion-route`.
Il vérifie l'ownership indépendant du terrain, la libération des anciens plans et
les remplacements Studio répétés ; les aliases temporaires du read-set restent
nécessaires jusqu'à la publication. Ce scope ne qualifie pas la rétention interne
d'une contrainte personnalisée fournie par l'hôte ni une borne RSS.

`support-consumers` ajoute les consommateurs de terrain : adaptateur corporel
Ground, observations d'évitement, formations Engine/C/Java et replays Studio de
formations/croisements. Il conserve les contrats asynchrones, les corpus Recast,
les gardes ABI/configuration et la publication Java. Les tests d'ownership
n'établissent ni un plafond RSS ni la qualification d'une physique hôte arbitraire.


`incremental-scale` complète `incremental` par la capture fine Volume jusqu'à
96³, avant/après édition, avec comparaison de chaque voisin aux règles natives,
budgets et libération du stockage. Les deux charges Recast comparent les routes
retenues et ordinaires jusqu'à 64 requêtes par lot. Ce profil mesure les temps
sans remplacer les comparatifs historiques ni l'exécution physique des foules.

`volume-clearance` vérifie le fallback exact contre un oracle de boîtes occupées,
les bornes de rangées et le nombre de consultations, les masques des pages
statiques/dynamiques contre huit lectures indépendantes, les compteurs multiples
et leurs snapshots après suppression, puis les consommateurs Volume :
propagation, éditions statiques/dynamiques, snapshots, grands corps, capture fine,
requêtes et trajectoires. Ce retour ciblé ne remplace pas les corpus Recast,
les replays Studio, les bindings ou la comparaison de performance à une référence.

`motion-tracking` vérifie la sélection de cibles visibles, le contrôleur, les courbes,
la lecture privée de position (même validité et mêmes bits que la lecture complète),
le mouvement Volume/Ground, puis les replays Recast et les mondes édités Studio,
avec Java FFM. Les foules et les comparatifs de performance restent complémentaires.

`motion-plan-admission` réunit `actions`, `motion-tracking` et les consommateurs
mémoire Engine/C. Il vérifie que les callbacks ne peuvent pas désactiver ou
remplacer le ledger choisi, les refus/libérations et les alias retenus, puis les
anciens contrats Ground/Volume/actions et Java FFM. `--publication` vérifie les
artefacts dans le même graphe Gradle. Ce scope ne borne pas toute la mémoire du
processus et ne qualifie pas la guidance collective ou un gain CPU.

`motion-prediction` complète `motion-tracking` avec les deux politiques de prévision
ordinaire, les budgets zéro/un, rollback sur exception, snapshots, variantes de
corps/transformations et égalité du rollout avec/sans workspace. Il reprend les
modèles pilotés (refus explicite d'une politique non prise en charge), les anciens
préfixes C avec padding non initialisé, layouts/parité et persistance Studio,
puis Gradle `check nativeTest` et, avec `--publication`, `build verifyPublication`.
Le choix de continuation ne constitue pas une préparation multi-politique,
une qualification des grandes foules ou un certificat d'arrêt hors horizon.

`trajectory-query-status` reprend `motion-prediction` et les contrats de fournisseurs
retenus, puis ajoute la provenance typée des requêtes de segment C++/C/Java et
la composition Studio : collision, refus historique non classé, quota, annulation,
source périmée, identité invalide et compatibilité des anciens descripteurs C.
Les permissions booléennes historiques restent vérifiées. Ce scope ne qualifie
ni un préparateur multi-politique ni de nouvelles arrivées collectives.

`movement-preparation-core` vérifie la préparation native ordonnée et son transport
C : autorisations explicites, contrôleur initial conservé, prévision identique,
refus typés, crédits cumulatifs et rollback mémoire, avec layouts/exports et les
anciens consommateurs de capture. Il n'exécute pas Gradle.

`movement-preparation` reprend `trajectory-query-status` et ajoute ces deux
contrats, puis Gradle `check nativeTest` et, avec `--publication`,
`build verifyPublication`. Il couvre la durée de vie du résultat et du contrôleur
exporté C/Java. Un passage de ce scope ne démontre ni intégration du choix dans
Studio, ni arrivée collective, ni gain CPU.

`post-processing` vérifie les stratégies Volume, la certification partagée, les coûts,
les extrémités et le post-traitement transactionnel, avec recherche/politiques historiques
et toute la suite Java FFM. Le raccourcissement précède le Catmull–Rom uniforme ;
ce profil vérifie leur contrat sans remplacer une campagne de foule ou de performance.
Il ajoute le contrat de support local des voisins Volume et la projection historique :
18 144 transitions comparées au contrôle direct, callbacks identiques, absence de
reconsultation de clearance, éditions et refus de génération périmée. Onze CTest,
puis les mêmes tâches Gradle `check nativeTest` ; le certificat reste privé à Planning.

`formations` couvre le matcher, les alternatives physiques rapides, C/Java et
leurs contrats de configuration. Le cas historique `formation-navigation`
(environ deux minutes sur Windows ARM64) reste dans `full`, avec les corpus et
les replays Studio ; il n'est pas réexécuté à chaque correction de transport.
Ce profil court ne suffit pas à clôturer un changement de navigation.

`formation-routing` compare les requêtes d’affectation vers des places partagées :
LPA*, D* Lite et champs Ground/Volume, profils mixtes et retour, puis exécution
CBS et oracle de corps balayés. Il conserve les contrats Studio formations/CBS.
Les compteurs distinguent les contextes froids des contextes réutilisés ; ce garde
ne remplace pas les grandes formations ou une mesure de performance contrôlée.

`arrival-subregions` vérifie la famille native de places finales Ground :
invariants de sous-régions, tailles/axes/ordres, exécution Engine et refus Volume,
18 scènes Studio avec régions originales préservées, gardes de configuration et
C/Java FFM. Le même CSV de 48 configurations de capsules est consommé par Engine
C++, un exécutable C11 et Java FFM : deux hauteurs, trois dynamiques, deux
transformations, deux ordres et deux fenêtres de départ. Les observations
incluent empreinte des positions, nombre de pas et séparation balayée indépendante.
Les grands catalogues négatifs restent une campagne diagnostique
séparée ; ce scope ne qualifie pas toutes les foules ou la performance.

`reactive-arrival` vérifie la préparation transactionnelle des places réactives
Studio : persistance/snapshots, limites de staging et refus sans publication
partielle, quatre scènes de grille à seize et neuf témoins du périmètre à coût
minimal, sans réécriture des buts. Le contrat natif de groupe et ses refus sont
exercés pour les deux modes. Il reprend les
réservations, intentions, contrôleurs, corpus Recast édités aller/retour et les
ports du service géométrique, puis Gradle `check nativeTest` ; `--publication`
ajoute la publication locale. Le desktop est compilé, sans qualification GUI
interactive. La campagne étendue `reactive_arrival_placement.py --matrix` reste
séparée ; ce scope ne clôt pas toute la congestion ni la parité des hôtes.

`reservation-recovery` reprend `reactive-arrival` et ajoute les réservations
ordinaires/CBS, actions et trafic réservés. Il vérifie notamment qu’une reprise
automatique impossible refuse sans publier de mouvement ni remplacer l’occupation
sûre précédente. Le freinage demandé et les reprises réalisables restent couverts
par les consommateurs historiques. Aucun réglage ou budget n’est élargi.

`rested-arrivals` vérifie la proposition géométrique native de fin de cohorte :
36 variantes de géométrie/ordre, autorité explicite, repos exact, confinement des
sous-régions, publication sans écriture partielle, quotas, annulation et échéance.
Il reprend les contrats historiques de placement, plans, contrôleurs et corpus
Ground, le C11/dispatch/ABI et Java FFM/publication. Les ports natifs de proposition
ne publient pas de mouvement ; ce scope ne qualifie pas leur future intégration
réactive Studio ni toutes les foules. Les gardes sont aussi dans `reactive-arrival`
et `reservation-recovery`.

`editor-intents` inclut le certificat de projection natif et 36 variantes
réactives de capsules verticales sur Ground plat (deux hauteurs, trois dynamiques,
deux transformations, trois ordres). Le même oracle indépendant contrôle les
corps balayés et les régions finales ; réservations désactivées, quotas inchangés.
Ce périmètre ne certifie pas la progression des corps inclinés ou mixtes.

`editor-codecs` et `editor-architecture` incluent l'observation diagnostique
des stagnations : premier échec et verdict conservés, préfixe de positions
inchangé, terminaison ultérieure observée, refus corporels et budget de pas.
Les classifications de rapport couvrent aussi un contact postérieur à la
première alerte, les refus mixtes et les erreurs de session. Cette observation
ne change aucune politique de progression du contrôleur.

`editor-crowd-topologies` rejoue les passages de porte et flux opposés à huit
sphères avec Catmull–Rom centripète explicitement choisi : trois dynamiques,
deux poses et trois ordres, soit 36 scènes. Il conserve les 12 arrivées historiques
et les contrôles négatifs du producteur et de l'oracle. Les variantes à seize
restent dans la campagne diagnostique, avec leurs échecs conservés ; aucun quota
n'est augmenté.

`editor-crowd-smoothing` qualifie trois lissages explicitement sélectionnés :
Hermite avec recherche de coordonnées, Catmull–Rom centripète et spline naturelle.
Chaque famille rejoue36variantes autour de l'îlot Ground :8/16sphères,
trois dynamiques,deux transformations,trois ordres. Seul le mode de lissage
change ;le garde conserve les seuils historiques, exige toutes les courbes,
les arrivées dans les régions originales et l'oracle de corps balayés.
Les trois campagnes sont sérielles sous180s chacune. Le scope garde les12cas
d'arrivée historiques et vérifie aussi les échecs du producteur quand le
reporter natif est absent. Ce périmètre ne qualifie ni tous les lissages, ni
toutes les topologies, ni un changement du défaut.

Pour diagnostiquer les buts ponctuels distincts, le même producteur accepte
`--exact-targets` et `--smoothing-mode 1`. Exemple :

```sh
python modules/rgn-studio/tests/crowd_arrival_region.py <reporter> <sortie> --case counterflow64 --agents 4 --dynamics original --dynamics slower --dynamics faster --smoothing-mode 1 --exact-targets
```

Ces 18 entrées conservent les six anciens flux lents, leurs buts, tolérances
et lissage Hermite. L’oracle conserve les régions initiales avant répartition,
en plus des corps balayés et des courbes ; il n’impose pas une boule 3D centrée
sur chaque nouveau but avant projection Ground. Un retour non nul reste un échec.
Ces entrées constituent désormais `rgn.editor-nearby-arrivals` ; le résultat
d'une campagne doit être conservé avant d'annoncer sa qualification.

`nearby-arrivals` vérifie la reprise terminale entre destinations distinctes
proches : 18 flux opposés à quatre avec Hermite initial, trois dynamiques,
deux poses et trois ordres, régions initiales préservées. Les contrats natifs
varient axes, signes, échelles et ralentissement utilisateur ; le mode réactif,
les rayons, le zéro/héritage et les préfixes restent conservés. Le scope garde
les 12 scènes historiques, les 36 cas en lissage 2, préparations et intentions
physiques, puis les bindings/FFM ; `--publication` ajoute la publication locale.
Les grands groupes, autres topologies et comparatifs CPU restent des campagnes distinctes.

`editor-capsule-reservations` exécute 37 scènes à huit capsules verticales égales :
deux hauteurs, trois dynamiques, deux transformations et trois ordres, puis une
fenêtre de départ longue. Le contrôle indépendant n'accepte que Ground plat avec
axes verticaux globalement superposés ; collisions entre frames, modèles non
supportés et violations cinématiques ont leurs contrôles négatifs. Les scènes
choisissent explicitement leur fenêtre de 10/20 s et une simulation jusqu'à 60 s,
avec recherche inchangée à 1 s/64 Mio. Les buts demandés restent conservés.
Ce scope rejoue aussi les gardes sphériques et les 20 replays de cadence ; il
ne certifie pas les capsules inclinées, mixtes ou une physique hôte externe.

`editor-reservation-timing` vérifie les défauts natifs des nouvelles scènes,
la migration des schémas 1/2/3 sans changement de cadence, les snapshots et
sauvegardes des choix explicites, les refus de valeurs invalides, les rapports, les
frontières Studio et le baseline numérique. Vingt replays vérifient18arrivées à huit
par trois topologies/deux transformations/trois ordres,et deux refus sous fenêtre
courte. Il compile aussi le runner headless et le desktop.
Ce scope ciblé ne remplace pas les replays de foule, les autres contrats Studio
ou une qualification interactive de la GUI.

`coordination-variants` ajoute 24 scènes Studio avec trafic collecté, réservations
CBS et formations : LPA*, D* Lite et champs Bellman–Ford CPU, Ground/Volume,
3/5 agents, profils mixtes, inversion des agents et rotation/translation.
`compute-gpu` rejoue les huit variantes correspondantes sur Vulkan matériel.
Les mêmes scopes ajoutent respectivement douze et quatre cas Ground/Volume avec
un mur et un catalogue CBS. La distance finale à la place assignée reste dans la
tolérance originale. `coordination-variants` ajoute douze variations de corps,
vitesses, largeur de mur et ordre, puis les anciens catalogues à douze agents
dans les deux sens. Toutes les scènes restent ouvrables dans Studio.
Les réglages consommés et observations sont vérifiés dans les rapports ; les corps
balayés et limites cinématiques utilisent l'oracle indépendant de la matrice de foule.
Ces scénarios libres ne certifient pas les grands catalogues ou passages contraints.

`coordination-maps` ajoute douze scènes à trois agents sur entrepôt, corniche,
anneaux décalés et puits : LPA*/D* Lite/champs Ground, recherche ordinaire Volume,
aller/retour et ordre inverse. Les corps balayés, profils, configuration consommée
et places finales sont contrôlés par les helpers existants. Le test C++ de formation
rejoue aussi les places occupées avec le catalogue CBS et les alternatives autorisées.
Huit contrôles distincts exigent le refus `budgetExceeded` des graphes fins Volume
au plafond original de 65 536 nœuds ; ils ne constituent pas huit arrivées.
Le mode ordinaire est explicite, sans fallback ni changement de résolution/budget.
Le rejeu Volume utilise `RUN_SERIAL` dans CTest : il ne chevauche pas les autres
tests, même avec `--jobs 2`. Son timeout reste 240 s ; les autres contrats du
scope peuvent conserver leurs workers parallèles. Cette isolation évite de
confondre contention de validation et faisabilité simulée.
Les six contrats CTest ne certifient ni les contacts hôtes ni les catalogues à 24.

`cbs-bounds` vérifie rapidement les bornes, caches, partitions, les oracles
exhaustifs d'optimalité et les anciennes exécutions CBS Studio, ainsi que les
catalogues à une/deux/quatre routes par agent : 256 cas par largeur, comparés
aux 125/1 000/8 000 affectations physiques et départs possibles, avec optimum exact
ou refus `noPath` sur les catalogues finis fournis. Ce garde ne qualifie pas
le projet entier. Il conserve onze contrats historiques avec trois facteurs
d'optimalité physique bornée (un, 1,25 et deux) et le consommateur Studio
Ground/Volume aller-retour et le contrat de rang des conflits. Les effectifs
exécutés figurent dans le reçu de chaque sélection.
Le contrat `cbs-witness-hint` conserve 9 216 modèles de trajectoires face à
l’énumération des segments, 24 contacts de routes courbes, un faux contact
de corde et 27 préfixes d’interruption. Il compare les deux propositions sous
le même oracle ; deux injections possédées non copiables vérifient proposition
et refus. Il conserve également le surcoût des raffinements déclinés.
Le contrat `cbs-spatial-bounds` contrôle la jointure des six projections déjà
stockées : oracle indépendant de distance entre segments sur 150 000 modèles,
18 variantes de la régression, 35 937 identités/contact limites et douze
contrôles aux extrêmes des flottants ; payload inchangé à 72 octets.
Il compare aussi 200 112 écarts à la formule arrondie historique, bit à bit et
avec les flags FENV, dans les quatre modes d'arrondi : axes nuls, zéros signés,
valeurs non finies et boîtes binary32 variées dans les deux sens. Les axes nuls
conservent l'abaissement d'une somme positive ; le zéro négatif conserve l'appel
à la bibliothèque pour préserver ses flags, notamment sous Windows.
Le pas vers zéro partagé ajoute 400 216 voisins binary64 comparés à la
bibliothèque, bits/flags/errno inclus dans quatre modes FENV. Les limites
normales/subnormales, les deux signes, zéros et payloads NaN restent couverts ;
les oracles historiques d'écarts et de capsules restent indépendants du kernel.
`cbs-scale` complète par Recast ;
`coordination --publication` vérifie séparément préfixes C, layout et Java FFM.
`cbs-budget` rejoue les politiques de quotas fixes et de temps/mémoire, les
échéances et refus, les catalogues physiques C++ et le décodage des préfixes
40/48/64/80 octets. Studio ajoute quatre exécutions automatiques Ground/Volume
aller/retour aux quatre bornées historiques. Ce retour ciblé ne qualifie pas
les grands exacts ni le temps CPU ; compléter par `cbs-scale`, `bindings
--publication`, les comparatifs et les profils natifs avant une clôture.
CBS, coordination, formations et formation-routing exécutent aussi
`motion-control-packages` : graphe des headers privés, frontières et cinq
injections de fautes. Les effectifs historiques ci-dessus précèdent cette garde
supplémentaire ; elle ne constitue pas un nouveau scénario de navigation.
Ces sélections ne qualifient pas les catalogues Studio à 24 ni tous les chemins
géométriques.

`cbs-composition` vérifie les substitutions de composition CBS, la durée de vie
du scratch, les redémarrages et refus ainsi que les frontières des packages.
Il compare aussi le domaine minimal d'options au domaine relatif sous le moteur
commun : 3 456 paires face à l'oracle physique exhaustif, variations d'ordre,
transformations, gabarit et horloge, modes exact/borné et 24 refus de ressources.
Le binaire `rgn.cbs-minimal-composition` accepte un chemin CSV optionnel pour
retenir travail, admissions et pic PMR ; aucune durée CPU n'est mesurée.
Ce retour court ne remplace pas `cbs-bounds`, `cbs-scale` ni les consommateurs
C/Java de `coordination --publication` avant l'intégration d'un comportement.

`cbs-arrivals` exécute les trois retours Studio à24 auparavant refusés, sous
boundedArrival/facteur1,25 et les caps originaux :standard, ordre inversé,
rotation/translation du repère complet. La génération réutilise les fixtures
de formation ;configurations consommées, arrivées, corps balayés et budgets
sont vérifiés. Chaque CTest reste au timeout120 du helper et s'exécute en série.
Ce scope ne certifie ni progrès universel, ni l'optimum exact de ces24 agents.

`cbs-generalization` ajoute quatre terrains Studio au corpus CBS : serpentine,
slalom, immeubles et astéroïdes. Les modes exact et borné1,25, LPA*/D* Lite Ground,
Volume ordinaire et les deux sens donnent24 scènes d'arrivée/72 agents. Quatre
demandes distinctes sur les immeubles exigent un refus de formation : deux places
recouvrent la géométrie avec leur clearance, oracle cercle/boîte indépendant,
aucune affectation ni travail CBS publié. Ce refus n'est pas une arrivée.
Le helper d'exécution native est partagé avec les anciens replays ; les defaults,
scènes originales, quotas et timeouts restent inchangés. Huit CTest en série,
avec le garde de composition étendu aux nouveaux terrains ; aucune mesure CPU.

`cbs-bounded-maps` conserve les douze variantes sur entrepôt, corniche,
anneaux et puits, Ground/Volume et aller/retour, avec borné1,25. Les huit cartes
Ground et quatre Volume gardent leurs deux contrats de campagne,240 secondes
chacun, en série ; chaque replay garde120 secondes. EES et ses scopes dédiés
sont retirés ; les anciens rapports restent reproductibles sur leur commit.
Le contrat Studio borné vérifie aussi le refus de la clé persistée retirée,
sans fallback. C/C++ et Java refusent l’identité2.

Ces scopes conservent les
contrats de sélection substituable, d'admission temporelle (alignement,
débordements, vues fixe/catalogue, ordre des knots et annulation) et de sortie
(étendue, leases locale/partagée, refus/rollback sans rappel hôte, ownership du
scratch et copie des holds/métadonnées/identités), ainsi que les certificats
d'extrémités fixes (axes/échelles/ordre, régions variables, témoins et contrôles)
et d'occupation : substitution d'oracle, diagnostics tiers/participant,
ordre/marges/holds/charges, annulation et croisements transformés.
La capture de capacité retenue vérifie aussi les propriétaires possédés,
caps/refus/soustractions, croissance PMR avec chevauchement et libération.
La capture des indices caractérise les points empruntés, identités/ordre,
allocations/charges exactes et libération sur refus/annulation à chaque étape.
Les services de paires distinguent premier contact et témoin : substitution,
diagnostic sur zéro/clairance/exception, fallback continu transformé et
certificats positifs des deux blocs relatifs, bornes et annulation à chaque charge.
L'admission des départs compare 36 864 domaines finis avec une énumération
indépendante : horloges/quantums, alternatives, minima/exclusions, route imposée,
trous d'occupation et plafonds. Capacités physiques de repos (y compris zéro
signé et non-zéro minuscule), charges exactes et annulation sont caractérisées.
Il relie aussi
`editor-report` pour les sondes de scènes. Dix tests, sans Java, incluant les
coûts d'occupation, leur ownership/budgets et l'exécution Engine ; compléter par
`cbs-scale`, `coordination` et les comparatifs contrôlés avant de livrer une
modification de comportement ou de performance.

Les gardes `cbs-trajectory-index`, `cbs-contact-band` et `cbs-difference-bounds` comparent le rejet
spatial et les certificats de départs voisins à l’oracle continu, puis les contraintes incrémentales à une
fermeture complète, avec des plafonds de travail dédiés.

`cbs-scale` vérifie les catalogues jusqu'à 128 participants, les oracles de
partition/optimalité et les dix corpus physiques Recast (routes fixes puis
catalogues à 2/4/8/16). Compléter par `coordination` pour Engine et C/Java.

`formation-scale` conserve les déformations 8/16 Ground/Volume, les groupes
compatibles et tiers réservés ; il couvre désormais les huit cas 24/32 dans les
deux sens, Ground (`--ground-large`) et Volume (`--volume-large`). La capture
grossière historiquement refusée est exécutée et auditée dans le corpus 8/16.
La sonde `editor-moving-deformation-corpus-tests mesh.obj output --envelope-large`
rejoue les huit grands cas avec cette capture ; elle échoue au moindre refus ou
écart physique. `--volume-return-large` conserve le ciblage historique du retour
Volume 24. `--large` garde l'ancienne qualification aux extrémités non dégagées,
distincte de la matrice corrigée : ne pas supprimer ses contre-exemples ni
modifier le terrain/budget pour les faire passer.

`--diverse` ajoute les groupes 20/28 dans les deux domaines et les deux sens,
avec les mêmes audits et budgets. Après le correctif du précontrôle cinématique,
les huit cas passent et rejoignent `formation-scale` via
`editor-moving-deformation-diverse`. Les grands replays Volume 24/32 sont
`RUN_SERIAL` : leur échéance reste 240 secondes, sans concurrence des autres
corpus CTest. Le refus historique reste archivé, sans changer son verdict.

`compute-gpu` exige un build Vulkan et un GPU matériel compatible. Il rejoue les
contrats CPU/GPU, Dungeon/Undulating avant/après édition et les exécutions Studio
avec persistance et budgets. Il refuse un GPU absent ; aucun fallback CPU ne
valide ce profil. Les mesures de performance isolées restent distinctes.

`editor-crowd` rejoue les 128 agents en quatre ordres (initial, inverse, deux mélanges)
avec l’arrêt collectif : arrivées,
limites physiques mesurées et audit indépendant de toutes les paires balayées.
Il ne certifie pas une simulation physique externe ni toute disposition de foule.

`editor-crowd-diverse` ajoute six dispositions réussies dans trois ordres chacune
et les gardes de l’oracle partagé, en conservant les quatre ordres historiques.
Il protège aussi l'arrivée finale d'un groupe de quatre autour du trou : deux
dynamiques, deux transformations et trois ordres, via le runner commun.
Le contrat `editor-crowd-route-rejoin` ajoute dix-huit variantes à huit agents :
trois dynamiques, deux transformations et trois ordres. Le groupe à seize et les
capsules plus hautes restent dans la campagne diagnostique avec leurs refus ;
Deux contrats `editor-crowd-ground-local` et `editor-crowd-ground-congestion`
rejouent passage, trou et flux opposés à quatre et huit agents, avec les mêmes
budgets. Le second exige la collecte et le routage effectif des acteurs.
Ce scope compte douze contrats CTest et conserve les garde-fous historiques.
La campagne diagnostique complète contient aussi trois cas PLAN-001 en échec ;
elle conserve son verdict négatif. Voir [scènes et rejeu](../../modules/rgn-studio/tests/CROWD_MATRIX.md).

`editor-crowd-generality` vérifie l'ellipse 128 après rotation et translation de
tout le monde dans trois ordres, les quatre ordres historiques et l'oracle.
La matrice complète transformée est disponible avec `--transform quarter-turn` ;
les neuf blocages restent des échecs, sans modifier les critères d'arrivée.

`coordination` regroupe les contrats physiques Engine, les actions avec modèles,
les réservations, CBS, les formations mobiles et leurs transports C/Java. Il
inclut les interruptions d'actions et l'arbitrage de trafic des modèles composés.
La projection physique, les domaines de vitesse étroits et les participants
immobiles sont également rejoués dans cette portée.
Il rejoue les anciens contrats voisins et les gardes de parité sur le même build.
Les replays Studio, les corpus externes, les grands groupes et les comparaisons
de performance restent dans les campagnes élargies ; ce profil sert à corriger
rapidement un contrat entre deux campagnes.

`session-actions` vérifie le service de navigation, le cycle de vie des actions,
les routes, continuations/réservations Studio et le corpus Recast de déformation,
avec le garde de packages. Sept tests sans recompilation Java ; compléter avec
`coordination` pour les contrats Engine et C/Java.

`editor-camera` vérifie 144 combinaisons d’échelle, aspect et orientation, la
projection de l’œil/cible et les gardes sans fenêtre, puis les interactions et
la compilation du GUI (quatre contrôles).

`editor-rendering` lie les recettes sans GUI/Runner/Jolt, vérifie les budgets,
primitives, filtres et vues périmées par substitution de la sortie, puis domaines,
interactions et gardes, avec gestes du viewport (sept contrôles). Peinture/undo,
placement aimanté, lecture seule et zoom sont rejoués avec de vrais événements
ImGui sans fenêtre. Les commandes de sélection vérifient aussi occlusion/xray,
orbite/popup, points de vol et refus des limites d’édition. Un hôte substitué
valide les commandes liées sans Application/Runner/GUI. Le GUI compile ; les captures graphiques
réelles sont des preuves complémentaires, distinctes des contrats sans fenêtre.

`editor-jobs` vérifie le mécanisme de tâche lié sans domaine, la substitution du
préparateur, les imports/builds refusés, révisions périmées, continuations et
prévisions natives. Six tests avec interaction et gardes ; le GUI compile.
L'annulation du calcul natif de construction reste une limitation distincte.

`editor-build` compile le service de construction sans Document/Runner/Jolt, puis
le GUI. Six contrôles couvrent admission des modèles/restauration, domaines mixtes, partage des variantes par
capacité, refus, rapports, continuations et frontières ; `editor-actors` ajoute
les anciens replays physiques et mondes édités.

`editor-motion` compile la publication d'acteur sans Runner/scène/Jolt, puis le
consommateur graphique. Ses cinq contrats couvrent publication, continuations,
parité des frames différées et frontières de dépendances. `editor-actors`
complète avec les replays physiques et corpus Recast historiques.

`editor-avoidance-runtime` vérifie le port de composition sans Runner et les
gardes associés : deux trajectoires opposées, 480 pas bornés et 480 non bornés,
comparés à chaque pas au solveur natif direct. Compléter avec `editor-motion`
et `editor-actors` pour les consommateurs physiques/asynchrones.

`full` construit toutes les cibles, lance tout le catalogue CTest du build, les
tests Python des outils et Java. CTest conserve les timeouts, fixtures et
`RUN_SERIAL` des benchmarks. Ne pas lancer plusieurs campagnes sur le même build.

`editor-intents` couvre la préparation initiale, les prévisions en cours de
simulation et les entrées headless. Huit replays Ground/Volume comparent chaque
frame synchrone/différée, avant/après édition et dans les deux sens ; Reset,
péremption et destruction pendant un calcul sont vérifiés. Les polls ne comptent
pas comme des pas simulés. Cette portée ne recompile pas Java et ne lance pas
de fenêtre graphique ; compiler la cible `rgn.editor` en complément
après une modification des contrôles GUI.
`editor-architecture` compile aussi le GUI et les bibliothèques de vue/timeline
isolées, les valeurs de rapport et les remplacements de fichiers ; 22 contrôles
couvrent ces contrats, corps, admission, pinceaux, édition, caméra, rendu, tâches,
construction, interactions et replays
synchrones/différés et les frontières d’includes transitives. Aucun GUI n’est
ouvert. `editor-boundaries` rejoue seulement les deux gardes et leurs fixtures
négatives après une modification de ces règles.

`editor-codecs` vérifie le codec d’acteurs sans scène/runner, les scènes
historiques, rapports, domaines et entrée headless, ainsi que la géométrie et
l’édition liées sans simulation/Jolt et les corps d’acteurs (huit tests).

`editor-geometry` compile le GUI et rejoue huit contrats de géométrie, corps, pinceaux,
édition, comportements, scènes et frontières. Corps et primitives sont liés
sans scène/runner ; les gardes refusent la dépendance inverse vers les acteurs.

`editor-brush` couvre les 288 configurations de pinceaux, les refus, l’édition,
les interactions et les replays synchrones/différés sur scènes éditées. Six tests,
GUI compilé et aucune fenêtre lancée.

`editor-packages` compile tous les consommateurs Studio configurés via
`rgn_editor_owned`, puis exécute seize contrats de composants/scènes et gardes de
parité C++/C/Java, y compris la persistance des politiques Studio.
Cette portée sert aux migrations d’includes et de propriétaires : compiler tous
les exécutables ne signifie pas exécuter toutes leurs campagnes de navigation.

`editor-actors` rejoue six consommateurs historiques des propriétés/états des
acteurs : rapports corporels, modèles dynamiques composés et formations sur le
corpus Recast (déformations, groupes et tiers mobiles).

Les comparaisons temporelles référence/candidat restent dans
[NATIVE_REGRESSION.md](NATIVE_REGRESSION.md), pour les changements de navigation
ou de performance qui les nécessitent. Elles ne sont pas rejouées à chaque
correction de documentation ou de transport FFI.

Sans `--scope`, le mode automatique examine les modifications suivies et non
suivies depuis `--base HEAD`. Java seul sélectionne `bindings`, Markdown seul
sélectionne `docs`. Tout autre changement, les suppressions, les changements de
sélecteur et un arbre propre choisissent prudemment `full`. Pour examiner la
sélection sans exécuter :

```sh
python tools/test/development.py --base HEAD~1 --plan
```

Les profils explicites sont des **boucles de travail ciblées**, pas une preuve
que tous les fichiers modifiés sont couverts. Par exemple, un changement de
balistique exige ensuite les replays Studio/externes dans les deux sens ; le
profil `actions` seul ne suffit pas à le clôturer. Les profils, cibles et noms
exacts de tests sont configurés dans [development.json](development.json).
Une inscription manquante, désactivée, dupliquée ou ignorée fait échouer le run.

Les compilations sont incrémentales, les tests sont toujours réexécutés : aucun
ancien succès n'est recyclé. Chaque run écrit des logs, un JUnit et un rapport
atomique horodaté dans `build/development/`, avec portée, configuration, fichiers
modifiés et durée par étape. `passed` signifie uniquement que cette sélection
a réussi ; `performance_gate` reste faux.

Le [cycle de vie du stockage](../../docs/storage_lifecycle.md) s'applique aussi
aux échecs : réutiliser le même `--build`, conserver le diagnostic original,
puis retirer les produits de compilation remplacés et les copies temporaires
après vérification des preuves. Un nouveau rapport n'exige pas une nouvelle
copie du SDK. Vérifier l'espace disponible avant les campagnes et leur empreinte
à chaque lot terminé ; les profils bruts et scratch WSL font partie du relevé.

Le profil `--scope editor-campaign` construit uniquement le runner headless et
exécute toutes les scènes du catalogue. Il complète les foules, corpus Recast
et contrats ciblés ; aucun succès des autres profils ne remplace cette campagne.

La campagne CTest `editor-campaign` conserve chaque exécution dans
`<build>/modules/rgn-studio/campaign-contracts/rgn-campaign-<id>.zip`, y compris les
échecs et les rapports partiels d'un timeout. Tous les fichiers sont relus et
vérifiés par SHA-256 avant suppression du répertoire temporaire. Si l'archivage
échoue, ce répertoire est conservé et son chemin affiché. Les ZIP n'écrasent
jamais une campagne précédente. Pour inspecter les JSON avec les outils existants :

```sh
python -m zipfile -e <campagne.zip> build/evidence-review/<id>
```

Les sorties explicitement demandées à `modules/rgn-studio/headless.py --output`
restent des JSON directement utilisables. Conserver les builds configurés,
les références de comparaison et les preuves suivies dans Git lors d'un
nettoyage ; les copies brutes de rapports terminés peuvent être archivées.

Windows utilise par défaut `build/Windows/native-dev`, Linux/macOS
`build/native-dev`. `--build`, `--configuration`, `--jobs`, `--cmake`, `--ctest`,
`--library` et `--layout-tool` permettent d'utiliser les autres arbres, notamment
le minimal. Pour les étapes natives, le runner utilise par défaut les chemins
`CMAKE_COMMAND` et `CMAKE_CTEST_COMMAND` du cache existant, en conservant leur
orthographe. Si un outil ou son entrée manque, il refuse avant compilation ;
il ne bascule pas vers une autre installation du PATH. Les options explicites
`--cmake` et `--ctest` permettent de sélectionner séparément un remplacement.
Les étapes Python seules continuent à détecter CMake dans le PATH ou les outils embarqués.
Le runner ne reconfigure pas les options du build et ne télécharge rien.

Les sorties Gradle et son cache de projet sont isolés par défaut sous
`<build-natif>/java-development/`, en conservant le cache de dépendances de
l'hôte. Des builds natifs Windows/Linux distincts gardent ainsi leurs propres
chemins sources et verrous de projet, même dans un checkout partagé.
`--java-build-dir <répertoire>` conserve le choix explicite de l'utilisateur ;
un répertoire Linux peut être choisi sous WSL. Le script d'initialisation et les
arguments exacts sont conservés dans le rapport. Les commandes Gradle directes
restent indépendantes de ce runner et gardent leurs emplacements habituels.

Si nécessaire, configurer auparavant le preset adapté avec CMake ; le runner
réutilise son type de build. Sur Windows, définir `JAVA_HOME` vers le JDK 25.
L'ancien runner PowerShell reste disponible pour les environnements MinGW qui
nécessitent un processus CTest isolé par test.
