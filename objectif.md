# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44 — Parité des mouvements et de leur préparation

#### Contexte et résultat requis

U03/U04/U19/U25 : les mouvements restent fournis par l'hôte, le kernel interprète
et compose les services natifs ; Java doit offrir leur contrôle effectif, sans
recopier la physique ou les algorithmes. Le DSL de référence est d'abord C++.
Le [raccord des valeurs world](docs/kernel.md#native-geometry-values) est archivé,
avec ses [décisions](docs/architecture.md#native-geometry-values) et
[qualifications ciblées](docs/build.md#native-geometry-values). ABI actuelle 17.
Le backlog global demeure **17/22** ; les autres familles ne sont pas qualifiées
par ce lot. Il ne s'agit toujours pas d'une publication SDK complète.

Le fichier jextract mesure 65151 octets par OS sous 65536 inchangé. Il reste
385 octets : toute extension doit mesurer son préflight réel et traiter les
éventuelles redondances de sélection sans supprimer d'API ni relever le cap.
Les builds, bibliothèques, objets et outils sont réutilisés. Les exécutables
inactifs sont retirés, les profils/références conservés ; build reste vers 3,65 Go.

#### Inventaire et prochaine action

Examiner les sept headers movement : movement.h, movement_builder.h,
movement_catalogue.h, movement_sequence.h, sampled_movement.h, engagement.h et
anchor_boundary.h. Pour chaque service/opération pertinent, identifier son
entrée C/Java, ses consommateurs effectifs, les types/champs/statuts, unités,
identités/révisions, ownership, capacités et quotas. Classer séparément les
équivalences démontrées, différences intentionnelles documentées et vrais écarts.
Un DTO ou un nom similaire n'est pas une preuve fonctionnelle.

Points de lecture déjà repérés, à examiner avant de conclure :
- AnchorValidator Java valide un état exact ; checkAnchorBoundary C++ traite
  l'enveloppe d'une trajectoire entière sous révision/work/scratch. Vérifier les
  propriétaires/consommateurs existants avant de les considérer équivalents.
- MovementEngagement conserve observation, reçu, temps restant et bounds sous
  le modèle actif. executionEngagement existe dans le transport pour la
  coordination ; auditer les accès publics sans créer une seconde autorité.
- MovementBuilder, MovementSequenceBuilder, catalogue, modèles hôtes et traces
  échantillonnées disposent déjà de raccords. Comparer leur surface et leur
  consommation, sans les réimplémenter ni relancer leurs campagnes entières.

Consigner l'audit et les limites dans docs/kernel.md, dans une section de famille,
avec les preuves existantes réellement pertinentes. Choisir ensuite le premier
écart fonctionnel réel et réaliser son contrat jusqu'au consommateur. Le choix
ne doit pas privilégier un accesseur facile au détriment des capacités demandées.
L'audit se poursuit ensuite vers motion/planning/navigation pour la parité globale.

#### Règles de décision et réalisation

Avant toute nouvelle API/implémentation : écrire ici décision, raisons,
alternatives, limites et au moins trois sources indépendantes pertinentes,
primaires de préférence, après consultation. La délégation utilisateur autorise
les décisions techniques dans le produit convenu sans revue répétée ; demander
seulement une intention produit manquante ou un changement réel de périmètre.
Les sources ne remplacent pas la lecture du contrat natif et de ses consommateurs.

Réutiliser propriétaires, préparateurs, modèles et décodeurs existants. Les
résultats observés/certificats ne deviennent pas des autorisations de mouvement.
Les bounds, corps, contacts, programmes et captures hôtes gardent leurs garanties
physiques et durées de vie. Aucun mouvement kernel nommé walk/jump/dash/flight,
aucun algorithme Java, retry caché, croissance implicite ou succès de substitution.

#### Validation et stockage

Avant tests, scope exact dans tools/test/DEVELOPMENT.md : trois à cinq catégories
significatives par comportement et seules régressions directes. Consommateurs
réels, erreurs/absence, lifetimes/callbacks et quotas selon le contrat retenu.
Toute extension ABI modifie ensemble layouts/probes/FFM/consommateurs ; aucune
preuve de codec seule ne qualifie la physique ou toute la parité du produit.

C++ possédé : formatter épinglé write/check avant build, naming avec bases
existantes et non parsés explicites. Java : format, tokens/idempotence/imports.
Réutiliser les arbres Windows/Linux ; relinker seulement les cibles utiles.
Pas de SDK, archive brute ou cache par tentative ; garder FlameGraph/entrées de
profilage, sources, licences et références utiles. Préserver steering.txt et
foxglove. Archiver le résultat dans docs/, commit/push segmentés, puis remplacer
entièrement ce bloc par la prochaine tâche. Ne pas réduire l'objectif global.
