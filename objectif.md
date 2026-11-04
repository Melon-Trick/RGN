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

Ces décisions appliquent l'accord existant ; elles ne figent pas une nouvelle
physique, un format produit de profil ou des bindings. Toute extension majeure
hors T05 doit faire l'objet d'une proposition explicite avant implémentation.
Sources, alternatives et limites : [catalogue](docs/research/refoundation_sources.md).
Préserver le steering utilisateur, les licences et Foxglove.

### Prochaine action

Relire les références primaires Volume et les contrats actuels de géométrie,
recherche et ressources. Préparer dans cette tâche les contrats concrets et les
règles de classification/corps/inconnu, comparer stockage et voisinage, obtenir
trois sources indépendantes pertinentes pour chaque nouveau choix d'algorithme.
Puis implémenter une première tranche du provider et son consommateur A* commun
dans l'accord déjà donné. Ne pas commencer les bindings, le multi-agent ou une
physique de vol non définie pour contourner cette étape.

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
