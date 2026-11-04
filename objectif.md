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
complètes. Leur autorité d'exécution et les builders globaux restent à réaliser. Corriger cette
surface complète avant d'étendre la démonstration de vol. Préserver les mécanismes génériques utiles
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

Sources et limites : [catalogue](docs/research/refoundation_sources.md).
Aucune qualification globale, de multi-agent ou de vol observé déduite d'un test
ciblé. Les demandes de builders et de composition sont approuvées ; ne pas
redemander leur autorisation. Proposer seulement les choix majeurs qui dépassent
ces accords, sans imposer un nouveau framework.

### Prochaine action

Raccorder la [séquence préparée](docs/kernel.md#movement-phases) au propriétaire
d'exécution existant : admission sous révisions, observations aux jonctions et
engagement/arrêt/interruption cohérents, y compris jonctions non stationnaires.
La préparation seule et deux contrôleurs admis séparément à l'arrêt ne clôturent
pas cette autorité. Préparer ensuite les builders corps/navigation qui composent
ces services et les configurations/profils, sans second protocole ou solveur.
Le raccord physique de vol reprend après cette correction. Les autres stratégies
et domaines restent au backlog sans alias ou option factice.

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
