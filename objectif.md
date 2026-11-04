# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T11 : représentation Volume et recherche commune

### Contexte et résultat attendu

Le [parcours Ground de Studio](docs/studio.md#scene-edits) est qualifié dans son
modèle coplanaire marche/saut/dash, avec application observée et éditions admises.
La seconde démonstration demandée est le vol entre obstacles 3D. Aucun provider
Volume ni modèle/hôte de vol n'est encore livré ; les navmeshes ne décrivent pas
le libre espace volumique. Ne pas étendre implicitement l'hôte Ground à la physique
aérienne ni déduire une arrivée depuis un chemin de points.

Cette tâche réalise d'abord le propriétaire Volume sparse du socle T05 : données
possédées et révisées, précision/configuration/quotas explicites, lecture du libre
espace et consommation par la recherche partagée. La qualification reste celle
d'une représentation et d'un graphe discret ; le mouvement de vol, son arrêt
physique et son raccord Studio seront qualifiés ensuite. Aucun second solveur,
vecteur géométrique, budget ou framework de publication par domaine.

### Décisions, raisons, alternatives et sources

- **D01 — Une adaptation de domaine dans le kernel existant.** Respecter les
  propriétaires approuvés : représentation sous `world/volume`, adaptation à la
  recherche dans son propriétaire, mêmes géométrie double, ressources, révisions
  et A*. Créer seulement les dossiers portant du contenu utile. Alternatives :
  moteur de vol séparé ou navmeshes empilés. Accord utilisateur T05/U18 ;
  responsabilités S18/S03/S36, recherche S07/S03/S40. Ne pas compter Nav3D et
  l'article Brewer comme deux fondements indépendants.
- **D02 — Définir les entrées de collision avant l'occupation.** Préciser comment
  l'hôte fournit la géométrie ou un vérificateur conservatif de région, les unités,
  le corps/clairance et la frontière du domaine. Une collection de triangles
  ouverts ne définit pas implicitement un solide fermé. Documenter les limites
  et alternatives avant d'implémenter leurs types concrets ; aucune convention
  ancienne, taille de voxel, profondeur ou marge comportementale reprise par
  défaut. Validité hôte S03, représentation S36, contrats/propriété S18.
- **D03 — Petit stockage sparse, pas une garantie mémoire universelle.**
  Comparer les représentations et coûts de construction/voisinage à partir des
  sources primaires, avec au moins trois travaux pertinents indépendants pour
  le choix concret. La famille SVO est approuvée ; ordre Morton, liens de voisins,
  encodage des feuilles et streaming ne sont pas sélectionnés automatiquement
  parce qu'ils apparaissent dans une référence. Alternatives et limites chiffrées
  à consigner ici avant réalisation. S36 décrit une adaptation au vol ; S18/S03
  encadrent les ressources et la validité, sans prouver sa meilleure performance.
- **D04 — Validité et provenance observables.** Un espace absent/inconnu ou une
  limite atteinte ne devient jamais libre ni `noPath`. Une topologie quantifiée
  n'est pas une preuve de mouvement du corps. Les vues cohérentes et candidats
  non publiés conservent leurs durées de vie ; résultat périmé explicite après
  changement. Ni reconstruction/retry implicites ni conservation sans plafond.
  Alternatives : bool d'occupation sans contexte ou copie du monde par recherche.
  S03/S12/S18, obligations déjà approuvées dans T05.
- **D05 — Qualification proportionnée.** Réutiliser arbres/SDK et mécanismes PMR,
  crédits cumulatifs et annulation existants. Ajouter un scope Volume seulement
  lorsque ses cibles existent ; ne pas lancer la campagne Ground ou Studio pour
  un lot limité au provider. Profil CPU/mémoire opté sur un workload réel, avec
  entrées/résultats comparables ; conserver FlameGraph et les preuves précédentes.
  Aucune dépendance distante, rapport automatique ou SDK par essai.
  Exigences U09/U10/U12 ; mécanismes S18/S15/S16.
- **D06 — Classification locale d'une région entière.** Un contrat hôte classe
  des AABB locales fermées : libre/occupé garantissent toute la région ; mixte
  signifie géométrie connue mais non homogène, inconnu signifie données absentes,
  et mixte avec inconnu permet de raffiner une disponibilité partielle. À la
  résolution choisie, le mixte connu reste mixte, le mixte avec inconnu devient
  inconnu ; ni l'un ni l'autre ne devient libre. Le builder possède le résultat
  immuable et ne garde pas le classificateur. La géométrie est indépendante du
  corps ; clairance/enveloppes et mouvements sont des consommateurs distincts.
  Alternatives : inférer des solides depuis des triangles ouverts, ou recopier
  un arbre par profil. S03/S36/S62, trois travaux indépendants.
- **D07 — Feuilles implicites et descripteurs compacts.** Stocker un descripteur
  par région subdivisée : indice uint32 du premier enfant interne, identité du
  parent et un mot de 24 bits de classes + 8 bits d'enfants internes. Les feuilles
  n'ont pas d'objet alloué ; chaque groupe de huit a ses identités implicites.
  Rang par popcount vers les seuls enfants internes contigus. Pas d'AABB, agent,
  pointeur ou six liens voisins par cellule. La taille effective sera mesurée,
  pas promise pour toute ABI. Reconstruction des bornes par subdivision ; pile
  temporaire bornée, sans récursion de profondeur hôte. Alternatives : grille
  dense, AABB par cellule, huit descripteurs explicites par branche, liens voisins
  pré-calculés. Ces derniers économisent du parcours mais coûtent du stockage.
  Structure/compromis S61/S36/S62 ; parents/voisins S63 en complément. L'encodage
  est original, pas une reprise de code, format disque ou licence de ces projets.
- **D08 — Résolution et arrondis explicites.** Domaine AABB non dégénéré,
  origine double déclarée et profondeur maximale fournie. Pas de profondeur
  comportementale cachée ; l'indice uint32 limite structurellement le nombre
  adressable de nœuds. Une subdivision nécessaire dont le milieu n'est plus
  strictement intérieur refuse numériquement, sans cellule dégénérée ni epsilon
  inventé. Les requêtes sont locales ; convertir des positions hôtes absolues
  reste une opération explicite, pas une garantie de précision infinie.
  Alternatives : quantifier silencieusement en float ou fixer 21 niveaux pour
  un Morton 64 bits. Précision S41/S43/S52 ; regroupement d'indices S61/S36/S62.
  Exiger le mode round-to-nearest et l'absence de fast-math, sans changer le mode
  du client ; vérifier le mode aux opérations et après callbacks. Alternative :
  supposer que des flags de compilation rendent tout mode dynamique fiable.
  Contrat numérique S43/S52/S64, trois travaux indépendants.
- **D09 — Construction et requêtes bornées.** Reprendre la ressource de quota
  PMR et les crédits cumulés existants. Séparer scratch, stockage retenu et
  contrôle fixe ; compter la croissance transitoire de vecteur, pas seulement
  sa taille finale. Refus de callback/révision/allocation/travail distincts,
  candidat partiel jamais publié. Localisation O(profondeur), visite avec
  élagage et classification d'enveloppe O(nœuds visités), scratch O(profondeur)
  sous plafond fourni ; coûts allocateur/classificateur/sink exclus et commentés.
  Alternatives : pile native non bornée ou recopier toutes les cellules pour
  interroger une région. S18/S03/S62 ; parcours hiérarchiques S61/S63/S36.
- **D10 — Complétude à l'épuisement dans la recherche partagée.** Ajouter au
  contrat SearchSpace un statut final constant/sans exception, consulté une
  fois seulement lorsque la frontière est épuisée. Le défaut autorise `noPath`
  dans le modèle déclaré des sources existantes. Une source partielle peut
  rendre `missingData` à cette étape, sans empêcher une solution déjà connue
  d'être trouvée. Facturer ce contrôle et vérifier la révision avant/après.
  Alternatives : arrêter dès qu'un voisin inconnu est vu, second solveur/retry,
  ou drapeau de visite par requête dans le monde partagé. Modèle de recherche
  S40, données inconnues S62, séparation validité/planification S03 : trois
  travaux indépendants. La provenance/résolution fait partie du modèle, pas
  une garantie d'impossibilité physique. Pas de nouvelle stratégie de recherche.
- **D11 — Graphe Volume implicite et ancrages exacts.** Deux états d'ancrage
  locaux plus les centres des feuilles libres ; conserver les positions d'entrée
  exactes. Même feuille : lien géométrique direct. Sinon entrée/sortie du graphe
  par les centres, voisins par face d'aire positive, avec tailles différentes.
  Énumération par visites de faces élaguées, pas une matrice d'arêtes ou une liste
  de toutes les cellules par agent. Coûts de distance et borne nulle, explicitement
  topologiques ; aucune locomotion ou traversée de corps certifiée par ce graphe.
  Alternatives : snap aux centres, voisinage uniforme, diagonales par coin ou
  heuristique empruntée à une locomotion différente. S36/S63/S40 ; validation de
  mouvement distincte S03/S02/S01. Cache éventuel limité à la preuve des deux
  ancrages fixes sous révision, jamais à une progression de recherche dans Volume.
- **D12 — Couverture et identités du provider substituable.** Volume expose une
  métadonnée sémantique `fullyKnown` sous révision : aucune région indisponible
  dans le domaine représenté, sans confondre cela avec « tout libre ». La source
  n'infère pas cette promesse depuis des compteurs de diagnostic ni des IDs
  supposés contigus ; elle garde les IDs uint32 opaques du provider. Statut final
  global conservatif si de l'inconnu reste ailleurs, sans bloquer un chemin connu.
  Alternatives : relire toutes les cellules à chaque évaluation ou rendre le
  contrat dépendant d'un seul encodage d'octree. S18/S03/S62 ; voisinage S63/S36/S40.

Ces décisions appliquent l'accord existant ; elles ne figent pas une nouvelle
physique, un format produit de profil ou des bindings. Toute extension majeure
hors T05 doit faire l'objet d'une proposition explicite avant implémentation.
Sources, alternatives et limites : [catalogue](docs/research/refoundation_sources.md).
Préserver le steering utilisateur, les licences et Foxglove.

### Prochaine action

Le [provider](docs/kernel.md#volume-provider) est qualifié : cinq catégories,
package et consommateurs installés Windows/Linux, cinq catégories ASan/UBSan,
profil CPU réel et allocations. Une classification seule n'est pas un parcours.
Raccorder maintenant son voisinage au même A*, en préservant les ancrages exacts
au lieu de les remplacer par le centre d'une cellule. Définir les identités et
actions sans allocation d'une arête par paire de cellules ; comparer les voisins
de tailles différentes par faces, sans supposer une grille uniforme.

Point de contrat à résoudre dans le même propriétaire : une route connue doit
rester trouvable malgré de l'inconnu ailleurs ; après épuisement du graphe connu,
des données absentes doivent rendre `missingData`, pas un faux `noPath`. Distinguer
ce besoin d'un graphe conservatif à résolution choisie et d'une preuve d'impossibilité
physique. Examiner le traitement de fin d'énumération du contrat de recherche
partagé, sans second solveur/retry ni drapeau mutable par recherche dans le monde.
Préserver les plafonds de scratch, la révision et les refus lors des callbacks.
Ne pas commencer les bindings, le multi-agent ou une physique de vol non définie
pour contourner cette étape. T11 reste ouvert jusqu'à sa recherche commune qualifiée.

### Cinq catégories de validation

1. **Construction et lecture** : espace ouvert, obstacles et subdivisions
   adaptatives ; vérifier région, classification et ownership, pas seulement
   un nombre de nœuds.
2. **Géométrie et corps** : détours horizontaux/verticaux, passages étroits,
   frontière du domaine, conventions de contact et limites de résolution.
3. **Recherche partagée** : parcours et impossibilité du graphe annoncé,
   ancrages sans snap, annulation et limitation ; pas d'exécution fictive.
4. **Révisions et précision** : monde édité, vues périmées, inconnu/données absentes,
   repères translatés et refus numérique explicite.
5. **Ressources et intégration** : travail/scratch/résidence, refus d'allocation,
   package/consommateurs directement affectés, mesures et profil CPU ciblé.

Documenter les résultats dans `docs/` avant de remplacer cette tâche. Un provider
Volume qualifié ne termine ni le parcours de vol observé ni la refonte globale.
