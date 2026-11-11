# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43c — Résultat complet des contrôles planaires C/Java

#### Contexte et résultat requis

U23 demande les actions directionnelles relatives au regard de l'agent ; U25
exige les contrats natifs complets dans les bindings. L'[audit de parité](docs/kernel.md#geometry-source-parity)
identifie encore un écart précis : PlanarControlSelection contient status,
axes et frame.forward/right ; rgnSelectPlanarControls ne transporte que les axes
et regroupe invalidView/invalidInput/invalidSettings en INVALID. PlanarControls
Java reprend cette perte. Les résultats READY et neutral sont déjà distincts.

Le [raccord des sources physiques Java](docs/kernel.md#host-physical-source-java)
et le [diagnostic par épisode](docs/build.md#episode-planning-diagnostics)
sont disponibles et documentés ; le présent lot porte sur les contrôles planaires.
Résultat requis : exposer la sélection native complète et ses diagnostics, puis
qualifier ses consommateurs actuels sans recalcul de repère ou sélection en Java.
Le noyau reste propriétaire du calcul ; aucune modification d'algorithme n'est
présumée nécessaire. T172, U25 et le backlog global **17/22** restent ouverts.
Les lectures/injections et partages GroundMesh/Volume ainsi que les rotations
cardinales exactes restent au backlog ; ce résultat ne les clôt pas.

#### Faits lus et contraintes de composition

- Kernel : modules/rgn-kernel/include/rgn/world/planar_controls.h définit
  PlanarControlStatus (ready, neutral, invalidView, invalidInput, invalidSettings),
  PlanarControlAxes, PlanarControlFrame et PlanarControlSelection.
- Transport : modules/rgn-java-bindings/src/main/cpp/transport/planar_controls.cpp
  appelle selectPlanarControls une fois, réduit le résultat à RgnStatus/axes.
  navigation.h définit le format existant ; pas de détail ni frame transporté.
- Façade : rgn.motion.controls.PlanarControls.Selection n'expose que Status et
  deux axes. Les setters/paramètres publics doivent rester la source des seuils.
- Consommateurs repérés : BindingRuntimeContract, ground_contract.c,
  platform-test/minecraft/client/src/PlayerInputPort.java,
  client/test/PlayerInputContract.java et client/fabric/ConnectedClient.java.
  Ils sont actifs ; examiner builds/CI/docs avant de modifier un point d'entrée.

#### Décisions, alternatives et limites

1. Réutiliser l'unique calcul C++ et transporter ses valeurs. Le statut de
   transport et le statut détaillé de sélection sont deux responsabilités
   distinctes ; des enums décrivent ces ensembles fermés, pas un catalogue de
   chaînes. Ne pas inférer l'erreur depuis des vecteurs nuls ou recopier la
   sélection/normalisation en Java.
2. Avant code, lire formats/layouts, tests et consommateurs complets et choisir
   explicitement la transition d'API/ABI : résultat additif avec projection de
   l'appel existant sur le même calcul, ou migration coordonnée/versionnée si
   nécessaire. Ne pas agrandir silencieusement un struct consommé par un ancien
   binaire, modifier des valeurs existantes, inventer un wrapper mort ou laisser
   deux calculs concurrents. Rendre le choix, ses limites et les preuves explicites
   ici avant implémentation ; cette décision technique est déléguée.
3. Encoder tailles/alignements/offsets avec les probes C et la génération existante,
   vérifier les bornes de buffers d'arguments jextract (cap actuel 65536), traiter
   les entrées/résultats invalides sans sorties partiellement réussies. Réutiliser
   GeometryWire/NativeStatus et les propriétaires actuels ; pas de nouveau framework.

Sources primaires indépendantes consultées le 11 novembre pour cette frontière :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts, signatures et ABI de plateforme),
[Microsoft, export de DLL](https://learn.microsoft.com/en-us/cpp/build/exporting-from-a-dll?view=msvc-170)
(points d'entrée réellement exportés),
[GCC, conventions de génération](https://gcc.gnu.org/onlinedocs/gcc/Code-Gen-Options.html)
(représentation d'enums/structs et incompatibilités de conventions).
Elles étayent le protocole binaire, pas un nouvel algorithme de contrôle.
Le comportement de référence est le résultat du kernel existant.

#### Validation, stockage et fin

Fixer les noms/scopes précis dans tools/test/DEVELOPMENT.md avant tests. Trois à
cinq catégories significatives : sélection/repères, neutral et diagnostics précis,
frontière C/layouts/erreurs de protocole, consommation Java et actions du client
hors serveur. Vérifier repères différents, directions/diagonales, cas dégénérés,
seuils publics, frames retournés et contrat des anciennes projections conservées.
Régresser uniquement les consommateurs changés ; pas de campagne complète.
Pas de modification de l'adaptateur host pour masquer un résultat natif manquant.

Réutiliser les deux arbres natifs et les objets/libs actuels. Si le C change,
construire explicitement le binding/probe/tests nécessaires ; ne pas invoquer
un buildNative global qui recréerait les exécutables Kernel/Studio retirés.
Pas de nouveau package/SDK/arbre, archive brute ou téléchargement de sources.
Formatter C++ 22.1.8 write/check et nommage ciblé avec fichiers non parsés
explicites si C/C++ change ; Java formaté, idempotent et tokens conservés.
Préserver steering.txt, foxglove, FlameGraph, références et licences.

À la fin : archiver contexte, choix, preuves et limites dans docs/, actualiser
la matrice et remaining sans fermeture globale non prouvée, commit/push puis
remplacer tout ce bloc par la prochaine action réelle. Prochaine action : lire
le calcul, ses formats C/probes/génération, les consommateurs et leurs tâches
ciblées ; fixer la transition et le scope puis implémenter le résultat complet.
