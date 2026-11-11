# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40b.2b.2 — Transport C des réparations par couche

#### Contexte et résultat requis

U04/U05/U07/U25 demandent les mêmes choix de réparation commun/profil/requête
et les mêmes extensions dans les chaînes C++ et Java, sous ressources explicites.
T15 garde IDs stables, changements immuables et refus de remesh sans mapping.
Le [socle natif par couche](docs/kernel.md#native-repair-layers), commit 9c63a0ca5,
et le [raccord C des registres](docs/kernel.md#captured-incremental-registry),
commit 30eaaea34, sont les dépendances qualifiées. Leurs décisions, alternatives,
sources et preuves sont archivées dans docs/architecture.md, docs/kernel.md et
docs/build.md. Le lot courant doit exposer ces propriétaires, pas les recopier.
P40/T172, le grand DSL et le backlog **17/22** restent ouverts.

#### État constaté et propriétaires autoritatifs

- NavigationProfileBuilder::commonRepair/repair, également dans routing(),
  possèdent les deux déclarations. Le profil prime le commun et valide aussi
  le commun surchargé. NavigationProfile::request applique l'override existant.
  Clé/ressources/révision forment une sélection entière ; absence hérite et
  zéros restent littéraux. La recherche statique est distincte.
- NavigationProfile::repairProvenance décrit origin et révision de la déclaration
  externe choisie. Les origines techniques du snapshot repair restent inchangées.
  Une demande héritée garde la provenance du choix malgré sa nouvelle révision
  effective ; un override explicite devient request à sa révision repair.
- La composition C possède une clé ouverte RgnNavigationRepairSelection ;
  options.repair et sections.incremental restent des enums historiques.
  RgnNavigationProfileSearchKeys et ResolveSectionsWithSearchKey concernent
  seulement le statique. Les anciens layouts ABI 11 ne doivent pas être modifiés.
- Les profils C conservent allowedRequestSections, distinct des droits internes
  utilisés par la dérivation native. Vérifier les permissions externes avant
  décodage d'une nouvelle clé ; ne pas élargir ces grants dans le transport.
- Les captures WithRegistries retiennent les vrais registres natifs pour
  Ground/Volume/composition ; les handles ne peuvent fermer prématurément.
  Les fixtures incremental_factory_fixture et les drivers C physiques existent.
  Leurs algorithmes/owners/grants ne doivent pas être recréés.

#### Décisions de portage et audit avant code

1. Exposer les deux rôles de déclaration et la provenance par des records/entrées
   additifs. Les méthodes C transmettent chaque rôle à son setter natif ; le choix
   de priorité reste dans NavigationProfileBuilder. Ne pas sélectionner le gagnant
   dans le binding puis seulement transmettre cette valeur.
2. Borner et charger toutes les nouvelles clés avant copie ; employer les plafonds
   de conversion, de composition et de résolution explicites. Si les anciens
   descripteurs n'offrent pas un cap de clés pour un rôle, fournir un cap public,
   jamais déduire une allocation illimitée des caractères reçus. Source/profil,
   common/profile et clé de réparation/recherche ne sont pas interchangeables.
3. Refuser les déclarations ambiguës (nouveau profil repair avec options.repair
   ou composition.repair au même rôle ; nouvelle requête avec incremental legacy
   concurrent). Un commun explicite et une surcharge de profil doivent pouvoir
   coexister. Vérifier les chemins historiques avant de définir ces règles.
4. La requête transporte un NavigationRepairOverride, avec clé/ressources et la
   révision repair déjà portée par NavigationRequest. L'héritage n'envoie aucune
   clé. Auditer les bits externes existants pour conserver le contrat du bloc
   incremental historique ; ne pas faire passer une clé repair pour une clé
   statique. Les refus précèdent décodage et publication.
5. L'inspection expose la provenance externe native séparément des origines
   techniques du snapshot. Une provenance absente ne devient pas une origine
   déduite. Aucun registre/callback dans le profil ; aucune autorité renouvelée.

Alternatives écartées : modifier un layout existant, choisir les couches dans
Java/C, une nouvelle résolution de politique ou réutiliser le paramètre de clé
statique. Les noms/layouts finaux restent à préciser après lecture des chemins
AssembleWithSearchKeys, composeProfile, resolve et ResolveSectionsWithSearchKey.
Les dépendants C++ doivent être reconstruits contre les nouvelles valeurs
natives ; les vieux binaires ne prouvent pas le fonctionnement du nouveau portage.

Sources primaires de départ, trois travaux indépendants :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI et durée des scopes/upcalls),
[ROS 2 Parameter API design](https://design.ros2.org/articles/ros_parameters.html)
(document de conception : groupes typés, validation et refus atomiques).
La priorité native est motivée aussi par
[Spring Boot external configuration](https://docs.spring.io/spring-boot/reference/features/external-config.html).
Ces références ne spécifient pas l'ABI RGN : documenter avant code le contrat
retenu, les alternatives et les limites comme nos déductions.

#### Prochaine action et critères de fin

1. Auditer navigation_profile.cpp/navigation_request.cpp/navigation_sections.cpp,
   leurs records publics et les consommateurs C/FFM de génération. Préciser ici
   les descripteurs, caps, bits et ambiguïtés avant implementation.
2. Implémenter les entrées additives avec les propriétaires natifs existants.
   Tester priorité/héritage, provenance, révisions, refus avant décodage, clés
   absentes et quotas sur toutes les déclarations, même surchargées.
3. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation : trois à cinq
   catégories ciblées et régressions directes seulement. Choisir des clés
   distinctes par rôle et vérifier leurs vraies factories, réparations et
   commandes/reçus Ground/Volume/mixte. Une clé stockée mais inutilisée est
   insuffisante. Windows/Linux, mêmes arbres ; formatter épinglé write/check,
   naming par compdb et fichiers non parsés explicitement signalés.
4. Archiver les résultats dans docs/, commit/push segmentés puis remplacer ce
   bloc. Poursuivre la génération FFM et la façade Java complète du registre
   incrémental et de ces choix, avec durées des callbacks, diagnostics par
   session et parcours physiques. Vérifier le plafond d'arguments jextract.

#### Contraintes et continuité

C++ autoritatif, pas de calcul natif recopié en Java ; runtime indépendant de
Studio/profilage/hôte. Distinguer work/grantWork, PMR/scratch, wire et VM/hôte/
allocateur ; aucun RSS plafonné déduit des bytes logiques. Les mutations C
possèdent un candidat explicite par épisode ; elles ne qualifient pas un
appelant C++ qui conserve la même adresse de WorkBudget entre épisodes.
Cette limite reste visible dans docs/ ; ne pas créer une API artificielle ou
un grant supplémentaire pour obtenir une qualification trompeuse.
Pas de retry/fallback/quota implicite, copie SDK, campagne globale ou cache/
profil runtime implicite. L'édition utilisateur docs/edgn/steering.txt reste
hors modifications et index. L'objectif complet reste actif.
