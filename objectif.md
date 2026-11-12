# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Façades Java des ressources géométriques

#### Contexte et résultat requis

U09/U19/U25 : précision, partage léger explicite et bindings fidèles au C++.
Le [transport C ABI 13 et les contextes simples](docs/build.md#geometry-resource-transport)
sont qualifiés ; les [décisions et limites](docs/architecture.md#geometry-resource-transport)
sont archivées. Le backlog reste **17/22**. Exposer ce service en Java puis le
consommer réellement ; aucun algorithme ou cache Java parallèle. Le partage
mixte, les imports personnalisés et la [parité globale](docs/kernel.md#geometry-source-parity)
restent ouverts : cette tranche ne les ferme pas.

#### Décisions avant code

- Interfaces de rôle GroundMesh dans rgn.geometry.ground, Volume dans
  rgn.geometry.volume ; implémentations internal.runtime.geometry, codecs dans
  internal.transport.geometry. Valeurs immuables, aucun arbre Java recopié.
- Ground : build depuis Revision, GroundRequest.Mesh et limites explicites
  (work, conversion native, temporaire, retenu, cellules, wire). buildReusing
  distinct avec résident obligatoire. Factoriser le codec existant sans faux
  NavigationContext.Ground ni source de mouvement factice. Reuse reste un hint
  vérifié par le backend, jamais un mapping arbitraire de remesh.
- Volume : build depuis Revision, Domain, Classifier et limites géométriques/wire.
  Aucun champ de source/placement ignoré ; classifier et upcall arena empruntés
  pendant le seul build. Conserver la cause d'une exception hôte au résultat.
- Résultats : statut générique et détail natif nommé, statistiques, consommation
  wire et présence explicite. Valeur uniquement sur READY. Pas d'ordinal().
- Pages Ground : maximum d'éléments, crédits et wire publics. Précontrôler avant
  allocation/listes ; O(N) copie de la seule page, aucun input/cursor conservé.
- Queries Volume : crédits/scratch/wire publics, cell IDs qualifiés par révision.
  Visitor synchrone avec cellule copiée, available et résultat statut/crédits ;
  arrêt, refus de travail et erreur callback distincts. Réutiliser HostCallbacks
  et CallbackStatus, ne jamais laisser une exception franchir la frontière C.
- Borrow temporaire suivant le mécanisme existant : owner-thread, close idempotent,
  accès refusé fermé/pendant callback. Capture de contexte par shared_ptr natif,
  sans rétention d'arena ou façade fermée. Aucun cleaner, cache/global arena ou
  nouvelle famille de lease persistante pour les geometries intégrées.
- NavigationContext conserve ses constructeurs depuis données. Ajouter des
  terminaux depuis GroundMesh + GroundSource + Sampler et depuis Volume +
  variantes + VolumeSource, avec registres/capture existants. Factoriser codecs
  source/variantes, aucun triangle/classifier au second contexte. L'ID du corps
  est opaque, les validations physiques hôtes restent obligatoires.
- Séparer wire borné, contrôle fixe, payload natif partagé, source/capture/query,
  allocations VM/hôte et RSS. Ne pas compter le payload par contexte comme une
  nouvelle allocation. Aucun budget caché, retry, fichier runtime ou nouveau SDK.

Justification : mêmes propriétaires et calculs kernel, façades de rôle et vrais
canaux de diagnostic. Alternatives écartées : spans survivant à leur arena,
reconstruction par contexte, champs ignorés, faux wrappers, mathématiques Java,
GC comme contrat de close. Limites : confinement, callbacks coopératifs non
préemptibles, heap hôte/VM hors wire, builtins seulement à cette étape, topologie
non certificat physique. Le mixte/imports demande encore un raccord réel.

Trois sources indépendantes reconsultées le 12 novembre avant ces décisions :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
(partage explicite et alternative owner unique),
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(durée de vie déterministe, confinement, global arena sans libération),
[Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html)
(topologie, metadata, unités sans confondre quantification amont et doubles RGN).
Les garanties particulières viennent des contrats natifs locaux et des preuves C,
pas d'une approbation externe de notre API.

#### Validation, stockage et prochaine action

Fixer avant exécution dans tools/test/DEVELOPMENT.md cinq catégories Java :
topologie/précision, queries Volume, quotas/callbacks, ownership, contextes
consommateurs physiques. Régresser les seuls codecs/contextes modifiés : plans
et sessions réels après fermeture de façade, deux contextes par ressource,
registres substituables et refus physiques. ABI/runtime seulement si modifiés.
Pas de campagne Kernel/Studio/Paper ou relink hors scope pour du Java.

Arbres/objets/outils existants, FFM ABI 13 à jour. Java formaté 22.1.8, tokens
conservés/idempotence, noms qualifiés uniquement dans imports. Pas d'archive
brute/SDK/cache supplémentaire ; sorties inactives nettoyées. Préserver
steering.txt, foxglove, sources, licences et FlameGraph.

Prochaine action : implémenter façades/codecs et raccord NavigationContext ;
qualifier les cinq catégories, archiver contexte/décisions/preuves dans docs/,
commit/push puis remplacer tout ce bloc par la suite mixte/imports de P43e.
Aucun journal de tâches terminées ou clôture de parité globale prématurée.
