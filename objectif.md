# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T12 : frontière déclarative et composition avant la suite du vol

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
Le parcours volumique natif contourne un obstacle sous gravité ; son arrêt aérien
et le raccord Studio restent à réaliser. Préserver les mécanismes génériques utiles
(géométrie, ressources, recherche, candidats, révisions, validation/observations),
pas la forme des factories de test. Le corps réel reste appliqué par l'hôte.
T12 n'est pas terminé et son vol observé reste à réaliser après ce raccord.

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

Sources et limites : [catalogue](docs/research/refoundation_sources.md).
Aucune qualification globale, de multi-agent ou de vol observé déduite d'un test
ciblé. Les demandes de builders et de composition sont approuvées ; ne pas
redemander leur autorisation. Proposer seulement les choix majeurs qui dépassent
ces accords, sans imposer un nouveau framework.

### Prochaine action

Compléter le vol réellement commandé : l'hôte de test applique déjà le détour 3D
via le builder commun, mais son arrêt actuel dépend d'un support. Définir puis
qualifier l'interruption aérienne, la stabilité après arrivée et les changements
de monde sous quotas physiques explicites, avec les mêmes commandes/reçus et
une physique hôte indépendante des positions prédites. Raccorder ensuite la scène
Volume éditable à Studio et retirer sa composition dupliquée lorsqu'elle sera
remplacée. Pas de second moteur, de stop instantané ou de commandes cachées.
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
