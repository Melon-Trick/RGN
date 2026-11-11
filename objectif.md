# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43d — Rotations cardinales exactes dans les bindings

#### Contexte et résultat requis

U09/U19/U25 demandent la précision à longue distance, un noyau commun et ses
bindings fidèles. L'[audit géométrie](docs/kernel.md#geometry-source-parity)
identifie encore l'absence des permutations cardinales exactes et des opérations
rotate/unrotate en Java. Les quaternions déjà transportés construisent une
matrice : leur présence ne prouve pas le contrat CardinalRotation. Le
[résultat planaire complet](docs/build.md#complete-planar-controls) est désormais
raccordé ; le présent lot porte sur cet autre écart vérifiable.

Résultat requis : exposer les rotations cardinales exactes du C++ et leur usage
réel par les placements consommateurs. Qualifier validation, opérations et
consommation, pas seulement créer un helper autonome inutilisé. Garder les
rotations générales et leurs bornes existantes, sans nouvelle implémentation
mathématique Java ou approximation quaternion d'une permutation explicite.
Le backlog global reste **17/22**, U25 et l'objectif restent ouverts. Les lectures,
injections et partages GroundMesh/Volume restent au backlog.

#### Faits lus et frontières à respecter

- world/cardinal_rotation.h : six CardinalAxis, fromAxes refuse les axes répétés,
  hors ensemble et réflexions ; 24 permutations directes. rotate/unrotate
  sélectionnent trois composantes et leurs signes pour des vecteurs finis,
  sans matrice, normalisation, origine ou allocation. Identité par défaut.
- world/rigid_rotation.h : RigidRotation conserve un variant CardinalRotation
  ou matrice, fromQuaternion construit la forme générale, isCardinal distingue
  la représentation. Ne pas inférer/snapper une permutation depuis un epsilon.
- RegionalGeometry.Rotation Java décrit scalaire/vecteur quaternion et bornes
  position/vitesse ; il ne peut pas porter des axes cardinaux explicites.
  Les placements mixtes/régionaux et leurs formats C sont à lire avant décision.

#### Décisions et audit avant code

1. Les calculs et la validation restent ceux du kernel. Garder les données
   immuables, les owners existants et les codecs internes séparés des façades.
   Un type valeur ne justifie pas automatiquement un nouveau handle, registry,
   cache ou contrôleur. Pas de copies de géométrie/modèles pour une rotation.
2. Lire usages/conversions/formats/probes/génération et consommateurs complets,
   puis documenter ici le format retenu et sa transition ABI avant implémentation.
   Ne pas agrandir silencieusement un struct actif ni encoder des axes dans des
   champs de quaternion sous couvert de compatibilité. Considérer un descripteur
   explicite de représentation et une extension additive/transition versionnée,
   selon les besoins démontrés. Refuser un tag inconnu, préserver les erreurs.
3. Qualifier au moins un placement natif réel avec entrée cardinale explicite,
   en plus des opérations directes. Vérifier coordonnées finies extrêmes,
   vitesses et bornes selon les garanties réelles ; une permutation exacte ne
   rend pas une translation ou une rotation générale exacte. Les tolérances
   restent publiques et ne sont pas augmentées pour masquer un échec.

Sources primaires indépendantes de frontière consultées pour la suite :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts, signatures et ABI),
[Microsoft, export de DLL](https://learn.microsoft.com/en-us/cpp/build/exporting-from-a-dll?view=msvc-170)
(points d'entrée),
[GCC, conventions de génération](https://gcc.gnu.org/onlinedocs/gcc/Code-Gen-Options.html)
(structs/enums et conventions binaires). Les garanties mathématiques ci-dessus
viennent des contrats C++ lus, pas de ces pages. Reconsulter trois références
primaires pertinentes pour tout nouveau choix algorithmique ; ce lot ne suppose
pas de remplacer l'algorithme. Alternatives : matrice/quaternion seuls perdraient
la représentation exacte ; du calcul Java dupliquerait le kernel.

#### Validation, stockage et fin

Fixer le scope avant tests dans tools/test/DEVELOPMENT.md, trois à cinq catégories
significatives : 24 rotations/axes refusés, round-trips/valeurs finies et erreurs,
frontière C/layouts, usages Java et placements physiques directs. Noms précis
après lecture des tâches existantes. Régresser uniquement les consommateurs
changés ; pas de campagne Studio/Paper/Kernels générale. Aucun succès factice.

Réutiliser arbres, objets/libs, probes et outils existants. Construire seulement
les cibles nécessaires si le C change ; ne pas recréer les exécutables retirés.
FFM : arguments actuels 64152/64121 octets, cap 65536 inchangé. Auditer le besoin
et la génération si le format dépasse ce cap ; ne pas retirer d'API pour tenir.
Pas de package/SDK/arbre, archive brute ou téléchargement de sources. Formatter
C++ 22.1.8 write/check, nommage ciblé avec non parsés explicites ; Java formaté,
idempotence/tokens. Préserver steering.txt, foxglove, FlameGraph et licences.

À la fin, archiver contexte/choix/preuves/limites dans docs/, actualiser la matrice
et remaining, commit/push puis remplacer tout ce bloc. Prochaine action : suivre
RigidRotation/CardinalRotation dans les décodeurs et placements actuels, vérifier
leurs vrais consommateurs et fixer la transition et les catégories avant code.
