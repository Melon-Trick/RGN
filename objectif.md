# RGN Autonomy et audit des duplications

## Résultat attendu

Un intégrateur décrit le monde, le corps, les mouvements autorisés, les observations et les actionneurs. Il donne une destination au DSL. RGN pilote le trajet jusqu'à l'arrivée observée, l'arrêt confirmé ou un refus explicable. Viser moins de 100 lignes de configuration pour un premier trajet robuste par langage. Publier séparément le coût des adaptateurs, des règles métier et des tests.

Le retour Voyager du 20 décembre 2026 concerne la révision `7c99ded39`. Sur son relevé, 1 020 états ont donné 15 685 propositions. Le travail est passé de 336 457 à 323 951 crédits avec environ 0,73 s jusqu'à la première commande. Sur 242 ticks à 20 Hz, l'intégrateur rapporte 12 sauts, 95 changements d'axes et 11 pressions latérales isolées. Ces observations motivent la mesure de la latence et des oscillations. Leur attribution à JNI, à la validation ou au client reste à établir. La pièce fournie décrit le cas sans trace brute. Utiliser un témoin synthétique déclaré comme tel en attendant un rejeu exploitable.

## Décisions de composition

- **C++ d'abord pour chaque lot.** Implémenter et vérifier le comportement via le DSL natif, puis le transporter par JNI et le DSL public Java. Comparer les deux traces à entrées égales. Les autres bindings pourront réutiliser le contrat natif. Garder la compatibilité des appels bas niveau.
- **Un seul propriétaire par responsabilité.** Partir de `RobotBuilder`, de la mission et de `RobotHost` pour ouvrir un trajet standard. `Robot::nextAction` orchestre déjà la session, sa planification et son admission. `MovementExecution` conserve l'autorité physique. Réutiliser les registres et les profils résolus. Justifier chaque nouveau type par un besoin absent du contrat existant.
- **La frontière hôte reste explicite.** L'hôte possède l'horloge, les révisions, la perception, les collisions spécifiques, la priorité manuelle et l'application réelle. RGN vérifie les preuves disponibles et signale les données inconnues. L'hôte contrôle encore la priorité juste avant l'effet. Chaque commande a une identité et s'applique au plus une fois. Un reçu incertain conserve son propriétaire jusqu'à réconciliation.
- **Trois niveaux composables.** Proposer un trajet déclaratif, des politiques remplaçables séparément et l'accès direct aux primitives. Rendre la configuration effective immuable, inspectable, versionnée et reproductible. Sélection explicite des mouvements par profil. Refuser les doublons, les dépendances manquantes et les assemblages incompatibles à la construction. Garder les particularités des jeux et des appareils chez l'hôte.
- **Mémoire et travail bornés.** Partager les instantanés immuables et isoler les états par corps. Respecter les plafonds de l'application, les contrats d'emprunt et le fil autorisé. Un budget épuisé, un manque de données et une impasse sont des résultats distincts. Aucune écriture de trace ou reconstruction implicite en production.

Ces décisions s'appuient sur les contrats existants de [mission](docs/cpp/missions/README.md), de [navigation](docs/cpp/navigation/README.md), de [contrôle](docs/cpp/control/README.md) et de [coordination](docs/cpp/coordination/README.md). Pour une nouvelle décision d'algorithme ou d'architecture, consigner le problème, les alternatives, les compromis et au moins trois références solides dans le lot actif.

## Avancement — 6 lots validés sur 8

- [x] A0 — [Audit initial des duplications et revue des responsabilités](docs/evidence/autonomy-ownership.md). Le [périmètre et les exclusions](docs/evidence/autonomy-baseline.md) couvrent les 1 353 fichiers examinés à la révision de référence.
- [x] P0.1 — Trajet standard, trois validations sur trois.
  - [x] [Contrat C++ et preuve terminale](docs/cpp/missions/journey.md).
  - [x] [Annulation, reçus, quotas, isolation et mesures natives](docs/evidence/autonomy-journey.md).
  - [x] [Contrat Java](docs/java/missions/journey.md), [parité, coût et FlameGraphs avant/après](docs/evidence/autonomy-java-journey.md). Les quatre traces concordent sur 18 commandes et reçus sous Windows et Linux.
