# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T12 : composition commune et raccord du vol à Studio

### Contexte et résultat attendu

L'utilisateur réaffirme les exigences du brainstorm : builders C++ haut niveau,
corps/géométrie/capacités fournis par l'hôte, mouvements décrits en données et
services de recherche, smoothing, steering, évitement/ORCA et coordination composés
par RGN. Il confirme « données + requêtes hôte », avec extension de prédiction
possible au-delà des primitives disponibles. Walk/jump/dash/vol sont des noms de
ses déclarations, pas des comportements à implémenter un par un dans le kernel.
Dijkstra, A*, LPA*, D* Lite, D* et mondes 2D/2,5D/3D sont explicitement au périmètre.
Ces rappels du brainstorm sont tracés dans U19–U22 ; ils ne redéfinissent pas le
produit et ne demandent pas une nouvelle autorisation des besoins déjà convenus.

Les factories nommées du prototype sont [retirées](docs/kernel.md#declarative-movement).
Le premier builder compose les données d'une portion de mouvement et la
[préparation de phases](docs/kernel.md#movement-phases) valide leurs jonctions
complètes. L'[autorité d'exécution commune](docs/kernel.md#sequence-authority) est
qualifiée avec jonctions observées non stationnaires et interruption sur l'hôte
supporté. Le [premier builder commun](docs/kernel.md#navigation-composition) compose
Ground/Volume/recherche/préparation/exécution et une configuration résolue immuable.
Le parcours volumique natif contourne un obstacle sous gravité ; l'[hôte physique
de développement](docs/studio.md#free-control-native) qualifie interruption sans
support, maintien et changements de monde dans ses capacités déclarées. Le raccord
à l'interface Studio reste à réaliser. Préserver les mécanismes génériques utiles
(géométrie, ressources, recherche, candidats, révisions, validation/observations),
pas la forme des factories de test. Le corps réel reste appliqué par l'hôte.
T12 n'est pas terminé : la scène Volume éditable et son parcours visible restent ouverts.

### Décisions, raisons, alternatives et sources

- **D01 — Autorité utilisateur explicite.** Builders haut niveau et services
  génériques sont la surface produit ; l'hôte fournit descriptions, requêtes et
  valeurs. Pas de classe/fichier/clé réservée du kernel par comportement nommé.
  Les déclarations walk/jump/dash de Studio appartiennent au consommateur de test.
  Exigences U19/U20/U22, confirmées dans la conversation. Le choix précis de
  syntaxe C++ n'est pas une ABI ou un format persistant déjà décidé.
- **D02 — Interprétation et composition réelles.** Les informations de mouvement
  portent conditions, phases/contrôles, limites, coût et état complet de jonction.
  Le kernel compose des primitives mathématiques et interroge géométrie/contacts/
  physique hôtes. Une extension native reste possible pour une capacité non
  exprimable ; aucune déduction magique depuis le seul nom « dash » ou « wall-run ».
  Alternatives : obliger un MovementModel C++ par déclaration simple, renommer
  seulement les anciennes factories, ou prétendre interpréter une physique absente.
  Fondements indépendants S01/S03/S68 ; limites : MuJoCo n'est ni navigation ni
  dépendance retenue, OMPL ne fournit pas les validateurs hôtes de RGN.
- **D03 — Un seul produit, plusieurs services substituables.** Conserver les
  propriétaires approuvés et leurs registres ; les builders composent leurs
  configurations/capacités effectives. Aucun méga-objet qui recopie les solveurs,
  aucun bus d'événements par calcul ni option publicitaire vers un service absent.
  Même géométrie/ressources/résultats, validation des jonctions après smoothing ou
  steering. Alternatives : framework parallèle et moteur par mouvement/dimension.
  Fondements S18/S03/S01, sans compter deux pages du même travail.
- **D04 — Recherche statique et réparation explicites.** Catalogue cible Dijkstra,
  A*, LPA*, D* Lite et D*. L'A* existant, même à borne nulle ou fractionné, ne
  qualifie pas tous ces services. Prévoir identité, prédécesseurs et changements
  sous révision pour l'incrémental, avec état retenu borné. Pas d'alias factice de
  stratégie ni de sélection silencieuse. Exigence U05 précisée ; sources
  S65/S66/S08/S67 et formulation S40. LPA* et D* Lite sont des travaux liés,
  pas deux benchmarks indépendants prouvant une performance RGN.
- **D05 — Mondes 2D, 2,5D et 3D.** Les providers portent plans, surfaces avec
  relief/niveaux et volumes ; les solveurs consomment états/transitions et les
  mouvements leurs capacités. Repères et conversions explicites, pas d'axe
  supprimé implicitement, solveur dupliqué ou physique Minecraft imposée.
  Exigence U21 ; séparation S03/S21/S36. Qualifier ces usages séparément ; une
  représentation de points ou un hôte Ground coplanaire ne les prouve pas tous.
- **D06 — Préserver le travail générique qualifié.** La source de mouvements
  Volume en cours de livraison est indépendante des noms de comportements :
  choix modèle/horizon/durées communs avec Ground, variantes vitesse/état hôte,
  connexions spatiales partagées, A* et validation du corps. Elle est un service
  interne consommable par les futurs builders, pas une API haut niveau déjà finie.
  Archiver son lot/tests et la correction du raccourci purement géométrique, puis
  migrer ses déclarations de test avec celles de Ground. Ne pas poursuivre un hôte
  de vol sur les anciennes factories pour contourner la priorité utilisateur.
  Fondements S02/S03/S36 pour états/mouvements, S18/S40/S63 pour actions bornées.
- **D07 — Migration sans chemins concurrents.** Inspecter kernel, package, Studio,
  tests, CMake/Gradle et docs avant retrait. Remplacer les consommateurs et retirer
  les anciennes factories, clés et fichiers ensemble, sans aliases de compatibilité
  inutilisés. Garder licences, steering utilisateur, Foxglove, FlameGraph et preuves.
  Tests du composant et régressions directes uniquement, SDK/arbres réutilisés,
  sorties optées bornées. Exigences U09/U10/U12 et mécanismes S18/S15/S16.

- **D08 — Première déclaration composable, sans alias des prototypes.** Un
  MovementBuilder assemble données de cinématique (limites et métrique spatiale
  ou plan orthogonal à la gravité), objectif, conditions de support/contact,
  politique de vitesses aux bornes et plafond de contrôle. Toutes ces sections
  sont explicites, sans valeurs comportementales implicites. Un transfert sous
  gravité déclare les intervalles permis de vitesse et de changement de vitesse
  sur l'axe ; aucun signe de lancement n'est imposé par un nom de comportement.
  Un interpréteur immuable compose ces contraintes autour du noyau cubique commun,
  puis le contrat hôte valide le corps. Pas quatre factories rebaptisées, pas de
  code numérique dupliqué dans Studio. Données/actionnement S68, validité S03,
  composition S01 ; courbes et enveloppes S51/S50/S52. Limites : une seule portion
  cubique, gravité uniforme, état hôte opaque constant ; composition multi-phase
  et builders globaux restent à qualifier, sans options factices pour les annoncer.
- **D09 — Déclarations hôtes et retrait atomique.** Les noms, clés et valeurs de
  walk/jump/dash/vol passent dans les déclarations de démonstration Studio. Le SDK
  n'expose que les données/builder et l'extension MovementModel générique. Retirer
  movement_models.h, les fichiers walk/dash/jump/translation et leurs anciens
  symboles/enregistrements, sans shim. Migrer le consommateur public et les tests,
  préserver les réglages/fixtures et les garanties d'exécution déjà qualifiées.
  Construction builder sans allocation, modèle possédé partagé à configuration
  figée ; coûts contrôles/allocateur séparés et mesurés. S18/S03/S68 ; demande
  utilisateur U19/U20/U22. Les futurs bindings consommeront le contrat retenu,
  sans figer maintenant un format disque ou une ABI.

- **D10 — Préparer les phases avec les candidats existants.** Une phase référence
  un modèle déjà déclaré/compilé dans le profil, une durée et un but final ou une
  requête d'endpoint hôte. Un builder compose ces données sous quotas, en dérivant
  l'état initial de chaque phase de l'état terminal complet de la précédente.
  Chaque phase repasse par prepareMovement ; résultat possédé publié seulement
  après validation de toute la séquence et du but final exact. Ne pas fusionner
  contacts/impulsions en un programme cubique fictif. Alternatives : liste de points
  présumée sûre, modèles recréés par candidat, physique copiée ou second exécuteur.
  S01/S02/S03 ; ownership S18 et données/actionnement S68. Les modèles du profil
  sont partagés ; aucune classe C++ hôte par comportement n'est requise.
- **D11 — Requêtes hôtes et mémoire explicites.** Requête opaque sous révision,
  contexte corps/départ actuel/but/temps de phase et crédits/scratch coopératifs.
  L'hôte retourne les données d'un état, pas une trajectoire préfabriquée. Révision
  monde/requêtes et modèles capturées, puis contrôlées après callbacks et avant
  publication. Copier uniquement candidats/refs modèles par phase ; tableaux
  d'entrée empruntés pour l'appel, sans échapper. Quotas distincts nombre de phases,
  scratch global/préparation et résidence ; croissance incluse et aucun grant
  implicite. Ajouter manque de données et limite de phases aux refus de mouvement,
  avec leur correspondance explicite dans la recherche. S18/S03/S62 ; modèle
  de recherche S40. Pas de copie de monde ni format persistant ajouté.
- **D12 — Qualification sans élargir la garantie d'exécution.** Cinq catégories
  ciblées : composition/jonctions, requêtes/données, validité, ressources, intégration.
  Exercer les mêmes contrôleurs et forces sur un enchaînement à jonction stationnaire,
  sans présenter cela comme une autorité atomique pour toutes les phases. La gestion
  d'engagement/arrêt et des jonctions dynamiques pendant l'exécution reste à qualifier
  avant de clôturer la composition multi-phase. S03/S55/S18, sans second protocole.
  Les builders globaux et la sélection de routes restent au périmètre global.
- **D13 — Une autorité pour la séquence.** Étendre MovementExecution et ses
  commandes/reçus existants : la fin d'une phase intermédiaire garde le propriétaire,
  une commande de transition remplace le candidat sous ce même propriétaire et
  les numéros de commande restent monotones. Seule la dernière phase libère
  normalement le contrôle. Refus/issue inconnue/interruption utilisent le même
  protocole, sans contrôleur enveloppant ni second moteur. Alternatives : libérer
  puis reprendre à chaque jonction, assembler des exécuteurs indépendants, ou
  annoncer la réussite de toute la séquence depuis sa seule préparation.
  Fondements indépendants S55/S18/S03 ; enchaînement d'état S02. Les commandes
  ne rendent pas la physique transactionnelle : après effets, suivre l'autorité
  réellement observée et réconcilier avant une autre émission.
- **D14 — Jonction observée et préparation explicite.** L'admission initiale
  vérifie toutes les révisions de modèles une fois ; chaque admission ultérieure
  vérifie le modèle concerné, le monde et les requêtes sous révision. Une jonction
  acceptée sous les tolérances publiques ne valide pas automatiquement un mouvement
  depuis son état réel. Préparer une fois la phase suivante depuis cet état complet
  avec ses limites MovementChecks explicites, son modèle/durée/but déclarés et le
  même budget cumulatif. Pas de snap, de retry ou de hausse de crédits. Le candidat
  ainsi revalidé porte son coût effectif ; l'ancienne estimation de séquence n'est
  pas une nouvelle preuve d'optimalité. Alternatives : exiger l'égalité binaire à
  chaque jonction, appliquer une courbe décalée sans validation ou rescanner P
  modèles par tick. S03/S02/S18, séparation résultat/effets S55. Travail propre
  O(P) à l'admission puis O(1) par étape, hors préparation/sampling/physique hôtes.
- **D15 — Tests directs de l'autorité composée.** Cinq catégories : protocole,
  jonctions, observations/révisions, interruptions et ressources. Exercices par
  forces sur support à vitesse non nulle, perturbation tolérée revalidée, refus
  de préparation, reçu inconnu/dupliqué, interruption entre phases et épuisements.
  Rejouer seulement phases/exécution/package et consommateurs Studio directs du
  protocole modifié. S03/S55/S18 ; le banc ne qualifie pas l'arrêt aérien universel,
  toutes les requêtes hôtes ou l'intégration Minecraft.
- **D16 — Résolution typée et possédée.** Appliquer commun → profil → requête
  par remplacement explicite de sections cohérentes : stratégie, limites recherche,
  vérifications de mouvement, quotas de séquence, exécution et sortie du chemin.
  Une option absente hérite ; zéro reste une valeur, jamais un code d'héritage.
  La politique de surcharges de requête est explicite par section, sans droit de
  changer corps/modèles/capacités via un réglage. Chaque section conserve son
  origine, les trois révisions d'entrée et la révision effective. Résultat possédé
  immuable ; changement ultérieur = nouvelle résolution pour une nouvelle demande,
  sans mutation d'un calcul/contrôle existant. Valider chaque couche fournie,
  refuser les surcharges interdites même égales ; pas de merge caché de champs.
  Alternatives : property bag/enum géant, fusion récursive implicite, valeurs par
  défaut cachées ou mutation globale. S69/S70/S18, trois projets indépendants.
  La longueur de clé de stratégie est bornée explicitement ; son stockage de
  configuration et le contrôle fixe restent distincts des quotas d'algorithme.
- **D17 — Builder de navigation, services existants.** Assembler corps/requêtes
  physiques hôtes, configurations résolues, choix de mouvements et provider Ground,
  Volume ou source avancée. Le plan possède ses sources générées, l'adaptateur
  commun et la requête réelle du registre ; aucun choix de service absent ni
  fallback silencieux. Après recherche : copie entière bornée, description des
  actions et préparation de la séquence, puis transfert vers MovementExecution.
  Préserver les états complets et les modèles ; permettre des endpoints déclarés
  directement dans les phases pour ne pas fabriquer de requêtes hôtes pour des
  états déjà connus. La géométrie du corps reste fournie par MovementWorld, sans
  approximation de forme imposée par le builder. Alternatives : autre solveur,
  façade qui oblige encore l'utilisateur à réassembler la pipeline ou source
  gardée vivante par des pointeurs dans le résultat. S18/S03/S21 ; continuité S02.
- **D18 — Ressources et qualification de la composition.** Conserver le budget
  cumulatif fourni par l'appelant, les caps des sources, recherche, chemin,
  assemblage et séquence. Mémoire de contrôle/configuration et monde séparés.
  Libérer les emprunteurs avant leurs propriétaires ; un résultat préparé survit
  au plan sans retenir une ressource temporaire. Un advance appelle la recherche
  une fois puis prépare le résultat sous quota, pas de retry ou renouvellement.
  Cinq catégories : couches/provenance, sélection/capacités, parcours physiques
  Ground/Volume, invalidation/annulation et ressources/propriété. Tests directs
  des phases modifiées et package, pas de campagne des autres algorithmes.
  S18/S03/S07, trois projets indépendants ; les quotas coopératifs ne préemptent
  pas un callback hôte bloqué. Smoothing/steering/ORCA absents restent au backlog.
- **D19 — Capacité physique explicite, dans l'hôte.** ForceBodySettings déclare
  support requis ou contrôle libre, et une tolérance d'événement de vitesse.
  Modifier les déclarations/appels et le catalogue de configuration Studio ensemble,
  sans défaut implicite. Un ForceWorld de test étend les requêtes existantes avec
  validation géométrique d'un mouvement réellement intégré, indépendante d'un
  candidat périmé ; BoxBodyWorld/GroundWorld partagent leur vérificateur existant.
  Kernel, ABI et noms de mouvements restent inchangés. Alternatives : FlightHost
  dupliqué, candidat artificiel pour le stationnaire, ou mode déduit d'un nom.
  S18/S03/S57, trois projets distincts ; domaine limité du banc explicite.
- **D20 — Freinage et maintien par forces.** Pour le contrôle libre, choisir une
  décélération au plus égale au réglage public et réalisable sous la borne de
  force isotrope, gravité uniforme et masse constante. Déduire la borne positive
  de |m(-b*d-g)| ≤ F, vérifier la force finale sans relâcher la limite, puis
  intégrer depuis l'état réel jusqu'à l'événement fini vitesse nulle. Valider la
  courbe entière et chaque pas avant effets. Projection numérique seulement à
  cet événement sous la tolérance explicite ; aucune position cible recopiée.
  Après arrivée/arrêt, idleTick explicite applique -m*g et valide le corps, sans
  commande de navigation cachée. Alternatives : zéro vitesse instantané,
  gravité supprimée, état gelé sans tick ou force dépassant sa capacité.
  S57/S58/S71 : physique et actionnement, pas une preuve de notre implémentation.
- **D21 — Effets, révisions et qualification.** Même grant/reçu inconnu jusqu'à
  l'arrêt réellement observé. Budget physique séparé et cumulatif ; refus de
  force/monde/mémoire conserve l'autorité et ne publie pas de faux arrêt. Contrôler
  révision, couverture complète et version physique après validation avant effets.
  Une perturbation ou édition réévalue le freinage depuis le corps réel, sans
  nouvelle recherche ni renouvellement de grant. Cinq catégories : arrêt physique,
  maintien/gravité, capacités, monde/observations et ressources/protocole. Rejouer
  seulement hôte partagé, parcours/éditions Studio et consommateurs natifs directs.
  S55/S03/S18, trois projets indépendants ; arrêt infaisable reste explicite.
- **D22 — Borne stationnaire exacte, mesurée.** Le profil réel de 16 384 arrêts
  suivis de ticks de maintien attribue 58,63 % du poids inclusif à ForceMotion::bounds.
  Si vitesse, accélération et jerk sont EXACTEMENT nuls, la fonction est constante :
  retourner sa position/borne ponctuelle après validation des temps, sans calculer
  des intervalles de puissances inutiles. Aucun seuil de vitesse, aucun skip de
  validation du corps/monde/versions/budgets, même nombre de ticks. O(1) temps et
  mémoire, pas d'allocation ; taille du monde et callbacks exclus. Alternatives :
  gel sans tick ou cache géométrique périmable. S18/S52/S57, trois projets distincts ;
  l'identité constante est mathématique, pas une approximation de trajectoire.
  Conserver sources/profil avant, refaire les mêmes compteurs et trois mesures
  natives après ; aucun gain produit général déduit d'un profil Debug sans obstacles.

- **D23 — Migrer le consommateur Studio vers la composition commune.** Avant
  d'ajouter Volume à l'interface, retirer de GroundJourney sa copie de construction
  de source, adaptateur/recherche, copie de chemin, préparation par action et
  contrôleur recréé par action. NavigationBuilder prépare une séquence possédée ;
  Studio échantillonne ces mêmes candidats pour l'affichage puis les transfère
  une fois à MovementExecution. Une autorité et un grant sur toutes les phases,
  mêmes observations/révisions/budgets et admission des éditions après arrêt.
  Les quotas de séquence et la stratégie/clés deviennent des réglages explicites
  du format Studio, consommés par la configuration résolue existante. Aucun nouveau
  contrat kernel, défaut caché, fallback ou service absent. Alternatives : dupliquer
  ce pipeline dans un VolumeJourney, garder un contrôleur par action ou conserver
  un chemin après sa préparation sans consommateur. S18/S03/S55, trois sources
  indépendantes relues : ownership, validité hôte et progression/annulation ; elles
  ne prouvent ni notre exécution ni une transaction physique. Cinq catégories
  parcours/contrôles/horloge/profils/ressources, plus les éditions directes ; tests
  du modèle Studio et sanitizers, compilation du renderer consommateur inchangé.

- **D24 — Une scène et un parcours Studio, deux providers réels.** La définition
  de développement sélectionne Ground ou Volume ; PreviewScene possède le résultat
  du provider choisi sous révision commune, et le même parcours appelle Ground ou
  Volume sur NavigationBuilder. Renommer les propriétaires devenus communs sans
  aliases obsolètes. Déclarations et variantes de vol sont des données de Studio,
  configurées avec les quotas ; seul le profil sélectionné est admis. Même hôte
  par forces, supports facultatifs et domaine connu fermé pour Volume ; aucun
  contact ni espace libre déduit d'un Ground fictif. Valider le corps entier, y
  compris arrêt/maintien/publication, avant effets. Pas de changement de domaine
  d'un corps en cours par une édition ; sélectionner le parcours au lancement.
  Vue/renderer lisent révision, provider et métriques, jamais l'autorité physique.
  Alternatives : deux applications/pipelines, navmesh empilé pour le vol ou
  validation de centres seulement. Fondements S18/S03/S36, trois travaux distincts
  relus : ownership, validation hôte et topologie volumique ; physique S57/S58/S71.
  Rendu/édition reprennent les snapshots S33/S34 et l'ownership S18. Cinq catégories
  Volume : scène/provider, parcours, interruption/maintien, éditions/révisions,
  ressources/refus ; régressions directes Ground et consommateurs des headers
  renommés, puis captures graphiques ciblées et profil borné du parcours réel.
  Le contrat Volume existant est LOCAL : la physique/recherche Volume de Studio
  utilisent ce même repère, et la vue traduit explicitement observation/prédiction
  vers le monde du renderer. Ground garde son contrat d'état monde. Aucun changement
  implicite du contrat kernel ni tolérance élargie pour faire passer une translation.
  L'édition d'origine Volume est refusée tant que l'hôte ne sait pas rebaser son
  repère ; elle ne doit pas déplacer le corps en changeant seulement l'affichage.
  Une régression Ground a produit une capture mais pas de résumé stdout, non
  reproduite sur les deux variantes rejouées. Le snapshot Sokol documente que
  sapp_run ne retourne pas sur toutes les plateformes : retirer les résumés après
  cet appel, les émettre dans la fin de cycle possédée avant destruction graphique
  et vérifier fflush. Cause exacte du stdout vide non isolée ; ne pas déclarer le
  premier essai passant ni modifier ses critères. S33/S18/S55 pour cycle, durée
  de vie et résultat ; requalifier seulement la fenêtre et ses scénarios directs.

Sources et limites : [catalogue](docs/research/refoundation_sources.md).
Aucune qualification globale, de multi-agent ou de vol observé déduite d'un test
ciblé. Les demandes de builders et de composition sont approuvées ; ne pas
redemander leur autorisation. Proposer seulement les choix majeurs qui dépassent
ces accords, sans imposer un nouveau framework.

### Prochaine action

Raccorder la scène Volume éditable à l'interface Studio avec le builder commun
et l'hôte physique partagé qualifié. La [composition Ground de Studio](docs/studio.md#shared-composition)
consomme désormais ces services : étendre la scène, le propriétaire du parcours,
l'inspecteur et le renderer aux providers Ground/Volume en préservant ce pipeline
commun. Conserver les commandes/reçus, budgets explicites et observations
indépendantes des positions prédites ; retirer les branches devenues inutiles.
Pas de second moteur, de stop instantané ou de commandes cachées. Qualifier le
parcours visible, ses éditions/interruption/refus et les régressions directes,
sans annoncer une physique universelle depuis l'hôte analytique de développement.
Le catalogue des déclarations/capacités communes et les familles de stratégies
restantes gardent leur périmètre ; les sections de navigation déjà résolues ne
les rendent pas implicitement disponibles.

### Cinq catégories de validation

1. **Déclarations et builders** : données requises manquantes/valides, paramètres,
   capacités, profils, provenance et refus explicites ; pas d'alias de comportement.
2. **Composition physique** : phases/jonctions/état complet, corps et trajectoire,
   limitations de contrôle, contact et host queries, absence de succès fabriqué.
3. **Stratégies et domaines** : service réel choisi via contrat, requêtes statiques
   distinctes de réparation ; plan/surfaces/volume sans duplication des mécanismes.
4. **Révisions et ressources** : données modifiées/absentes, annulation, quotas,
   allocations refusées, état retenu et durées de vie, sans retries ni croissance cachée.
5. **Consommateurs et retrait** : package/Studio/tests directs migrés, anciens
   symboles/fichiers/enregistrements retirés, mesures et FlameGraph pertinentes
   conservées ; aucune campagne complète ou SDK supplémentaire par essai.

Documenter les résultats dans `docs/` avant de remplacer cette tâche. L'API
haut niveau et le vol ne sont pas finis par cette réaffirmation du cahier des charges.
