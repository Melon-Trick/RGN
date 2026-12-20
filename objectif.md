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

## Avancement — 2 lots validés sur 8

- [x] A0 — [Audit initial des duplications et revue des responsabilités](docs/evidence/autonomy-ownership.md). Le [périmètre et les exclusions](docs/evidence/autonomy-baseline.md) couvrent les 1 353 fichiers examinés à la révision de référence.
- [x] P0.1 — Trajet standard, trois validations sur trois.
  - [x] [Contrat C++ et preuve terminale](docs/cpp/missions/journey.md).
  - [x] [Annulation, reçus, quotas, isolation et mesures natives](docs/evidence/autonomy-journey.md).
  - [x] [Contrat Java](docs/java/missions/journey.md), [parité, coût et FlameGraphs avant/après](docs/evidence/autonomy-java-journey.md). Les quatre traces concordent sur 18 commandes et reçus sous Windows et Linux.
- [ ] P0.2 — Stabilité des commandes et raccords physiques.
- [ ] P0.3 — Destination persistante entre fenêtres.
- [ ] P0.4 — Rejeu et première divergence.
- [ ] P1.1 — Découverte de transitions et profils.
- [ ] P1.2 — Budgets et traitement par lots.
- [ ] P2 — Calibration et inspection.

## Travail actif — P0.2, stabilité des commandes

La projection planaire choisit parmi quatre ou huit directions selon la vue à cet instant. Sa tolérance départage les candidats proches dans un ordre fixe. Elle ignore les axes effectivement appliqués au pas précédent. Une oscillation près d'une frontière peut donc produire des alternances. Le relevé Voyager ne permet pas de lui attribuer les inversions observées.

- [x] [Témoin natif et FlameGraph](docs/evidence/autonomy-controls.md). À 20 Hz, 21 changements par trajet recouvrent 10 pressions isolées en discret et 20 inversions en continu. Les 18 trajets synthétiques arrivent sans retard au raccord. L'hôte porte encore le veto sur le témoin.
- [ ] Comparer la projection existante à une politique facultative liée au corps. Tester le maintien borné à partir de la commande **confirmée**, le relâchement immédiat sur danger et le respect des limites physiques. Comparer les contrôles continus et discrets sous plusieurs cadences. Vérifier les reçus retardés ou refusés.
- [ ] Après validation native, exposer la politique en Java, comparer les traces et publier les coûts, les FlameGraphs et les limites observées.