- [x] P0.2 — Stabilisation planaire facultative, trois validations sur trois.
  - [x] [Témoin et comparaison des commandes](docs/evidence/autonomy-controls.md), trois cadences et trois repères.
  - [x] [Politique C++](docs/cpp/control/planar-drive.md), 10 catégories sous Windows et Linux.
  - [x] [Binding Java](docs/java/control/planar-drive.md), 2 520 décisions identiques par plateforme. Les [mesures JNI](docs/evidence/autonomy-controls.md) identifient le coût des recherches de champs à revoir dans P1.2.
- [x] P0.3 — Destination persistante entre fenêtres, cinq validations sur cinq.
  - [x] [Inventaire et 21 contrôles des primitives régionales](docs/evidence/autonomy-regional.md#baseline-contracts).
  - [x] [Témoin natif sur trois fenêtres](docs/evidence/autonomy-regional.md#windows-x64-release-baseline), six parcours avec mesures des crédits, allocations et résidence.
  - [x] [Priorité des régions](docs/cpp/coordination/README.md#when-to-request-the-next-region) et [trajet Robot C++](docs/cpp/missions/regional.md). Un ticket jusqu'à la destination, 75 commandes comparées.
  - [x] [Raccord, reprise, transfert de milieu et libération](docs/evidence/autonomy-regional.md#native-regional-recovery). 70 contrôles natifs ciblés par plateforme après correction du dernier rapport.
  - [x] [Binding Java](docs/java/missions/regional.md), [mesures et FlameGraphs](docs/evidence/autonomy-regional.md#java-regional-journeys). Sur Windows et Linux, 17 contrôles Java/JNI, 189 effets comparés entre pilotes Java et 54 commandes et observations régionales concordantes entre C++ et Java.
- [ ] P0.4 — Rejeu et première divergence, quatre validations sur cinq.
- [x] P1.1 — Découverte de transitions et profils, cinq validations sur cinq.
  - [x] [Isoler le filtre de génération](docs/evidence/autonomy-reach.md) sur six cas C++ et mesurer le témoin. Une limite explicite de 2 écarte le déplacement de 2,09 que la préparation physique accepte avec une portée de 2,3.
  - [x] [Déduire la portée de la déclaration effective](docs/cpp/world/README.md#derive-reach-from-the-selected-movement) en C++. [25 tests par plateforme et mesures](docs/evidence/autonomy-reach.md#model-derived-reach). Garder les restrictions explicites et les plafonds de requête. Tester les remplacements de profil, les mouvements opaques et les métriques projetées.
  - [x] [Variantes, révisions, couverture et capacité sur Ground et Volume](docs/evidence/autonomy-reach.md#dense-ground-and-sparse-volume). Sur 256 états, 186 propositions spatiales et 510 en mode projeté avec la même mémoire résidente. Les variantes sont fournies par l’hôte.
  - [x] [Six profils natifs développés en paramètres vérifiables](docs/cpp/navigation/README.md#choose-a-preset). [Trois trajets et 1 548 exécutions simulées](docs/evidence/autonomy-profiles.md#six-native-presets). Sur le même graphe, le choix passe de 1,5 à 1 seconde selon l’objectif.
    - [x] [Préserver l’anticipation adaptative à la capture](docs/evidence/autonomy-profiles.md). Trois couches et 27 contrôles par plateforme, avec FlameGraphs avant et après.
  - [x] [Composition Java et exemples](docs/java/navigation/README.md#choose-a-preset). [Parité et mesures JNI](docs/evidence/autonomy-profiles.md#java-profile-parity).
    - [x] [Portée automatique du catalogue Java](docs/java/world/README.md#derive-reach-from-the-selected-movement). [Mesures JNI et parité Ground](docs/evidence/autonomy-reach.md#java-selection-and-ground-parity). Quinze contrôles ciblés et 488 exports par plateforme.
    - [x] Six profils comparés à leurs déclarations explicites et choix de durée concordants. 30 contrôles C++ et 30 Java/JNI par plateforme.
- [x] P1.2 — Budgets et traitement par lots, quatre validations sur quatre.
  - [x] [Attribution des coûts et bornes cubiques](docs/evidence/autonomy-budgets.md). Trois trajets, 38 à 47 % de réduction médiane appariée du délai natif simulé avant la première commande.
  - [x] [Tranches C++ et Java](docs/evidence/autonomy-budgets.md#cooperative-planning-frames) pour les plans, les sessions et les raffinements. [Robot et acquisition régionale](docs/evidence/autonomy-budgets.md#robot-planning-polls), 21 catégories C++ et 23 JNI par plateforme. Les chargements tardifs reprennent sous les plafonds initiaux.
  - [x] [Lots de bornes indépendantes](docs/evidence/autonomy-budgets.md#native-interval-batches). Ordre, préfixes et crédits conservés. Appel unitaire disponible.
  - [x] [Parité et mesures Java](docs/evidence/autonomy-budgets.md#java-batch-comparison). Gain médian apparié de 23 à 39 % sur trois charges à intervalles multiples. Les [décisions et références](docs/evidence/autonomy-budgets.md#scheduling-and-transfer-decisions) sont dans la documentation.
- [ ] P2 — Calibration et inspection, quatre validations sur cinq.

## Qualification hôte en attente — P0.4, rejeu et première divergence

Le comparateur Robot couvre les trajets standard, régionaux et le contrôle planaire. `RobotTraceWriter` et `RobotReplay` traitent les entrées physiques du trajet dans le noyau C++. Le curseur `CoordinationReplay` reste propriétaire des autorisations d'un calendrier coordonné. Le retour Voyager ne contient que des agrégats. Distinguer les scénarios synthétiques des captures réelles.

**Décision de comparaison et de reprise.** Conserver l'ordre des entrées. Un diff qui réaligne des commandes semblables peut associer le mauvais reçu. Identifier les événements par séquence et temps de simulation, vérifier la complétude avant d'accepter une égalité et conserver les lacunes. La branche de rejeu s'arrête au premier désaccord. Continuer exige un modèle identifié qui fait avancer l'état. Cette séparation coûte une description des entrées hôte et de leur chronologie. Elle permet un diagnostic hors application sans publier d'effet réel. Les références retenues sont les séquences et horodatages de [MCAP](https://mcap.dev/spec), les horloges de lecture de [rosbag2](https://github.com/ros2/rosbag2) et les points de communication de la [co-simulation FMI](https://fmi-standard.org/docs/3.0.2/). Aucune dépendance ajoutée.

**Décision Java/JNI.** Garder un seul format, écrit et vérifié par le C++. Pour la capture facultative, allouer une fois un tampon natif borné dans le propriétaire du trajet et exporter les octets utilisés sur demande. Pour le rejeu, vérifier la taille puis copier le tableau dans une session de diagnostic sans cible physique. Plafonner aussi les événements, les crédits et les copies. Le coût d'une copie à la frontière évite un pointeur Java conservé entre deux ticks ou un second encodeur. Mesurer ce coût avec le pilote explicite. Voir les [transferts de régions de tableaux JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#getprimitivetypearrayregion-routines), la [durée des références JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references) et les [compromis des tampons directs](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/ByteBuffer.html).

- [x] [Qualifier le comparateur existant avec des divergences injectées](docs/evidence/autonomy-replay.md). Premier écart de valeur, d'ordre ou de longueur, y compris les traces incomplètes. Cinq tests et trois comparaisons par plateforme.
- [x] [Capture C++ versionnée et bornée](docs/cpp/missions/replay.md) avec unités, configuration résolue, géométrie, révisions, cadence, événements externes, observations, commandes, reçus et lacunes explicites. [Mesures et FlameGraphs](docs/evidence/autonomy-replay.md#native-capture-cost).
- [x] [Rejeu hors application](docs/evidence/autonomy-replay.md#offline-flight-witness). Captures Windows et Linux identiques sur 14 344 octets et relues dans les deux sens. Zéro reçu consommé après un refus au premier enregistrement ou une commande différente au septième.
- [x] [Comparer le binding Java au témoin C++](docs/evidence/autonomy-java-replay.md#cross-language-recording-and-first-divergence). Versions, limites et tolérances contrôlées. [Mesures et FlameGraphs](docs/evidence/autonomy-java-replay.md#capture-cost-through-jni).
  - [x] [Témoin Java/JNI sans capture](docs/evidence/autonomy-java-replay.md). Le pilote explicite réutilise la boucle du contrat standard. Compilation Gradle et quatre modes vérifiés sur les deux plateformes.
  - [x] [Capture et rejeu isolé](docs/java/missions/replay.md) sous Windows et Linux. Les 44 enregistrements et 18 reçus du vol concordent. Les divergences injectées aux rangs 1 et 7 interrompent le rejeu sans consommer de reçu.
- [ ] Évaluer les nouvelles commandes séparément dans une boucle fermée avec actionneur identifié. Documenter les limites et la qualification sur hôte réel.
  - [x] [Simulation C++ en boucle fermée](docs/evidence/autonomy-replay.md#closed-loop-simulation) avec trois durées de vol à 16 Hz. Aucun reçu historique utilisé.
  - [ ] Vérifier les effets sur hôte réel à partir d'une capture exploitable. Le témoin synthétique ne valide pas l'intégration Voyager.

## Travail actif — P2, calibration et inspection

Un intégrateur doit pouvoir distinguer trajectoire prévue, commande proposée, effet appliqué et observation ultérieure. La durée entre commande et observation peut inclure plusieurs délais. Ne pas attribuer arbitrairement ce temps à l'actionneur. Les prévisions physiques et les autorisations restent indépendantes de la qualité des mesures.

**Décision de mesure.** Commencer par une calibration passive, facultative, sans écriture sur disque. Réutiliser les identités d'exécution et de séquence, les observations et les reçus réconciliés. Isoler les changements de corps, de repère, de modèle, d'horloge ou de révision. Conserver des agrégats bornés et rendre visibles les données absentes. Une estimation de latence physique exige des horodatages comparables ou une expérience identifiée. Une manœuvre active exige une autorisation explicite, limitée et révocable. Comparer les erreurs sur des parcours distincts, sans traiter des ticks voisins comme des essais indépendants. Voir les [essais instrumentés WPILib](https://docs.wpilib.org/en/latest/docs/software/advanced-controls/system-identification/creating-routine.html), les [risques des séries corrélées selon le NIST](https://www.itl.nist.gov/div898/handbook/eda/section2/eda251.htm) et l'[estimation du retard d'entrée chez MathWorks](https://www.mathworks.com/help/ident/ug/preliminary-step-estimating-model-orders-and-input-delays.html).

- [x] [Inventorier les preuves déjà disponibles et les limites](docs/evidence/autonomy-calibration.md). Le rejeu ordonné et le panneau Inspection existent. Une prédiction seule ne prouve aucun effet.
- [x] [Calibration passive C++](docs/cpp/navigation/calibration.md). [Onze contrôles par plateforme et 4 400 trajets mesurés](docs/evidence/autonomy-calibration.md#native-calibration). Réponse, freinage, dérive et délai sur trois axes, puis évaluation sur un autre trajet. Écart excessif et extrapolation bloquent la validation.
- [x] [Binding Java](docs/java/navigation/calibration.md). [Dix catégories JNI par plateforme](docs/evidence/autonomy-calibration.md#java-calibration), douze estimations et niveaux de confiance identiques au C++. Sur 1 260 trajets, surcoût médian apparié de 453 µs en agrégé et 506 µs avec détail. Collecte facultative.
- [x] [Inspection par segment dans Studio](docs/evidence/autonomy-studio.md). Offres et refus observés, coût du chemin retenu, guide après lissage, reçus et première divergence. Six contrôles noyau et dix Studio par plateforme. [Mesures et FlameGraphs](docs/evidence/autonomy-studio.md#runtime-cost) avec et sans collecte.
- [ ] Qualifier les sept scénarios SDK et comparer deux intégrations distinctes. **3/7 scénarios validés** avec version courte, configuration explicite, rejeu et contrôle négatif en C++ puis en Java.
  - [ ] Personnage à commandes discrètes — marche, virage, saut et réception depuis plusieurs orientations.
  - [ ] Robot différentiel — rayon de braquage, obstacle mobile et arrêt confirmé.
  - [x] Drone — [C++](docs/cpp/missions/drone.md) et [Java](docs/java/missions/drone.md). [357 commandes et observations concordantes par plateforme et FlameGraphs](docs/evidence/autonomy-drone.md). Trois hauteurs franchissent le plafond avant la montée. La quatrième est refusée avant toute commande. Rejeu isolé des quatre cas.
  - [ ] Terrain mixte — transfert volume vers surface avec et sans appui initial, refus sans preuve de sortie.
  - [ ] Monde diffusé — traversée sous plafond mémoire, région absente et impasse distinctes.
  - [x] Deux corps sur une carte — [C++](docs/cpp/missions/shared-flight.md) et [Java](docs/java/missions/shared-flight.md). [938 effets identiques par plateforme, coûts et FlameGraphs](docs/evidence/autonomy-shared.md). Deux autorités simultanées dans des couloirs séparés, refus de hauteur et d’accélération sans effet sur l’autre trajet, ordre inversé et rejeu isolé.
  - [x] Panne ou perte de contrôle — [C++](docs/cpp/missions/control-loss.md) et [Java](docs/java/missions/control-loss.md). [Rejeu commun et FlameGraphs](docs/evidence/autonomy-faults.md). Reçu perdu, révision périmée, commande refusée et reprise manuelle. Dix contrôles natifs et neuf Java par plateforme, sans double application.
  - [ ] Comparer les lignes d'orchestration retirées sur deux intégrations réelles distinctes. Les simulations ne suffisent pas.

## Lots à livrer dans l'ordre

| Lot | Besoin et décision à mettre en œuvre | Preuve de sortie |
|---|---|---|
| P0.4 | Rendre une divergence reproductible. Étendre le comparateur Robot avec scénario versionné, configuration résolue, géométrie, événements, commandes, reçus, cadence, observations et données manquantes. | Trouver la première divergence hors application, comparer C++ et Java et simuler séparément en boucle fermée. Une nouvelle commande exige une nouvelle observation ou une simulation identifiée. Qualifier les effets réels sur l'hôte. |
| P2 | Calibrer facultativement freinage, réponse, dérive et latence à partir des couples observés. Exiger une autorisation pour toute manœuvre active. Présenter dans l'inspecteur Studio les options, refus, décision, action réelle et première divergence. | Confiance et domaine de validité visibles. Calibration et détail désactivables. Trace bornée, mode agrégé léger et aucune collecte disque implicite. |

## Validation et profilage obligatoires

1. Pour chaque changement d'exécution, capturer **FlameGraph avant et après** sur la même charge avec symboles, mêmes données, profils, révisions et périmètre. Inclure la voie Java/JNI dès qu'elle est touchée. Utiliser [l'outillage épinglé](tools/profiling/README.md). Identifier fonctions chaudes, nombre d'appels et travail évité. Distinguer coût inclusif et exclusif. Documenter la complexité en temps et espace de chaque optimisation dans le code.
2. Mesurer séparément en Release après échauffement, par séries appariées. Si le banc résout le chemin de la bibliothèque dans la boucle, employer exactement le même chemin absolu dans les deux séries. Publier médiane et p95 jusqu'à la première commande et au premier mouvement observé, CPU, allocations, pics et résidence, travail et arrivées, échecs compris. Ventiler capture, topologie, recherche, préparation, lissage, admission, callbacks et transferts JNI. Préciser configuration, répétitions et bruit. Une flamme Debug sert au diagnostic.
3. Exécuter uniquement les tests concernés, avec trois à cinq variantes par catégorie pertinente et les régressions des contrats partagés. Comparer commandes, états, preuves, refus, travail et tolérances déclarées. Retirer immédiatement tout changement qui casse une garantie. Garder uniquement les résultats compacts et supprimer les captures temporaires du lot.
4. Livrer sept scénarios SDK avec version courte, configuration explicite équivalente, rejeu et cas négatif. Couvrir marche/virage/saut/réception discrets, robot différentiel et obstacle mobile, drone sous plafond, transfert volume–surface, monde diffusé, deux corps sur carte partagée, panne et perte de contrôle. Tester les contraintes de chaque actionneur déclaré, notamment cadence, saturation, poussée et orientation.
5. Fermer l'objectif après comparaison sur deux intégrations réellement distinctes avec mesure du code d'orchestration retiré. Documenter les limites et résultats en anglais dans `docs/`. À chaque lot validé, déplacer ses décisions et preuves vers la documentation, retirer sa fiche active de ce fichier et passer au suivant. Commit et push par responsabilité.
