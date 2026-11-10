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
configurations communes/par profil et ressources bornées ; U20 garde les mouvements
et requêtes physiques chez l'hôte. Le produit complet et le backlog 17/22 restent
la cible : cinq obligations globales ouvertes, aucune réduction aux témoins.

Les propriétaires à consommer sont le [DSL natif de profils](docs/kernel.md#native-profile-following-chain),
les [requêtes possédées](docs/kernel.md#native-agent-request), le
[contexte capturé](docs/kernel.md#native-navigation-context), la
[composition native des sources sous profil résolu](docs/kernel.md#native-source-composition)
et son [raccord aux ouvertures mixtes à profil C/Java](docs/kernel.md#profile-composition-transport).
Leurs décisions et preuves sont dans docs/architecture.md et docs/build.md.
Le reste du DSL, la surface générale à ports/contexte dans les bindings et les
modèles hôtes non exposés gardent T172 ouvert ; ce ne sont pas des capacités
prouvées par les ouvertures historiques à deux transferts.

### Action courante — P36f2d — supprimer l'assemblage mixte sans profil

#### Écart actuel

mixed_navigation.cpp conserve MixedSource, join et build pour les entrées raw
rgnMixedPlan/InFrame/WithSmoothing. Ces entrées n'ont pas de catalogue nommé :
elles transmettent directement les descriptions et paramètres de génération des
mouvements. Elles construisent encore les enfants Ground/Volume et leur join.
Ces classes restent utilisées ; les retirer avant leur migration casserait les
consommateurs C/Java. Les ouvertures à profil et le témoin de parité utilisent
au contraire déjà NavigationBuilder::composition avec la sélection complète.

Il faut normaliser les entrées raw vers les propriétaires natifs existants,
puis retirer leur assemblage de graphe et les helpers/classes/imports devenus
inutiles. Aucun nouveau runner, Engine ou orchestration Java. La surface raw
reste une adaptation de représentation, pas un deuxième produit.

#### Contraintes et questions d'implémentation à résoudre avant code

- Lire les consommateurs C/Java, smoothing et leurs fixtures, builds, scripts,
  CI et documentation. Préserver entrées, états, frames, coûts, contrôles et
  reçus utiles ; ne conserver aucun enregistrement mort après migration.
- Les conversions RgnMove/RgnVolumeMove doivent réutiliser movementBuilder et
  sa description native, ou les owners déjà configurés si leur contrat l'exige.
  MovementCatalogueBuilder et NavigationConfigurationBuilder possèdent validation,
  partage et résolution ; le binding ne copie pas leurs lois.
- Définir des références de rôles privées à l'adaptation raw, sans noms d'actions
  réservés dans le kernel ni mouvement par défaut. Les mouvements fournis et leurs
  choix de génération restent la sélection explicite de cet appel, pas une
  activation automatique d'un catalogue commun.
- Auditer les révisions identiques avec descriptions différentes et les modèles
  partagés : ne pas contourner revisionConflict pour garder une entrée ambiguë.
  Les durées et horizons de génération restent distincts des limites physiques.
- Définir les plafonds de conversion/catalogue/résolution/source, leur agrégation
  et les lifetimes PMR avant code. Les quotas publics sont littéraux ; overflow,
  zéro, mémoire pleine et upstream refusé ont une erreur explicite. Aucun seuil
  de secours, cache/SDK nouveau par ouverture ou budget accru après échec.
- Les durées/clés doivent être possédées après retour de l'appel C. Un PMR local
  ne peut être emprunté par un catalogue/configuration retenu. Réutiliser les
  owners existants ; pas de cycle plan/source ni de copie de géométrie par agent.
- Utiliser le même précontrôle natif avant les callbacks lorsque la sélection
  peut être refusée, puis l'ouverture native complète. Le précontrôle ne certifie
  pas les révisions après callbacks, la physique ou une admission.
- Le sampler lié au corps reste immuable et séparé du monde live/snapshot. Les
  tableaux de ports et les transferts respectent le repère canonique de chaque
  domaine. Ne pas déduire des IDs privés ou reconstruire un incoming dans C.
- Garder la protection des transferts du lissage manuel sans dupliquer la
  sélection de navigation ni deviner les transferts par un booléen support.

#### Sources et alternatives de départ

Les [décisions sourcées du transport à profil](docs/architecture.md#profile-composition-transport)
(C++ Core Guidelines I.26/R.1, SEI CERT ERR59-CPP et SWIG C target) motivent la
frontière C/RAII/erreurs. OMPL, MoveIt, Detour et LPA* motivent la
[préparation native commune](docs/architecture.md#native-source-composition).
Les contrats T13 du [catalogue/profil](docs/navigation.md) sont déjà approuvés.
Relire leurs implémentations et les sources primaires adaptées au choix précis
avant de l'inscrire ici et de coder. Trois sources indépendantes pertinentes
minimum par décision, avec alternatives, limites et exigences utilisateur séparées.

Alternatives à examiner : catalogue déclaratif transitoire possédé, partage des
modèles configurés avec références privées, ou retrait explicite d'une surface
réellement obsolète après migration de tous ses consommateurs. Conserver un join
parallèle, retirer une sélection, recopier la physique en Java ou gonfler des caps
pour faire passer un fixture ne constitue pas une solution. Aucun choix de
nouveau DTO général/ABI n'est acquis par cette liste d'options.

#### Prochaine action concrète

1. Auditer la branche raw, movementBuilder::description, le catalogue (partage,
   conflits, allocations/quotas), la résolution native et les owners Plan. Relever
   les budgets déjà publics et les demandes exactes des consommateurs.
2. Consigner le mapping minimal avec références privées, révisions, plafonds,
   erreurs et lifetimes, ses sources et alternatives, avant implémentation.
3. Déléguer au même service composition/configuration puis supprimer MixedSource,
   join et les parties de conversion/génération désormais inutilisées, après
   recherche de tous leurs consommateurs. Conserver les API utiles ou migrer
   leurs références ensemble ; aucun launcher ou test ne doit viser un ancien code.
4. Qualifier trois à cinq catégories : parcours/profil, ownership/epochs,
   ressources exactes/moins un, frames et physique/autorité. C mixed, parité C++,
   Java Mixed/parité et régressions natives directement touchées seulement, deux
   OS, arbres existants. Aucun check global, campagne Studio/Paper ou package neuf.
5. Après archivage et commit/push de cette unité, raccorder la surface générale
   à ports arbitraires et contexte C/Java, puis les modèles hôtes non exposés et
   les autres capacités du grand chaînage. Ne pas réduire T172 au DTO historique.

#### Frontières et critères de fin

Une seule recherche et préparation physiques, mêmes providers et autorité native,
configurations complètes et inputs possédés sous plafonds explicites. Aucun retry,
faux succès, snap, budget renouvelé ou contrôle physique affaibli. UNKNOWN conserve
l'autorité ; stop/restart/admission et mondes distincts gardent leurs contrats.

Formatter --write puis --check sans compilation pendant write ; nommage via bases
existantes avec fichiers non parsés explicites. Commenter les optimisations :
tailles, temps/mémoire, hypothèses/exclusions et mesures pour tout gain annoncé.
Java : types qualifiés seulement dans imports, bindings sur services natifs,
intégrations hors modules core. Réutiliser builds/outils, borner les outputs,
vérifier les chemins canoniques avant suppression ; pas de SDK/cache par retry.
Préserver steering utilisateur, Foxglove, licences, FlameGraph et inputs utiles.

À chaque unité achevée, archiver dans docs/ contexte/décisions/sources/preuves,
commiter/pousser puis remplacer entièrement le bloc courant. Aucun journal de
tâches closes ici. T172 et l'objectif global restent actifs jusqu'à démonstration
de toutes leurs exigences ; le backlog global demeure 17/22.