Conserver le choix instantané comme référence. Une temporisation fixe risque de retarder une inversion volontaire. [MathWorks](https://uk.mathworks.com/help/simulink/slref/relay.html) décrit des seuils distincts pour entrer et sortir d'un état. [WPILib](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/filters/slew-rate-limiter.html) distingue limitation de variation et filtrage passe-bas et précise que chaque flux garde son état. [Nav2](https://github.com/ros-navigation/navigation2/blob/main/nav2_velocity_smoother/src/velocity_smoother.cpp) illustre la prise en compte du retour mesuré, des limites d'accélération et de l'expiration des commandes. Ces pistes doivent être départagées par le témoin avant de choisir les paramètres publics.

## Lots à livrer dans l'ordre

| Lot | Besoin et décision à mettre en œuvre | Preuve de sortie |
|---|---|---|
| P0.2 | Réduire les inversions sans ralentir les raccords. Composer la projection instantanée avec une politique temporelle facultative par corps, fondée sur l'état mesuré, la réponse, le coût d'inversion et la phase suivante. Préserver élan, contacts, transitions protégées, orientation et limites angulaires. Libérer le maintien sur danger, changement d'autorité ou discontinuité. | Comparer axes discrets et commandes continues sur les mêmes raccords, orientations et cadences. Mesurer pressions isolées, inversions, arrêts, précision et arrivées. Tester commandes refusées, retardées et reprise manuelle. |
| P0.3 | Conserver la destination à travers les fenêtres. Réutiliser raccord, réparation locale, réancrage ou arrêt confirmé selon la validité des preuves. Anticiper avec vitesse, freinage et délai mesuré. Protéger fenêtre active et successeur, évincer uniquement les données libérables, rejeter les résultats périmés et borner les reprises sans progrès. | Obstacle futur, faible puis forte déviation, changement de milieu, région absente et remeshing sans correspondance. Vérifier que la fin locale ne clôt pas le trajet, que l'autorité reste unique et que la mémoire plafonne. |
| P0.4 | Rendre une divergence reproductible. Étendre le comparateur Robot avec scénario versionné, configuration résolue, géométrie, événements, commandes, reçus, cadence, observations et données manquantes. | Trouver la première divergence hors application, comparer C++ et Java et simuler séparément en boucle fermée. Une nouvelle commande exige une nouvelle observation ou une simulation identifiée. Qualifier les effets réels sur l'hôte. |
| P1.1 | Supprimer les seuils clients redondants. Découvrir à la demande les transitions des modèles sélectionnés, conserver les variantes terminales pertinentes, borner sans éliminer de candidat réalisable, valider le corps entier et invalider les preuves dépendantes. Prévoir des profils équilibré, réactif, précis, naturel, rapide et mémoire réduite, développables en paramètres explicites. | Une transition de 2,09 unités demeure candidate si le modèle autorise 2,3. Valider ensuite élan, appui et dégagement. Deux profils sur la même carte produisent des choix distincts sans éditer le graphe. Tester couverture incomplète et capacité refusée. |
| P1.2 | Répartir temps, crédits et octets sous plafonds explicites. Comparer les appels unitaires aux lots de propositions et de bornes indépendantes après attribution du coût. Conserver ordre, arrêt du consommateur, erreurs, durées de vie et subdivisions paresseuses. | Gain reproductible sur plusieurs charges et sorties équivalentes. Vérifier annulation anticipée, faute de callback, quotas et première commande. Écarter les chemins expérimentaux sans gain démontré. |
| P2 | Calibrer facultativement freinage, réponse, dérive et latence à partir des couples observés. Exiger une autorisation pour toute manœuvre active. Présenter dans l'inspecteur Studio les options, refus, décision, action réelle et première divergence. | Confiance et domaine de validité visibles. Calibration et détail désactivables. Trace bornée, mode agrégé léger et aucune collecte disque implicite. |

## Validation et profilage obligatoires

1. Pour chaque changement d'exécution, capturer **FlameGraph avant et après** sur la même charge avec symboles, mêmes données, profils, révisions et périmètre. Inclure la voie Java/JNI dès qu'elle est touchée. Utiliser [l'outillage épinglé](tools/profiling/README.md). Identifier fonctions chaudes, nombre d'appels et travail évité. Distinguer coût inclusif et exclusif. Documenter la complexité en temps et espace de chaque optimisation dans le code.
2. Mesurer séparément en Release après échauffement, par séries appariées. Si le banc résout le chemin de la bibliothèque dans la boucle, employer exactement le même chemin absolu dans les deux séries. Publier médiane et p95 jusqu'à la première commande et au premier mouvement observé, CPU, allocations, pics et résidence, travail et arrivées, échecs compris. Ventiler capture, topologie, recherche, préparation, lissage, admission, callbacks et transferts JNI. Préciser configuration, répétitions et bruit. Une flamme Debug sert au diagnostic.
3. Exécuter uniquement les tests concernés, avec trois à cinq variantes par catégorie pertinente et les régressions des contrats partagés. Comparer commandes, états, preuves, refus, travail et tolérances déclarées. Retirer immédiatement tout changement qui casse une garantie. Garder uniquement les résultats compacts et supprimer les captures temporaires du lot.
4. Livrer sept scénarios SDK avec version courte, configuration explicite équivalente, rejeu et cas négatif. Couvrir marche/virage/saut/réception discrets, robot différentiel et obstacle mobile, drone sous plafond, transfert volume–surface, monde diffusé, deux corps sur carte partagée, panne et perte de contrôle. Tester les contraintes de chaque actionneur déclaré, notamment cadence, saturation, poussée et orientation.
5. Fermer l'objectif après comparaison sur deux intégrations réellement distinctes avec mesure du code d'orchestration retiré. Documenter les limites et résultats en anglais dans `docs/`. À chaque lot validé, déplacer ses décisions et preuves vers la documentation, retirer sa fiche active de ce fichier et passer au suivant. Commit et push par responsabilité.
