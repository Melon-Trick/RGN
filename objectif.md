# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43f — Opérations géométriques natives accessibles en Java

#### Contexte et résultat requis

U09/U19/U25 : précision, ressources légères et bindings fidèles au noyau C++.
Les imports [Ground](docs/build.md#host-ground-topology-import) et le [provider
Volume Java](docs/build.md#java-volume-provider) sont archivés, avec captures et
parcours physiques dans leurs scopes. ABI actuelle **16**, arguments FFM
**64160 octets par OS** sous 65536 inchangé. Backlog global **17/22**.
L'[audit de parité](docs/kernel.md#geometry-source-parity) garde ouvertes les
opérations unitaires et les autres obligations ; ne pas fermer U25/T172 sur ce lot.

Exposer les opérations géométriques natives pertinentes et leurs garanties dans
le binding, avec des consommateurs réels. Les DTO Vec3/Triangle/Bounds ne sont
aujourd'hui que des valeurs. Aucun calcul de navigation ou de géométrie recopié
en Java, seconde bibliothèque mathématique ou façade qui simule un service absent.
Le calcul reste celui des fonctions C++ existantes.

#### Inventaire avant choix de contrat

- Relire les six headers world et leurs implémentations/consommateurs : geometry,
  ground, volume, cardinal_rotation, rigid_rotation et les contrôles déjà audités.
  Consigner la couverture exacte, sans compter un DTO comme une opération.
- Vec3 expose finite/length/unit, comparaison et opérateurs +, -, *, /, dot/cross.
  Triangle fournit des données ; Aabb expose construction depuis corners/triangle,
  minimum/maximum/center, classify, overlaps et merged. Les getters ne demandent
  pas un downcall pour relire une valeur déjà transportée. Lire les garanties
  numériques de chaque opération avant de choisir son résultat/statut.
- GroundFrame expose toLocal/toWorld sous six axes ; GroundSettings::valid est
  commun depuis l'import. Auditer leur exposition directe, sans refaire les
  services de build/import ni les rotations déjà qualifiées. Les queries Volume
  et leurs propriétaires sont raccordés ; conserver ce travail et ses limites.
- Distinguer sémantique native et conventions Java : NaN/Inf, signed zero,
  sous-normaux, overflow, absence de direction et validité des bounds. Examiner
  aussi le contrat record equals/hashCode avant toute comparaison publique ;
  ne pas le changer implicitement pour imiter un opérateur C++.
- Relire les consommateurs C/Java réels : préparation de géométrie/corps, requêtes,
  repères et outils d'intégration. Définir une utilisation qui vérifie le raccord,
  pas seulement des valeurs retournées ou un test de codec.

#### Décisions à documenter puis réaliser

1. Inventorier toutes les opérations pertinentes et écarts ; choisir la surface
   publique de rôle et un transport C cohérent. Comparer exports ciblés, famille
   fermée d'opérations et éventuel batch, avec coûts de traversée, précision,
   erreur/présence et mémoire/work. Pas de dispatcher extensible universel ou
   d'export par accesseur sans besoin réel. Préserver le périmètre de parité.
2. Appeler les fonctions natives existantes et préserver leurs résultats effectifs,
   y compris leurs refus ou valeurs IEEE autorisées. Ne pas ajouter des clamps,
   tolérances, normalisations ou certificats physiques depuis le transport.
   Identifier les différences nécessaires et leurs raisons plutôt que les cacher.
3. Réutiliser codecs/owners existants. Les valeurs synchrones ne justifient ni
   handle persistant, arena globale, map d'objets ou nouveau protocole de callback.
   Les quotas publics correspondent à du vrai travail/stockage, sans défaut
   comportemental hardcodé ou augmentation implicite.
4. Si ABI étendue, définitions, probes de tous les champs, FFM et consommateurs
   changent ensemble. Préflight réel sous 65536, cap inchangé ; aucune API retirée
   pour faire rentrer la génération. Ne créer aucun SDK/arbre supplémentaire.
5. Reconsulter au moins trois sources primaires indépendantes avant code ; écrire
   ici choix, raisons, alternatives, limites et scope. La délégation utilisateur
   reste applicable : aucune revue d'architecture répétée, sauf intention produit
   manquante ou changement de périmètre.

#### Contrat retenu après inventaire et consultation des sources

Six exports synchrones : deux familles fermées vector/bounds, transformation
GroundFrame, validité GroundSettings, validité PlanarControlSettings et direction
PlanarControlFrame. Les deux familles ont des tags C nommés et deux résultats
fixes (présence séparée des valeurs/predicates). ABI 17 ; probes de chaque champ.
Pas de handle, callback, cache ou quota artificiel pour ce travail O(1) de taille
fixe. Java emploie une arena confinée par appel, fermée immédiatement ; le coût
FFM/VM reste distinct du calcul natif. Le batch est une évolution possible si
des mesures montrent un usage massif ; aucun batch spéculatif maintenant.
Un export par opérateur fragmenterait inutilement ce protocole fermé ; un
dispatcher universel mélangerait au contraire les familles et leurs contrats.

Vec3 raccorde finite/length/unit/égalité/+/-/*// et dot/cross. La méthode
sameCoordinates expose == C++ sans remplacer equals/hashCode du record Java.
Les calculs IEEE autorisés ne sont pas filtrés ; unit conserve son absence.
Bounds raccorde fromCorners/fromTriangle/center/classify/overlaps/merged :
construction native optionnelle, bornes inversées refusées sans réordonnancement,
touching inclus. Un record Bounds peut transporter un candidat invalide ; les
méthodes exigeant Aabb refusent alors avec GeometryException(INVALID).
Minimum/maximum et Triangle restent de simples données déjà transportées.
GroundFrame utilise le décodeur des six axes existant ; settings.valid réutilise
la conversion des douze champs de l'import, sans nouvelle règle de physique.
Les helpers planaires manquants appellent valid/direction C++, avec axes signés
entiers natifs ; la sélection et les rotations déjà qualifiées sont conservées.

Le transport distingue erreur de protocole (INVALID, sortie effacée), absence
native (READY, hasValue=0) et valeur présente, même fausse ou non finie. Les
entrées actives sont copiées avant l'effacement de sortie ; les champs/pointeurs
inactifs doivent être nuls. Aucun certificat de collision, de convexité ou de
faisabilité n'est déduit d'une enveloppe ou d'une direction.

L'inventaire des six headers couvre ainsi les valeurs geometry, les helpers
Ground/planar, les rotations cardinales/quaternions déjà raccordées, les builds,
imports et queries Ground/Volume déjà qualifiés. La parité de tout le produit,
les autres services et leurs obligations restent ouverts.

#### Sources consultées pour cette décision

[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour transport/layouts,
[C++ draft, égalité](https://eel.is/c++draft/expr.eq) pour comparaison native,
[PBRT, Bounding Boxes](https://www.pbr-book.org/4ed/Geometry_and_Transformations/Bounding_Boxes)
pour contexte et limites des enveloppes. Compléter avec les références pertinentes
à chaque choix, notamment Record/equals côté Java et les opérations numériques.
Oracle décrit ABI, layouts et durée de vie FFM ; le draft C++ décrit les
opérateurs natifs ; PBRT motive les enveloppes et leurs limites, sans reprendre
son constructeur qui réordonne les corners. Ces trois travaux sont indépendants.
[Oracle Record](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Record.html)
complète la même source Oracle pour equals/hashCode ; il ne compte pas comme
quatrième source indépendante. Ils justifient le contrat, pas sa qualification.

#### Validation, stockage et prochaine action

Avant tests, scope exact dans tools/test/DEVELOPMENT.md, trois à cinq catégories
significatives : valeurs/précision, bornes/présence/refus, repères et contextes
pertinents, quotas si applicables et consommateurs effectifs. Régresser seulement
les composants modifiés. Aucun benchmark ne remplace une preuve de précision,
et un passage ciblé ne qualifie pas le produit entier.

CPP : formatter write/check épinglé si modifié, naming via bases existantes avec
non parsés explicites. Java : format/idempotence/imports. Réutiliser bibliothèques,
objets, outils et probes existants ; relinker seulement les tests nécessaires.
Aucun SDK, rapport brut ou cache par tentative. Préserver steering.txt, foxglove,
licences, références, entrées utiles de Studio/profilage et FlameGraph.

Prochaine action : terminer cet inventaire et choisir ici le premier contrat
géométrique sourcé, puis implémenter jusqu'au consommateur C/Java réel. Archiver
l'unité dans docs/, commit/push segmentés, remplacer entièrement le bloc courant.
Conserver le backlog global et les obligations de parité non démontrées.
