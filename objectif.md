# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16c.2 : consommation Studio

U02/U04–U07/U16/U18–U22 demandent des services composables derrière builders,
configurations/profils et mouvements exécutables hôtes. La
[famille de recherches](docs/kernel.md#incremental-family), le
[premier steering](docs/kernel.md#steering-preferences), les
[shortcuts physiques](docs/kernel.md#physical-shortcuts) et leur
[publication par les plans/sessions](docs/kernel.md#owner-smoothing) fournissent
les contrats utilisables. Leurs réalisations et preuves sont dans docs/ ; ce
contexte ne conserve pas de journal de lots achevés. Le
[classement des 126 intentions](docs/navigation.md#steering-composition) reste
une cible, pas 126 algorithmes déjà implémentés.

SceneJourney extrait encore la séquence dans found() et reconstruit manuellement
MovementExecution ; son profil n'applique aucun smoothing. Porter ce consommateur
vers prepared/smooth/execution, puis inspecter le candidat réellement exécuté,
sans nouveau moteur ni contrôle concurrent. La physique, les commandes/reçus,
l'interruption et les éditions admises après arrêt restent les propriétaires
existants. Aucune qualification desktop ne découle du raccord kernel.

### Autorité et invariants

- Choix d'architecture délégués dans le produit convenu. Avant code, documenter
  contexte, décision, alternatives, limites et au moins trois sources primaires
  indépendantes pertinentes. Réaliser sans validation étape par étape ; demander
  seulement une intention produit manquante ou un réel changement de périmètre.
- Travail seul sur main. Préserver steering utilisateur/Foxglove/licences/fixtures,
  commits/push par unités validées. Kernel indépendant de Studio/Minecraft/profilage,
  aucune dépendance GitHub de production, aucun ancien moteur/ABI rétabli.
- Même corps, monde/frame/unités, modèles/configurations immuables. Permissions,
  vitesses, poids, horizons, distances et budgets publics ; pas de réglage caché,
  catalogue métier ou factory de mouvement réservée au kernel.
- Une MovementExecution existante conserve l'autorité. Le planning ne remplace
  ni commande appliquée/reçu inconnu ni mouvement engagé. Observer/réconcilier/
  interrompre restent physiques, indépendants du planning.
- Recherche/coûts/prefixes/IDs canoniques conservés. Proposition transformée et
  rapport propres ; permissions de jonctions liées à l'entrée exacte. Aucune
  réutilisation d'ordinals après nouvelle recherche/remesh. Aucun succès projeté.
- Smoothing/steering sans effets. Une préférence n'est pas une trajectoire
  exécutable ; aucune modification de vitesse d'un programme engagé. Corps,
  contacts et dynamique passent par préparation/admission/forces existantes.
- Grants/quota cumulatifs explicites, owners/PMR/programmes/requêtes conservés,
  callbacks sérialisés/non réentrants. Pas de géométrie/matrice copiée par agent,
  framework concurrent, historique illimité ou préemption promise.
- Disque borné : arbres/SDK réutilisés, captures optées possédées et bornées,
  échecs disque plein explicites. Limites de capture APRÈS le build ; aucune
  écriture/cache/rapport/runtime ou copie SDK implicite.

### Décisions initiales du raccord — avant code

- D15 : consommer l'appel synchrone du plan AVANT transfert d'autorité, inspecter
  par vue empruntée puis utiliser plan.execution. Même config/monde/grant/PMR,
  aucun second contrôleur. S18/Core Guidelines (vies/possession), S03/OMPL
  (validité hôte), S55/ROS Actions (admission/annulation) sont trois groupes
  indépendants. Alternative : conserver l'extraction manuelle, qui maintient
  une reconstitution inutile dans le parcours ordinaire. Une erreur de smoothing
  doit être visible, sans fallback caché ; l'arrêt physique reste indépendant.
- D16 : conserver JourneySettings/profil résolu et les formats Studio possédés
  comme source des paramètres, avec sélection explicite des modèles autorisés
  par l'hôte et jonctions obligatoires liées au résultat réel. Ne pas inférer
  l'autorisation d'un nom de modèle dans le kernel. S18/contrats substituables,
  S03/validité spécifique au système et S40/actions/états/coûts fondent cette
  frontière. Alternative : un profil smoothing parallèle ou autoriser tous
  les modèles du catalogue ; écartés, car ils peuvent modifier les capacités
  et transitions sans intention hôte. Les valeurs et représentation exactes
  seront décidées après inspection des JSON/templates et de l'inspecteur.
- D17 : distinguer rapport canonique, candidat préparé et observation physique
  dans l'inspection. Une ligne lissée ne certifie ni collision ni arrivée.
  S03/validation mouvement, S55/états d'action et S01/Reynolds/sélection-steering-
  locomotion sont trois groupes indépendants. S82/Nav2 complète S55 dans le
  même écosystème, sans compter une quatrième source indépendante.
  Le desktop doit consommer le même résultat
  qui est transféré à l'exécution ; ne pas ajouter un menu sans service réel.

[Catalogue primaire](docs/research/refoundation_sources.md) : lire les sections
pertinentes, compter les travaux indépendants, compléter si un choix précis
n'est pas couvert. Les sources motivent les décisions, elles ne prouvent pas
l'implémentation RGN. Aucun code distant n'est importé implicitement.

### Précisions D16–D17 après inspection — avant code

- D16a : JourneySettings possède un bloc smoothing (activation explicite,
  SmoothingSettings et liste de clés hôtes). journey.json définit valeurs et
  limites communes ; volume.json remplace uniquement la sélection par le modèle
  de vol. Les catalogues CMake existants produisent ces données sans parseur/IO
  runtime. Refuser les clés inconnues, doublons, modèles hors profil et dépassements
  avant de copier un brouillon ; valider aussi les paramètres d'un stage désactivé.
  S18/valeurs possédées, S03/permission physique et S40/actions admissibles fondent
  ce choix ; S16/string(JSON) précise booléens ON/OFF et génération. Alternative :
  nouvelle bibliothèque JSON ou duplication des défauts par domaine, inutiles ici.
  Seules marche et vol sont autorisés par défaut dans leurs profils respectifs.
  L'hôte n'impose aucun waypoint sémantique intermédiaire dans ces deux démos :
  la liste de jonctions obligatoires est explicitement vide, liée à l'entrée
  courante ; les transitions non autorisées/impulsions restent les barrières du
  compilateur. Ne pas persister des indices réutilisés sur un autre résultat.
- D16b : found() appelle plan.smooth sous le grant navigation cumulatif existant,
  puis échantillonne la vue prepared et transfère par execution ; registre local
  synchrone, permissions résolues en références dans une petite table bornée par
  les déclarations hôtes déjà connues. Même résultat inspecté et exécuté.
  S18/R.1/R.3/R.5, S03/MotionValidator et S55/Actions motivent vies, validation et
  autorité séparées. Alternative : nouveau grant/contrôleur ou repli sur l'ancienne
  proposition après erreur, refusés. Toute erreur reste visible et sans actuation.
  Les valeurs du JSON sont un profil de développement mesuré, pas un budget temps
  réel ou de production ; aucun kernel walk/jump/dash/flight n'est ajouté.
- D17a : JourneyReport expose le SearchReport canonique plutôt que son seul statut,
  un snapshot de proposition (révision/coût/phases) et le résultat de smoothing,
  y compris refus/commit/travail. Pas de journal retenu. Remettre ces snapshots à
  zéro lors du nouveau plan ou de la publication d'édition ; conserver les causes
  d'échec. Inspecteur : coûts recherche/proposition et statut du stage, séparés
  de l'observation physique ; édition réelle de l'activation et des quotas de
  tentative/span, appliquée par le flux d'édition existant. S03/validité,
  S55/statuts et S18/contrats/vies fondent cette présentation ; S01 distingue
  steering et locomotion. Alternative : afficher une ligne « optimisée » sans
  preuve ou ajouter un menu sans consommation, écartée.
  Le catalogue stdout opté du ScenarioDriver publiera aussi le snapshot de
  proposition/coûts/phases et la disposition du stage, pour confronter captures
  desktop et résultat réellement transféré ; aucune sortie ajoutée hors scénario.

Inspection complémentaire D15a : MovementExecution est non copiable ET non
déplaçable ; le retour optionnel actuel convient à une initialisation locale,
pas au stockage différé déjà possédé par SceneJourney. Ajouter au plan un
transfert vers `optional<MovementExecution>&` VIDE, refusant tout écrasement.
Même constructeur/monde/grant/PMR et aucune allocation/actuation. Préféré à
rendre une autorité active déplaçable ou à ajouter un wrapper heap/contrôleur.
S18/ownership et RAII, S55/autorité non remplacée et S03/préparation physique
sont trois groupes pertinents. Qualifier refus de cible occupée, transfert unique,
exécution réelle et consommateur SDK ; pas de modification du protocole physique.

Cinq catégories : parcours sol/vol, permissions/refus, contrôle/interruption,
édition/provenance, ressources/isolation. Étendre les tests Studio existants et
un lot smoothing ciblé ; aucun solveur modifié. Seul le transfert d'emplacement
du propriétaire statique complète son API, sans autre moteur.

### Travail à réaliser et qualification

1. Lire les formats et propriétaires ciblés : config/journey.json, journey.cmake,
   journey.cpp.in, volume.json/volume.cpp.in, JourneySettings/profil/found/report,
   inspecteur GUI et tests SceneJourney. Les settings d'application concernent
   la fenêtre/CLI ; ne pas y créer une seconde configuration de navigation.
2. Écrire les choix précis avant code : paramètres/catalogue de clés possédé,
   permissions des modèles hôtes de démonstration, révisions, rapport visible,
   grants/limites d'inspection et refus. Vérifier génération et éditions avant
   de retirer l'extraction manuelle et la construction concurrente du contrôleur.
3. Fixer dans tools/test/DEVELOPMENT.md les scopes réellement touchés AVANT code.
   Reprendre trois à cinq catégories significatives : parcours natifs sol/vol,
   capacités/permissions/refus, contrôle/interruption/reçus, éditions/epochs,
   ressources/isolation/inspection. Tester composant changé et régressions
   directes seulement ; SDK/arbres existants, pas de campagne des solveurs.
4. Porter une tranche cohérente, retirer le chemin remplacé, vérifier les vrais
   corps/forces et états terminaux. Le rendu/échantillonnage n'actue jamais.
   Commenter les optimisations avec tailles, temps/temporaire/retenu/hypothèses
   et coûts exclus ; FlameGraph opté/borné sur charge réelle si pertinent.
5. Étudier ensuite le steering de suivi AVANT admission d'un mouvement compatible,
   avec temporalité/requêtes hôtes claires. Si une capacité physique manque,
   la décrire/qualifier, sans modifier un programme déjà engagé ou supposer une
   future observation. Auditer T16 avant clôture ; autres familles, 126 intentions,
   évitement/multi-agent, dimensions complètes, longue distance et bindings restent
   au backlog. La première démo ne termine pas l'objectif global.

### Prochaine action et sortie attendue

Archiver les validations/captures/profilage bornés, vérifier les empreintes et
retirer leurs dérivés temporaires possédés. Documenter/pousser T16c.2, puis remplacer
ce lot par l'étude et la consommation du steering de suivi compatible avec les
mouvements. Aucune nouvelle validation d'architecture à demander.
À la fin de T16, conserver contexte/résultats
et preuves dans docs/, remaining.md sur preuves, supprimer les chemins/dossiers
réellement remplacés, commit/push puis remplacer tout le bloc courant selon
[le cycle](docs/developpement.md). Aucun blocage externe identifié.
