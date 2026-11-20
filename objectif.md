# Objectif RGN

## Tâche courante — Contrat de mission et Robot en Java

U25 et U33. Le [Robot et le DSL C++](docs/architecture.md#mission-robot)
sont le contrat de référence. Cette tranche projette les conditions,
décisions, états, faits, événements, minuteries, montages, actions et
Robot dans les bindings Java. Elle qualifie l'inspection et le rejeu
bornés d'une même mission, y compris ses preuves de mouvement.

### Contrat et choix à vérifier

- Utiliser les propriétaires JNI et les formes de valeurs déjà employés
  par la bibliothèque. Les builders Java capturent des constructions
  typées et les transmettent aux propriétaires C++. Les décisions,
  ressources et effets relèvent du noyau. Comparer la déclaration
  compacte par lot et des appels fins, en préservant les diagnostics,
  les plafonds et les identités fortes. Garder le transport propre
  à chaque famille de fonctions.
- Préserver tous les porteurs d'identités, types de valeurs, états de
  refus et reçus. Couvrir les conditions AND, OR, NOT et XOR, ainsi
  que IF, THEN, ELSE IF, ELSE et l'indéterminé. Exposer le graphe,
  l'historique, les minuteries, les ports et les actions avec leurs
  confirmations et leur reprise. Reprendre le profil, le contexte,
  les observations et les preuves de mouvement déjà projetés.
- Une mission ou un Robot Java possède son handle natif et respecte
  la réentrance, le thread et les durées de vie du noyau. Les tableaux,
  chaînes et vues de callbacks empruntent le contexte d'appel. Les
  ressources capturées utilisent les propriétaires existants. Les
  références Java retenues ont une destruction explicite. Vérifier
  l'effet d'un reçu terminal avant de retirer le propriétaire physique.
- Inspecter les états, ordres, reçus et refus avec leur provenance.
  Le rejeu doit séparer la lecture des faits enregistrés de
  l'application réelle des commandes. Borner les traces et le travail
  par des limites explicites. Comparer le même scénario dans les
  deux langages et retrouver les résultats après un refus puis
  une reprise. Les traces restent opt-in.

[JNI, références locales, globales et exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[Android NDK, appels JNI et durées de vie](https://developer.android.com/ndk/guides/jni-tips) ·
[ROS 2 IDL, mappage typé et limites](https://design.ros2.org/articles/idl_interface_definition.html) ·
[W3C SCXML, traitement des entrées](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation).

Pour les conditions et décisions, les builders sont des propriétaires JNI
confinés. Chaque ajout consomme le même crédit C++ et valide la même
structure qu'un ajout natif. Un lot Java exigerait de stocker les
opérations avant leur décodage, ainsi qu'une seconde gestion des refus
et des références entre builders. Les appels fins gardent un coût JNI
linéaire dans le nombre de déclarations et une seule structure résidente.
L'évaluation emprunte le crédit et la mémoire de rappel existants.
Le résultat conserve le statut natif et, le cas échéant, la première
exception du rappel. Une décision capture une condition immuable sous
son propriétaire natif et peut l'utiliser après la fermeture de sa vue Java.

Le graphe conserve des identités distinctes pour états, événements et
faits. Les valeurs à largeur fixe reprennent les quatre variantes C++.
L'absence d'un fait se représente par une option vide et l'unité par une
valeur distincte. Les règles de type, de finitude et de publication sont
appliquées par le graphe natif à la déclaration et à l'exécution.

Les déclarations à taille variable sont des tableaux typés empruntés
pendant l'appel. Un tableau permet de déterminer le nombre de valeurs
avant la première lecture, y compris pour une écriture déclarée par
varargs. Une liste ouverte demanderait une itération dont la taille et les
callbacks viendraient de l'appelant. Le transport impose un plafond
explicite pour le scratch de traduction et prélève un crédit par valeur
traduite du crédit de construction. Le builder natif vérifie ensuite les
plafonds cumulatifs de la définition, et garde la première erreur. Les
allocations JVM et la construction du tableau par l'appelant sont
extérieures au quota natif.

Une observation Java reçoit l'entrée sélectionnée et un accès en lecture
aux faits de l'instance concernée. Le jeton de portée JNI existant protège
l'emprunt. Les accès aux faits utilisent le même crédit que la garde et
suivent la portée native jusque dans une sous-machine. Une copie complète
de tous les faits imposerait un coût proportionnel à leur nombre à chaque
garde, y compris si la garde ne lit aucun fait.
[Oracle, tableaux et références JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#array-operations) ·
[ROS 2 IDL, types de largeur fixe et séquences bornées](https://design.ros2.org/articles/idl_interface_definition.html) ·
[W3C SCXML, modèle d'événement et traitement ordonné](https://www.w3.org/TR/scxml/#events).

Les montages et les actions partagent la traduction des tableaux typés
sous quota. La définition montée et le plan d'action sont capturés par
valeur en C++ après vérification de leur propriétaire JNI. Les ports,
ressources et sorties utilisent leurs identités de schéma. Une copie
des sous-graphes ou programmes multiplierait le coût de chaque montage.
Le même arbre et les mêmes tentatives restent inspectables via le noyau.

Le transport retient l'ordre de l'action jusqu'à ce que la JVM ait
construit son résultat entier. Si la construction échoue, un appel
explicite relit l'ordre retenu sans consommer une nouvelle tentative.
Une modification est refusée tant que cet ordre est en attente de
livraison. Cette case fixe conserve le ticket émis même si l'allocation
Java manque. Un propriétaire de run vivant attend ses reçus
terminaux avant sa fermeture. Exposer un ordre sans cette case ferait
perdre la corrélation quand l'allocation Java échoue après l'émission.
[ROS 2, identités de but et reçus terminaux](https://design.ros2.org/articles/actions.html#goal-states) ·
[W3C SCXML, durée de vie d'une invocation](https://www.w3.org/TR/scxml/#invoke) ·
[Android NDK, exceptions à la frontière JNI](https://developer.android.com/ndk/guides/jni-tips#exceptions).

Le builder Robot assemble les vues Java existantes et les emprunte
pendant l'ouverture. Le propriétaire C++ capture alors la configuration,
la mission et le contexte. Les prises de mouvement gardent leurs ordres
et reçus existants. Le Robot expose leurs faits et conserve sa session
jusqu'au règlement de l'autorité et des reçus. Une façade d'exécution
autonome ajouterait une durée de vie concurrente à celle de la mission.
Le monde courant et le snapshot de planification restent deux entrées
explicites de résolution. Les ports Java empruntent les rappels et
gèrent séparément les adaptations qui doivent survivre à l'appel.
Le choix de suivi peut lire les phases préparées une par une sous
le crédit du rappel. La vue expire à son retour. Le transport reprend
les conversions d'admission, d'ordre, de reçu et d'échantillonnage
de la navigation. L'ouverture garde aussi la possibilité native
d'un Robot qui résout uniquement des actions hôte.
[Nav2, composition des serveurs et stratégies de navigation](https://docs.nav2.org/rolling/getting_started/nav2_behavior_trees/) ·
[WPILib, arbitrage et cycle de vie des commandes](https://docs.wpilib.org/en/stable/docs/software/commandbased/command-scheduler.html) ·
[Oracle JNI, références globales et locales](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references).

Le rejeu de qualification capte les reçus réellement produits
par l'hôte du banc, dans une trace bornée en mémoire. Une seconde
instance reproduit le protocole avec ces observations et une
identité d'autorité distincte. Un journal de production impliquerait
un format durable et des politiques de stockage supplémentaires.
Le banc compare la chronologie physique et la conclusion logique,
avec un compteur d'effets qui reste nul pendant le rejeu.
[Gazebo, lecture d'états enregistrés](https://gazebosim.org/api/sim/9/log.html#playback) ·
[ROS 2, rejeu ordonné et cache borné](https://github.com/ros2/rosbag2#replaying-data) ·
[W3C SCXML, cycle de sélection et d'exécution](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation).

### Validation et prochaine action

Les quinze contrats des conditions, décisions, instances et actions
passent avec `-Xcheck:jni` et l'inventaire des exports sur Windows et
Linux x64. La remise d'un ordre a aussi été exercée avec une exception
de conversion injectée.
La régénération Gradle du noyau dans WSL a été arrêtée après une
attente d'entrées-sorties. La qualification Linux relie directement
le JNI dans l'arbre configuré et charge la bibliothèque avec le même
bytecode Java que Windows.
[Conditions et décisions](docs/architecture.md#mission-decisions-java) ·
[Contrats du graphe](docs/architecture.md#mission-machine-java) ·
[Contrats des actions et montages](docs/architecture.md#mission-actions-java).

Le Robot passe les cinq catégories natives et les cinq catégories
JNI sous Windows et Linux x64. Les régressions de session et de suivi
passent. La trace de référence contient 18 commandes et leurs reçus
identiques dans les deux projections. Le rejeu utilise zéro effet
hôte. L'audit de nommage couvre les fichiers modifiés.
[Contrats du Robot et rejeu](docs/architecture.md#mission-robot-java).

Assembler les deux paquets, vérifier le chargement du même JAR
Windows et Linux et remplacer Maven Local 1.0.0. Ajouter la preuve
de qualification dans docs/ avant de clôturer ce lot et l'objectif.
