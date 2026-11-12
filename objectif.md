# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Géométries natives inspectables et partageables

#### Contexte et résultat requis

U09/U19/U25 imposent précision, ressources légères communes, contrats substituables
et bindings fidèles. L'[audit de parité](docs/kernel.md#geometry-source-parity)
identifie encore les lectures/injections GroundMesh/Volume et le partage entre
contextes. Les contextes partagent déjà leur géométrie entre demandes, mais une
nouvelle création reconstruit la représentation depuis triangles/classifier.
Le socle courant est aa0894231, ABI 12. Le backlog demeure **17/22** ; ne fermer
ni U25 ni l'objectif sur la seule création d'un handle ou d'un DTO.

Résultat requis : exposer les ressources géométriques natives réelles et leurs
opérations pertinentes, puis les brancher aux owners de navigation existants
pour un partage explicite entre contextes. Garder une seule représentation
native par ressource partagée, des corps/profils et recherches isolés ; aucune
copie d'algorithme ou de mesh/volume en Java. Distinguer construction, inspection,
requêtes, consommation et durée de vie. Le périmètre Ground/Volume est commun ;
ne pas créer de moteurs ou hiérarchies de modules parallèles.

#### Faits lus et points à auditer avant code

- world/ground.h : GroundMesh immuable, spans vertices/polygons/corners en LOCAL
  double, frame/settings effectifs/revision ; adjacency ne certifie pas un
  mouvement physique. GroundBuilder retourne unique_ptr et statistiques typées.
  RecastGroundBuilder propose buildWithTopologyReuse : lire sa preuve d'identité,
  ses limites et ses consommateurs avant de définir le raccord public.
  Vérifier la compatibilité gabarit/settings de chaque consommateur : un mesh
  érodé pour un corps ne devient pas universel par le partage de son owner.
- world/volume.h : VolumeGeometry est emprunté pendant build ; Volume possède la
  représentation immuable sous révision. Les IDs sont locaux à cette révision,
  les queries demandent travail/scratch explicites ; un parcours interrompu n'est
  pas READY. Lire entièrement locate/cell/visit/classify/fullyKnown et résultats.
- NavigationBuilder::ground possède déjà une surcharge shared_ptr<const GroundMesh>.
  NavigationGroundDomain/NavigationVolumeDomain retiennent mesh/volume partagés.
  navigation_context.cpp et source_composition.cpp construisent aujourd'hui ces
  propriétaires depuis leurs entrées. Auditer également context/plan/session,
  PMR upstream, destruction refusée, callbacks et les adaptations de profils.
  ContextData possède le contexte ; AgentData le partage. Le upstream courant
  new_delete_resource est durable ; ne pas introduire de PMR local détruit avant
  un mesh/volume partagé. Cinq consommateurs directs des structs de domaines :
  source_composition.cpp, SourceCompositionWire, contrat C, probe C et test ABI Java.
- MovementBody.value est opaque : le binding ne peut pas déduire les dimensions
  physiques depuis cet ID. Conserver acquisition du sampler par corps, validations
  hôtes et metadata/settings effectifs ; partager la géométrie ne certifie pas
  tous les gabarits ni tous les mouvements. [Audit lu](docs/kernel.md#geometry-source-parity).
- Conserver topologie/précision/statuts natifs. La façade Recast amont n'est pas
  le format RGN en doubles : ne pas exposer ses tableaux internes comme notre ABI.
  Ne pas annoncer lecture concurrente de callbacks/arenas confinés par le seul
  fait qu'un shared_ptr protège la durée de vie.

#### Décisions à documenter puis implémenter

1. Lire les contrats et producteurs/consommateurs complets ; fixer la surface
   C/Java et son raccord fluent, les propriétaires, révisions et erreurs. Évaluer
   copies bornées versus vues empruntées et callbacks, handles typés versus
   extraction depuis un contexte, et captures de ressources existantes versus
   nouvelle reconstruction. Pas d'alias factice ou de nouvelle voie concurrente.
2. Définir séparément mémoire de géométrie, contrôle et mémoire par contexte/query ;
   pas de double comptage caché, cache global implicite, budgets renouvelés ou
   fichiers runtime. La fermeture d'une façade ne doit pas invalider un consommateur
   qui en possède réellement la ressource. Limiter les lectures et les visites.
3. Qualifier accès et consommation, pas seulement layouts : mêmes données natives
   en lecture, partage entre deux contextes, fermeture/retirement, isolation et
   effets physiques via les propriétaires existants. Une révision sans mapping
   n'autorise aucune réutilisation ordinale ou réparation implicite.
4. Choisir et documenter la transition ABI seulement après inventaire. Génération
   locale existante : arguments 58652 sur chaque OS sous 65536 ; si une extension touche
   cette limite, traiter le mécanisme explicitement sans retirer des APIs utiles
   ni augmenter silencieusement les seuils.

Trois sources primaires indépendantes consultées le 12 novembre pour l'audit :
[C++ Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
(partage de propriété, coût du refcount, alternative owner unique),
[Oracle MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
(bornes spatiales/temporelles et confinement),
[Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html)
(topologie, coordonnées quantifiées et unités de cellule). Ces références
n'approuvent pas une API RGN précise ; les headers locaux restent l'autorité
sur ses garanties. Ajouter des sources pertinentes si les choix dépassent ces
frontières ; documenter raisons, alternatives et limites avant implémentation.

#### Validation, stockage et prochaine action

Le [précontrôle de génération](docs/build.md#jextract-argument-preflight) prépare
l'extension sans hausse de cap ni retrait d'API. Les chemins de launcher sont
limités à l'encodage natif réellement représentable, avec refus avant effacement.
La limite de chemins d'outillage ne change pas les données UTF-8 de RGN. Lire
[les décisions archivées](docs/architecture.md#jextract-argument-preflight), sans
rétablir le fichier d'arguments précédent ni un cache de secours.

Fixer les tâches exactes dans tools/test/DEVELOPMENT.md avant tests. Cinq
catégories proposées : lecture/précision, partage et lifetimes, consommation,
quotas/interruption, révisions/refus. Régresser uniquement les consommateurs
directement modifiés. Probes ABI/FFM, formatter 22.1.8 et naming ciblé avec non
parsés explicites ; Java sans calcul natif dupliqué, formats idempotents.

Arbres/outils/objets existants, cibles natives explicites, pas de campagne globale,
nouvelle copie de SDK, archive ou cache. Ne pas recréer les exécutables retirés
hors scope. Préserver steering.txt, foxglove, références, FlameGraph et licences.

Prochaine action : à partir des contrats et owners maintenant lus, fixer ici la
surface C/Java des ressources typées, la capture dans les contextes existants,
les opérations bornées et les lifetimes (y compris les extensions hôtes). Séparer
sélection de construction/résident et politiques de source/placement ; ne pas
introduire de configurations avec champs silencieusement ignorés. Documenter les
signatures, erreurs, limites et alternatives, fixer le scope, puis implémenter le
raccord réel et ses consommateurs. Le préalable de génération est archivé et ne
nécessite aucune nouvelle campagne. À la fin, archiver contexte/décisions/preuves
dans docs/, commit/push, remplacer tout ce bloc.
