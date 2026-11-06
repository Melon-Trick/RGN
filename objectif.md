# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27c — Raccord des entrées du joueur Minecraft

### Contexte et exigences

U23 demande des entrées configurables selon la vue effective,
un regard anticipé et des mouvements observés. T27a a qualifié
les entrées planaires dans le simulateur Studio. T27b a qualifié
le regard avec un saut et un parcours mixte dans Studio. Paper
a déjà confirmé le parcours d'un ArmorStand. Il reste à exercer
les entrées et l'observation d'un joueur sur un client de test
relié au banc local, avec la même autorité de mouvement.
Voir [U23](docs/navigation.md#player-input-and-gaze), le
[banc Studio](docs/studio.md#anticipatory-player-gaze) et le
[banc Paper](docs/build.md#minecraft-ground-server).

### P01 — Distinguer l'application cliente et l'observation

Comparer un adaptateur local au client, des entrées système
globales et la commande directe du corps par le serveur.
Étudier un adaptateur de test côté client qui écrit les actions
du jeu sous une autorité explicite et fournit le cap appliqué.
Paper observe les entrées reçues et les effets du mouvement.
Une confirmation de touche ne vaut pas reçu de déplacement.
La rotation de caméra et les actions restent distinctes,
avec résolution et désactivation sous une version cohérente.
Réutiliser les contrats et calculs natifs. Écarter une copie de
l'algorithme de direction en Java, les événements clavier globaux
et les écritures de position pour imiter un trajet joueur.

Les associations de touches Fabric 26.1.2 vivent côté client.
L'événement Paper expose les entrées du joueur reçues côté
serveur. Microsoft documente la composition de vue et déplacement
avec des actions indépendantes. Ces références motivent le
découpage. La compatibilité des points d'application et
d'observation doit être vérifiée pour le banc 26.1.2.
[Fabric 26.1.2, associations de touches](https://docs.fabricmc.net/26.1.2/develop/key-mappings) ·
[Paper 26.1.2, entrées reçues](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html) ·
[Microsoft, Move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game)

### P02 — Partager la conversion géométrique et vérifier le point client

La distribution Mojang 26.1.2 confirme le champ `LocalPlayer.input`,
le type `ClientInput`, les actions `Input` et la normalisation de
`KeyboardInput`. Le banc Paper existant pilote un ArmorStand par
vitesse et ne peut pas réutiliser ce geste pour un joueur.
Extraire les axes normalisés et leur quantification de Studio vers
la géométrie native, puis les exposer par un appel FFM sans état.
Studio et le client possèdent chacun leurs associations d'actions,
la fraîcheur de la vue et l'application. Écarter le partage des
classes d'hôte Studio et la duplication du calcul en Java.

L'essai client commence avec les classes de la distribution exacte
et une fenêtre de validité d'un tick. L'adaptateur restitue le
contrôle manuel hors autorité et ne fabrique aucun reçu serveur.
Le client reste un composant de développement isolé. Les sources
de P01 et les signatures et le comportement du binaire Mojang
motivent cette séparation.
[Mojang, version 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2)

### P03 — Corréler les actions et la mesure serveur

Le client exact n'envoie `ServerboundPlayerInputPacket` que
si ses actions changent. Paper fournit aussi la dernière entrée
via `Player.getCurrentInput()`. Un même état maintenu sur
plusieurs ticks ne produit donc pas un événement par commande.
Le banc connecté devra corréler la commande de l'autorité,
l'application côté client et l'observation physique serveur.
Une perte de canal ou une fenêtre expirée doit rendre les
actions neutres et laisser l'issue physique inconnue jusqu'à
une mesure suffisante. Écarter une corrélation basée sur
le nombre d'événements ou la seule égalité des touches.
[Paper, dernière entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#getCurrentInput()) ·
[Paper, événement d'entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html) ·
[Fabric, événements](https://docs.fabricmc.net/26.1.2/develop/events) ·
[Mojang, version 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2)

Le client de qualification peut réutiliser les caches locaux en
lecture. L'inventaire Windows x64 retrouve 50 des 75 bibliothèques
avec l'empreinte Mojang. Les 25 autres totalisent 9 800 424 octets.
Sur les 4 750 objets distincts de l'index, 4 737 sont présents à
la taille attendue. Les 13 autres totalisent 7 478 070 octets.
L'inventaire des objets indique une taille prévisionnelle.
Le futur lanceur doit vérifier les empreintes et borner son
cache propre. Examiner le canal Fabric/Paper comme transport
de corrélation séparé des entrées vanilla.
[Mojang, métadonnées client](https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json) ·
[Fabric, réseau](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[Paper, messages de plugin](https://docs.papermc.io/paper/dev/plugin-messaging/)

Le binaire client expose aussi le joueur courant, le focus
de la fenêtre et le vecteur de vue. Le raccord envisagé
installe le port dans le champ d'entrée du joueur local,
avant son tick, et restaure l'entrée précédente à la
déconnexion si le port en est encore le propriétaire.
Le focus et la présence du joueur font partie de la validité
de la commande. Lire le vecteur de vue du jeu évite une
conversion de convention de lacet dans l'adaptateur.

Le mod Fabric et le plugin Paper du banc compilent pour
26.1.2. Les messages bornés portent la révision d'autorité,
l'ordre et le numéro d'application. La fenêtre serveur garde
la dernière application et deux positions, et accepte le
regroupement de plusieurs applications sous un tick Paper.
Le compteur de fin de tick donne l'époque d'observation.
Le protocole ne contient aucune position provenant du mod.
Les cas sans client et la perte d'observation restent
distingués d'un déplacement qualifié. Les adaptateurs sont
compilés en mode opt-in avec des JAR Fabric locaux vérifiés.
[Protocole du banc](docs/build.md#minecraft-player-transport)

Le [lanceur connecté](docs/build.md#minecraft-connected-client)
utilise un profil et un monde jetables, avec les caches
existants en lecture et des plafonds de stockage explicites.
Le premier démarrage graphique a expiré avant la connexion.
Le binaire Mojang place son écran initial d'accessibilité
avant Quick Play. Configurer ce seul profil de test évite
de piloter une fenêtre du bureau ou d'emprunter un profil
personnel. Les références Mojang, Fabric et X.Org motivant
le lancement isolé sont réunies dans la documentation du banc.
Le deuxième essai confirme sur Paper l'avance, la commande
latérale, la diagonale et le retour au neutre. L'essai utilise
des ordres du banc pour isoler le transport et l'observation.
Les reçus de l'autorité native et la perte de contrôle en
mouvement restent à relier à ces observations.

### P04 — Révoquer l'ordre en mouvement et observer l'arrêt

Le serveur révoque l'ordre après avoir observé le déplacement
et avant la dernière application autorisée. La révocation et
la confirmation portent la même révision d'autorité et la même
séquence. Le client rend l'entrée au port manuel existant.
Paper vérifie ensuite les actions vanilla et des positions
consécutives au repos, avec un délai borné. La clôture exige
la confirmation et le repos observé. Une position stable avec
confirmation manquante laisse l'issue inconnue. Écarter le
remplacement de la révocation par un ordre neutre et le reçu
déduit du dernier état d'entrée de Paper.
[Fabric, réception et émission](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[Paper, dernier état d'entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#getCurrentInput()) ·
[RFC 5531, résultat distant sous TCP](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Le [banc de révocation](docs/build.md#minecraft-player-revocation)
confirme la libération et le repos après révocation sur Paper.
Les tests hors serveur couvrent le délai, une rupture de la suite
d'observations et une confirmation étrangère. Le raccord natif
doit tenir compte du regroupement des ticks clients dans Paper.
Le pilote ArmorStand lit et écrit une vitesse sur le serveur.
Le pilote joueur applique des actions discrètes côté client et
observe les positions du serveur. Leur comparaison demandera de
mesurer les vitesses et les contacts réellement observables.

### P05 — Dater l'état physique de chaque application

Le binaire Mojang 26.1.2 termine `LocalPlayer.tick` en envoyant
la position vanilla. Fabric publie ensuite la confirmation en
fin de tick client sur la même connexion. Paper relève la pose
et sa vitesse brute au traitement de cette confirmation, puis
reprend la mesure de fin de tick pour qualifier l'ordre. Le tick
client identifie l'application. Le tick Paper peut se répéter.
Les différences entre deux positions consécutives, l'état de
contact et les vitesses brutes permettent de choisir une
observation physique pour le reçu natif. La vitesse du client
reste un diagnostic. Écarter le calcul de vitesse par division
sur les ticks Paper, et la déduction d'une pose depuis une touche.
Cette mesure cible le sol plat et les mouvements sans correction
de position. Une politique de validation devra couvrir la
géométrie, les corrections et les délais du trajet utilisé.
[Fabric, cycle client](https://docs.fabricmc.net/26.1.2/develop/events) ·
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[RFC 9293, ordre du flux TCP](https://www.rfc-editor.org/rfc/rfc9293.html#section-2.2)

Le [banc connecté](docs/build.md#minecraft-player-kinematics)
compare 70 paires, dont quatre déplacements dans le même tick
Paper. Le maximum atteint 0,22026 bloc par tick client pour
l'écart avec la vitesse Paper. Le binaire client amortit la
vitesse horizontale après le déplacement. Le reçu de mouvement
devra distinguer le déplacement observé et la vitesse d'état
à reconstruire sous les hypothèses du modèle d'hôte.

### P06 — Reconstruire la vitesse de fin de tick au sol

Dans le client 26.1.2, le déplacement horizontal précède
l'amortissement par `0,91F × friction du bloc` dans
`LivingEntity.travelInAir`. Paper fournit la friction réelle
du support. Le banc multiplie le déplacement entre poses
corrélées par ce facteur. La borne d'erreur reprend les deux
incertitudes de position du protocole et une marge numérique
du profil. La vitesse brute client sert de comparaison à
chaque paire, avec la borne qui lui est propre. Écarter la
vitesse brute Paper et un coefficient déduit des mesures.

Le premier essai confirme les trois directions actives mais
relève un écart de 0,00584 bloc par tick lors du retour au neutre.
Le client fournit aussi son déplacement relatif horizontal sur
l'intervalle d'application pour repérer un désaccord de datation.
Une paire contradictoire reste ambiguë. La pose et l'estimation
utilisent les positions Paper. Le retour au neutre conserve son
contrat de repos indépendant des estimations pendant le freinage.
[RFC 9293, ordre du flux TCP](https://www.rfc-editor.org/rfc/rfc9293.html#section-2.2)

L'estimation vise le modèle horizontal sur support uniforme
du banc plat. La boîte du corps élargie couvre le pas maximal.
Un support absent ou différent, une collision, une variation
de hauteur ou un déplacement sous la résolution laisse la
paire sans estimation. Le banc refuse les téléportations et
les impulsions externes signalées par Paper. La géométrie
est vérifiée sous quota sans chargement de chunk.
[Mojang, client 26.1.2 vérifié](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, friction du support](https://jd.papermc.io/paper/26.1.2/org/bukkit/Material.html#getSlipperiness()) ·
[Java, précision des opérations flottantes](https://docs.oracle.com/javase/specs/jls/se25/html/jls-15.html#jls-15.17.1)

Le [second essai](docs/build.md#minecraft-player-ground-state)
valide 49 estimations et sépare une paire ambiguë pendant le
freinage. L'écart maximal des estimations reste sous la borne.
Le cas final continue de prouver le repos par l'observation Paper.

### P07 — Préparer les phases déclarées de l'hôte depuis Java

Le pont Ground accepte maintenant des endpoints complets et des
durées par phase. Un modèle partagé est sélectionné par index.
Le transport réutilise `MovementSequenceBuilder`, la validation
du corps entier et l'unique `MovementExecution`. La préparation
précède toute application. Le reçu est toujours produit par
l'hôte depuis l'état observé. Le chemin de recherche conserve ses
entrées et la séquence déclarée réutilise les mêmes quotas de
phase, de validation et de travail cumulé.

Pour le banc joueur, cette voie permet de préparer des bornes
de ticks prédites et d'en contrôler les jonctions. L'interpolation
des modèles déclaratifs conserve son contrat géométrique. La
prédiction Minecraft devra valider le mouvement réel dans la
couverture du guide entre deux bornes et vérifier l'état terminal.
Écarter un état fabriqué à partir du reçu attendu, une nouvelle
autorité Java et une trajectoire unique qui ignore les jonctions
propres au modèle discret de l'hôte.
[LaValle, actions et contraintes différentielles](https://lavalle.pl/planning/ch14.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, portée et durée de vie FFM](https://openjdk.org/jeps/454)

Le [binding déclaré](docs/build.md#ground-declared-sequence)
est vérifié sur les contrats C et Java Windows et Linux. Le banc
Java confirme deux durées distinctes, une vitesse de jonction non
nulle et une arrivée observée sous la même autorité. Le raccord du
joueur connecté reste ouvert.

### P08 — Relier une phase native au joueur connecté

Le banc prévoit deux ticks sur sol plat avec l'attribut de
locomotion du joueur et la friction vérifiée. Les états
intermédiaires du noyau délimitent les positions et vitesses
de fin de tick. Le validateur Ground couvre le corps et
l'hôte borne également le volume où le joueur peut freiner.
Le second tick donne une suite admissible au guide. Le banc
interrompt après le premier tick confirmé et garde la même
autorité jusqu'au reçu d'arrêt.

Le client acquiert le port sur une commande neutre pendant
que Paper confirme la pose de départ. L'horloge de mouvement
commence après cette admission. Le reçu d'avance utilise la
pose Paper au traitement du message et une vitesse reconstruite.
La commande d'interruption vise ensuite le même port. L'arrêt
exige sa libération, les positions stables et les ticks client
vanilla au neutre. La borne de décroissance du modèle doit
passer sous le seuil où le client annule sa vitesse horizontale.
Un résultat manquant reste inconnu pour la commande native.

Écarter une confirmation à la seule application du clavier,
le freinage par écriture serveur et le calcul de vitesse à
partir des intervalles Paper. Le client 26.1.2 fournit le calcul
de l'accélération, l'amortissement et le seuil horizontal.
[Mojang, version du client](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, tick client reçu](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[LaValle, actions et état dynamique](https://lavalle.pl/planning/ch14.pdf) ·
[RFC 5531, issue des appels distants](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Le [banc connecté](docs/build.md#minecraft-player-native-phase)
confirme le pas et l'interruption dans le noyau. Paper observe
le déplacement, le freinage et l'arrêt avant la libération
de l'autorité. Cette preuve porte sur un tick au sol plat.

### P09 — Exercer le refus et la confirmation perdue

Le banc place un obstacle de matériau connu dans le monde
jetable avant la préparation. Il exige un refus de collision
issu du noyau, puis vérifie sur Paper que le client reste
présent et immobile. Écarter un simple message de refus
avec un client absent ou un chemin effectivement publié.

Dans le cas de perte, seul le message d'application est
supprimé après la simulation du tick client. Paper observe
le déplacement vanilla. Au délai, le noyau reçoit une issue
inconnue et conserve l'identité de la commande en attente.
La révocation du port protège la suite physique. La confirmation
de libération et le repos prouvent cette protection, tandis
que l'avance reste non résolue pour le noyau. Écarter un
rejeu, un reçu déduit du repos et une destruction forcée du
plan. Les deux essais utilisent des mondes successifs avec
le même inventaire de ressources vérifié.
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Paper, blocs et état du monde](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html) ·
[RFC 5531, issue d'une commande distante](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Les [deux cas négatifs](docs/build.md#minecraft-player-native-faults)
passent sous WSL. Paper observe 24 ticks immobiles après le
refus, puis 0,210140 bloc et 24 ticks au repos après la perte
de confirmation dans le second monde. La commande 2 reste
en attente après la libération du port.

### P10 — Isoler l'observation du saut et du regard

Le banc décrit une fenêtre de déplacement avec une seule impulsion
de saut et une orientation de caméra explicite. Le client applique
ces données à son port d'entrée et laisse Minecraft intégrer le corps.
Paper doit voir l'orientation avant l'appel, puis la montée, la perte
et le retour du support. L'angle et l'appui sont lus à la fin des
ticks client reçus. Le message d'application confirme l'entrée et
porte un diagnostic tridimensionnel. Il ne remplace pas ces observations.
La validation au sol reste réservée aux ordres planaires.

Ce lot fixe la preuve d'hôte à partir d'une consigne de banc. Le
raccord suivant doit produire les consignes à partir du guide natif
et de ses appuis, comme dans Studio. Une courbe continue avec gravité
constante ne suffit pas à établir la faisabilité de l'impulsion et
de la traînée discrètes de Minecraft. Écarter le repositionnement
serveur, la copie du calcul de regard Studio en Java et l'inférence
d'une réception sur le seul message client.
[Paper, fin du tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Fabric, transport et application cliente](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[LaValle, actions et contraintes dynamiques](https://lavalle.pl/planning/ch14.pdf) ·
[Matthis et al., regard et choix des appuis](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/)

Le [banc connecté](docs/build.md#minecraft-player-jump-observation)
passe sous WSL avec 6 ticks orientés avant l'appel, 11 en l'air,
une montée de 1,252203 bloc et 24 ticks Paper au repos après
libération. Les contrats du codec, du port et de l'observation
passent sur Windows et Linux.

### P11 — Déclarer les états et enveloppes d'un hôte à ticks fixes

Un modèle immuable reçoit l'état initial et une suite bornée
d'états de fin de tick avec leur enveloppe de position balayée.
Les vitesses sont les états observables de l'hôte aux frontières.
La durée et les demandes d'avance utilisent le tick entier
comme unité. Le modèle est lié à un corps, à un monde révisé et
aux états complets qui délimitent la phase. Le validateur existant
certifie le corps, les contacts et la faisabilité à partir de la
couverture déclarée. L'autorité ne publie que des intervalles de
ticks entiers et rapproche le reçu de l'état prévu à sa frontière.
Un hôte qui tourne indépendamment peut recevoir une phase entière
en une seule commande. Il doit surveiller ses ticks intermédiaires
et signaler tout écart. Attendre un aller-retour réseau par tick
laisserait Minecraft faire avancer le saut sans contrôle au milieu
de la phase. Une dérive à la jonction exige une nouvelle prédiction.

Écarter une cubique par tick qui invente une vitesse continue,
une callback de prédiction par échantillon dans le binding et
une enveloppe bâtie à partir des seules extrémités. L'hôte fournit
la couverture réellement balayée, notamment pour une résolution
de collision par axes. Les échantillons intermédiaires fractionnaires
sont hors contrat. Une requête de couverture partielle retourne
l'union conservative des ticks concernés. Cette première unité
réutilise le contrat C++ `MovementModel` et `MovementExecution`.
[OMPL, propagation d'un contrôle](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html) ·
[LaValle, trajectoires sous contraintes dynamiques](https://lavalle.pl/planning/ch14.pdf) ·
[Box2D, pas de simulation et balayage](https://box2d.org/documentation/md_simulation.html) ·
[MuJoCo, états et intégration numérique](https://mujoco.readthedocs.io/en/stable/computation/index.html#numerical-integration)
· [Fabric, transport et simulation cliente](https://docs.fabricmc.net/26.1.2/develop/networking)

Le [modèle C++](docs/kernel.md#sampled-host-movement) passe les
19 tests ciblés sur Windows et Linux, dont quatre nouveaux cas
de couverture, refus, autorité et ressources. Le nommage des
quatre unités modifiées passe dans la base de compilation Linux.

### P12 — Transporter les traces dans la séquence Ground

Ajouter une entrée C additive et exposer ses types par jextract.
Les phases gardent leur index. Les mouvements cubiques précèdent
les mouvements échantillonnés dans le même espace d'index. Chaque
trace désigne un intervalle contigu non vide du tampon de ticks.
Les intervalles couvrent ce tampon une seule fois, dans l'ordre.
Le noyau possède la copie retenue avant la fermeture de l'arène
Java. Le validateur et le handle d'exécution restent communs.

Le plafond d'entrée couvre les enregistrements, la conversion et
la somme des plafonds de traces. Les comptes sont bornés avant
toute multiplication ou construction d'une vue. Les quotas de
séquence, de validation et d'échantillonnage gardent leur rôle.
La copie exclut les callbacks de prédiction par tick, et le contrat
additif évite de changer les tailles des structures C existantes.
Écarter une seconde séquence propriétaire et la réutilisation de
champs cubiques dont les contraintes seraient ignorées.
[OpenJDK, génération C portable par jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, durée de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[SEI CERT, bornes de tableaux C](https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/arrays-arr/arr30-c/)

Les [contrats C et Java](docs/build.md#ground-sampled-sequence)
passent sur Windows et Linux. Le cas mixte confirme le maintien
de l'autorité à la jonction, la copie des données et la réception.
Les refus couvrent les bornes, les quotas et la collision.

### P13 — Prédire et confronter chaque tick Minecraft

Le modèle hôte prend les attributs observés de locomotion, de saut
et de gravité ainsi que la friction du support. Le profil de la
version cliente fournit la traînée et les facteurs d'entrée.
Le calcul distingue l'impulsion, le déplacement et la mise à jour
de la vitesse, avec réception sur un support plan vérifié. Il
produit les états et enveloppes attendus avant toute application.
Une fenêtre neutre confirme l'appui et la pose immobile avant la
prédiction. La géométrie de support au spawn ne prouve pas que le
client a déjà effectué son premier tick de contact.
Le cas initial couvre le sol plat uniforme de la fixture et la
commande avant sans sprint. Les contacts complexes devront être
déclarés à partir de leur géométrie et de leur physique hôte.

La position Paper corrélée au numéro de tick valide la prédiction.
La vitesse et le déplacement annoncés par le client corroborent
l'application mais restent des diagnostics. Écarter un ajustement
du modèle à partir des positions déjà observées et un calcul de
vitesse basé sur l'intervalle des ticks serveur.
[Mojang, client 26.1.2 inspecté par javap](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, attributs physiques](https://jd.papermc.io/paper/26.1.2/org/bukkit/attribute/Attribute.html) ·
[LaValle, propagation par action](https://lavalle.pl/planning/ch14.pdf) ·
[MuJoCo, ordre d'intégration](https://mujoco.readthedocs.io/en/stable/computation/index.html#numerical-integration)

Le premier banc sans phase neutre a observé 0,019600 bloc
au premier tick pour 0,098000 prédit au sol. La vitesse
diagnostiquée et ce déplacement correspondent au régime aérien
du client, malgré le support géométrique déjà présent sur Paper.
Après observation au neutre, les [24 ticks Paper](docs/build.md#minecraft-player-jump-prediction)
concordent avec la trace sur les positions et le support. Les
vitesses diagnostiquées par le client concordent également.

### Critères de fin

1. Vérifier les capacités réelles du client et du serveur,
   les limites des bindings et la frontière réutilisable
   pour les commandes et leur observation.
2. Qualifier les actions d'un trajet joueur sur le banc
   local, dont les diagonales et un regard latéral, avec
   associations configurables, position et reçus observés.
3. Qualifier le retour au neutre et l'arrêt sur perte
   d'autorité ou d'observation, sans reçu d'effet inventé.
4. Exercer le regard à l'approche d'un saut si la description
   de locomotion est effectivement réalisable par le client.
   Documenter le périmètre restant pour le saut, le vol
   et les autres mouvements de l'hôte.

### Prochaine action

Préparer et admettre le saut dans le noyau à partir de la trace
du joueur. Valider le corps et la réception, puis dériver la
consigne de regard des appuis du guide. Qualifier un passage
refusé et une réception observée sous l'autorité native.
