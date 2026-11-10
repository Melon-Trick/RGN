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
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations publiques commune/par profil et ressources bornées. U20 garde les
mouvements et requêtes physiques chez l'hôte. T172 complet et le backlog 17/22
restent la cible ; cinq obligations globales ouvertes, aucune réduction aux témoins.

Les bases sont [le profil C++](docs/kernel.md#native-profile-following-chain),
[la requête](docs/kernel.md#native-agent-request), [le contexte possédé](docs/kernel.md#native-navigation-context),
[l'assemblage commun](docs/build.md#common-profile-assembly),
[le contexte orienté natif](docs/build.md#oriented-native-context) et
[le binding C des mondes](docs/build.md#oriented-context-world-transport), avec
[les décisions sourcées](docs/architecture.md#oriented-context-world-transport).
Le contrat C est la base de cette tâche Java, pas une preuve de façade déjà disponible.

### Action courante — P36f1c — binding Java des services de monde orienté

#### Écart courant

AgentPlanRequest.World représente seulement révision/gravité/validator. Le
transport C sait déjà configurer suivi/pose live ou pose de snapshot dans les
owners existants, et accepte le profil orienté avant de contrôler capacités/frame
à l'ouverture. Il manque le nouvel agrégat/symbole dans la whitelist/probe FFM,
les options Java de World et leur rétention dans les arènes de requête.
Les JVM de régression qualifient les anciennes entrées et le moment du refus,
pas une navigation orientée exposée par cette façade encore absente.

#### Décisions avant code

1. Étendre le record World avec Optional<OrientedFollowing.Binding> et
   Optional<OrientedFollowing.PoseSampler>, exclusifs, non nuls comme Optional.
   Le constructeur existant à trois champs exprime leur absence structurelle.
   Le modèle, le profil et les callbacks restent séparés. in/planning sélectionnent
   le rôle natif ; pas de rôle brut public ni calcul de pose/suivi en Java.
2. NativeAgentPlanRequest.world passe par rgnAgentRequestBindWorld pour les deux
   rôles et toute entrée, y compris sans service orienté. Réutiliser Payload,
   HostCallbacks et arènes staged/current/planning. Le code C++ existant reste
   propriétaire de la publication atomique, des frames, erreurs et capacités.
   Préparer les nouveaux stubs avant l'appel ; refus ferme seulement staged.
   Succès publie l'arène du rôle puis retire l'ancienne. Les dépendants empêchent
   mutation/fermeture, sans retirer les callbacks. Pas d'historique de scopes.
3. Réutiliser OrientedFollowingWire.writeBinding/writeSnapshotPose. Adapter le
   writer interne de binding à SegmentAllocator si nécessaire (Arena le fournit
   déjà) pour faire passer son descripteur par le Payload agrégé de requête.
   Le cap de Binding borne aussi ses buffers de callbacks ; métadonnées fixes
   JDK/stubs/contrôles restent distinctes. Ne pas allouer le descripteur directement
   dans Arena en contournant le cap global. Zéro et insuffisance refusent, sans
   augmentation implicite. Calculer les tailles logiques depuis les layouts/probes.
4. Ajouter uniquement le DTO/symbole/constants nécessaires à la génération FFM.
   Les anciens In/Planning quittent la whitelist seulement après migration de tous
   leurs appelants Java ; conserver les exports C vivants et leur décodeur commun.
   ABI 7 additif, sans élargir un ancien layout. Régénérer puis probes sur les deux OS.
   Une ancienne bibliothèque ABI 7 peut manquer le nouveau symbole : ne pas annoncer
   de compatibilité sur le seul numéro. Aucun ancien package republié.
5. Garder les contrôles différés à open/openSession : profil source fermé permis,
   monde live orienté et frame correspondant requis, pose planning requise pour
   session ; refus avant callbacks de source/physique. Les setters restent ordonnables.
   Le remplacement par un profil ordinaire efface les besoins orientés. Un service
   supplémentaire n'active aucun comportement absent du profil. Le snapshot ne
   reçoit pas de fausse frame d'observation live : sa révision de monde/modèle
   couvre son contrat de pose, comme dans le C existant.

Nombre de rôles/descripteurs fixe : O(1) adaptation/état ; ancien et nouveau
coexistent pour le rôle remplacé pendant publication, l'autre rôle est conservé.
Les payloads, PMR, contrôles standard/VM et travail hôte sont distincts. Aucun gain
CPU/RSS ni nouvel algorithme annoncé. Commenter ces exclusions au code concerné.
Alternatives rejetées : callbacks dans le profil, world global, planning/live fusionnés,
resolver/physique Java, endpoint par champ ou layout existant étendu silencieusement.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) : setup partagé,
  query et validité propre à l'hôte ; ne prescrit pas nos stubs ou notre thread model.
- [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html) :
  modèle partagé et état de scène distinct ; pas de copie/actualisation implicite du live.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie et confinement des segments/stubs ; un owner C++ n'empêche pas une arène
  close. Les stubs restent retenus par le même owner Java qui gère le rôle de monde.
- [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) : données
  partagées et query bornée ; référence de séparation, pas preuve de nos poses.
Le [contrat C sourcé](docs/architecture.md#oriented-context-world-transport) porte
les décisions de publication/ABI réutilisées, sans deuxième protocole.

#### Prochaine action concrète

Auditer complètement World, ContextWire, NativeAgentPlanRequest,
OrientedFollowingWire et les usages de In/Planning. Puis implémenter façade/wire,
whitelist/probe et consommateurs. Réutiliser les fixtures orientées et géométries
existantes ; rendre des helpers de test partageables si nécessaire sans copier
les calculs. Les cinq catégories sont déjà fixées dans tools/test/DEVELOPMENT.md :
valeurs/capacités, ownership/callbacks, ressources/échecs, parcours et révisions/autorité.

Qualifier les providers générés Ground/Volume × statique/LPA* avec callbacks Java,
pose planning distincte, vrai suivi/facing, validation hôte et arrivée observée.
Distinguer une jonction de pose canonique protégée d'une jonction éditable : le
moteur doit préserver la première, pas retarget toutes les phases pour un compteur.
Vérifier les caps exacts/insuffisants, remplacement après refus, source/profile fermés,
GC, thread/réentrance, callbacks exceptionnels, refus de fermeture sous dépendants,
frames périmés et reçus UNKNOWN/appliqués selon les capacités de l'hôte.

Tests ciblés du composant et seules régressions directes, Windows/Linux. Le writer
partagé modifié garde ses anciens consommateurs ; ne pas lancer check global.
Réutiliser builds/outils/JDK/jextract ; pas de SDK/package/cache par essai, pas de
Studio/Paper global. Formatter le C++ touché --write puis --check ; Java lisible,
types qualifiés seulement dans imports. Nommage via bases existantes et fichiers
non parsés explicites. Préserver steering utilisateur, Foxglove, licences et FlameGraph.

### Écarts conservés et critères de fin

La composition mixte native reste à préparer : ground/volume se remplacent et une
source avancée refuse le catalogue résolu. Le mixed du binding construit encore
ses enfants puis retire la sélection. Ne pas supprimer ce garde pour passer un
cas ; définir ensuite un contrat natif de sources préparées par corps/requête et
modèles sélectionnés, avec sources/alternatives/limites avant code. Aucun nouveau
factory/provider public n'est imposé par l'audit. Les modèles hôtes non exposés,
le reste du grand DSL et les obligations globales restent ouverts.

Une seule autorité ; planning/annulation/fermeture n'est pas arrêt appliqué. UNKNOWN
ne resoumet rien, grants et planning/current restent distincts. afterStop exige
preuve scellée, nouvelle demande et admission ; remesh sans mapping impose restart.
ExecutionDriver ne reçoit pas un RETARGET fictif. Ne pas annoncer de service absent.

T172 conserve corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, quotas et agent/monde/but : grands chaînages
possédés natifs puis parité Java et réalisations physiques. À chaque unité achevée,
archiver contexte/décisions/sources/preuves dans docs/, commiter/pousser puis remplacer
entièrement la tâche courante. Aucun journal de tâches closes ici. L'objectif global
reste actif jusqu'à démonstration de toutes ses exigences, pas à la fin d'un transport.
