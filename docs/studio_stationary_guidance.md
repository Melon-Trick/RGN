# Guidance stationnaire Studio

`arrival_placement.allow_stationary_guidance` autorise une reprise spatiale des
routes Ground simples issues du placement initial. Cette permission est distincte
de `allow_rested_retarget`, désactivée par défaut et persistée dans la scène.
Les constantes omises viennent du schéma de configuration généré.

La stratégie attend qu'il existe une occupation terminée et que tous les membres
encore actifs soient classés `stalled` par leur moniteur natif ; au moins un membre
doit être hors de sa place attribuée, même s'il est déjà dans la grande région
originale. Elle ne freine pas les membres qui
progressent encore. Aucun nouveau seuil de temps ou de distance n'est introduit.

La transaction commune capture tout le groupe, prévisualise son freinage avec les
contrôleurs natifs, attend le repos exact puis prépare tous les remplacements.
Chaque route vise sa place attribuée initialement, à précision inchangée.
Le proposant public natif contourne les corps garés, représentés par leurs sphères
enveloppant toutes les orientations ; les décalages physiques réels sont conservés.
Les autres membres restent soumis à l'admission commune des intentions physiques.
Une proposition n'est jamais une autorisation de mouvement ni une arrivée.

Le terrain est retenu indépendamment de l'ancien plan. Le support du nouveau plan
compose le terrain et le même certificat scalaire natif pour les corps garés.
L'ajustement des courbes ajoute leur erreur certifiée au rayon du chord ; les
raccourcis ultérieurs repassent par ce support. Le worker n'est annoncé que si
le terrain retenu accepte les requêtes concurrentes. Les crédits géométriques
sont atomiques ; aucun verrou n'entoure un callback de terrain.

## Configuration et refus

- `arrival_placement.enabled` doit être actif. Réservations, formations, trafic,
  programmes répétés, actions/modèles et politiques hôtes ne sont pas pris en charge.
  Toute occupation activée doit appartenir au groupe gardé : un corps inconnu ou
  sans programme n'est pas omis du certificat.
- `guidance_prediction_modes` est une autorisation optionnelle, ordonnée et non
  vide de politiques natives : suivi `0`, préfixe de freinage `1`. Absence ou
  `null` signifie absence de cette demande, sans liste implicite. La permission
  de guidance reste nécessaire ; IDs inconnus, flottants, booléens et débordements
  sont refusés. Les contrôles permettent de sélectionner et réordonner les modes.
  La liste est capturée avant tout callback et conservée pendant le freinage.
  Après le dernier oracle, une révocation ou un changement d'ordre empêche tous
  les swaps de la cohorte.
- Cette préparation compose le [SDK natif](movement_preparation.md), avec le pas
  réel de simulation. Le quota utilisateur
  `avoidanceIntents.settings.maximumForecastSteps` couvre le freinage prévisualisé
  puis **tous les essais et tous les membres** ; aucun crédit ou délai n'est remis
  à zéro. Chaque contrôleur exporté est initial et admis sous le même ledger,
  ancien/nouveau simultanés compris. Un refus ne publie aucun membre du groupe.
- `guidance_pair_checks` borne les tests sphériques étroits de **préparation par
  plan**, proposition et ajustement compris. Les crédits consommés restent conservés.
  Après préparation, chaque chord de support est sans recherche et inspecte au plus
  B corps, B borné par `maximum_agents`. Les compteurs restent cumulatifs comme
  diagnostics, sans faire expirer un plan sûr. Les quotas de pas/prévision et de
  paires des intentions physiques restent actifs indépendamment. Les visites larges
  et callbacks terrain ont leurs propres coûts ; ce n'est pas une borne de temps.
- `maximum_preparation_bytes` admet le staging et les plans/supports/previews retenus.
  Le plafond s'applique par propriétaire de préparation ; les payloads d'autres
  ledgers ne sont pas refacturés et leurs rétentions peuvent s'additionner pendant
  un remplacement. Les observations fixes sont partagées. Les anciens plans restent
  présents jusqu'à la publication atomique ; allocations de façade, métadonnées d'allocateur et
  terrain préexistant excluent toute interprétation comme plafond RSS.
- Le graphe, les expansions, le backend et la stratégie incrémentale restent
  choisis par l'utilisateur. Sans `arrival_placement.guidance_routing`, chaque
  acteur transmet sa requête incrémentale, y compris une capture fine incompatible
  avec ce proposant. Un objet explicite choisit indépendamment le routage de
  guidance, sans modifier les trajets sources : `{}` utilise les défauts générés
  de `NavigationIncrementalSettings`, puis les champs fournis les remplacent.
  Les champs sont `maximumNodes`, `maximumPortals`, `maximumExpansions`,
  `algorithm`, `useFineGraph` et `computeBackend`. `null` rétablit l'héritage.
  `useFineGraph=true` reste explicitement refusé pour la guidance ; aucun backend
  incompatible n'est remplacé par CPU. Un ledger explicite différent est refusé,
  jamais remplacé. Les plafonds JSON doivent être des entiers positifs représentables.
- `guidance_visibility` choisit séparément la représentation : `materialized`
  conserve le défaut du schéma partagé ; `deferred` certifie les arêtes candidates
  à la demande avec le même noyau LPA*/D*. Ce dernier mode accepte seulement CPU
  LPA* inverse/D* Lite ; batch/GPU sont refusés avant freinage, sans fallback.
  Il peut réduire les oracles géométriques tout en consommant davantage d'expansions.
  Les hypothèses prennent des octets au ledger, et `maximumPortals` admet deux
  identités dirigées par paire certifiée ; aucun plafond n'est relevé. Toutes les
  cordes publiées restent intégralement certifiées. La représentation est figée
  avant capture/freinage ; après le dernier oracle, un changement de représentation
  ou du routage capturé empêche la publication. Le choix ne résout pas à lui seul
  les dépendances entre membres mobiles.
- La scène sauvegardée utilise le schéma 7 : un ancien lecteur refuse cette
  version plutôt que d'ignorer le choix indépendant ou la liste de modes.
  Les versions 1 à 6 restent lisibles ; les choix omis gardent les défauts générés.
  La cadence des réservations introduite au schéma 4 garde sa frontière
  de migration. Les snapshots et rapports portent la même configuration que le
  document. Les panneaux d'acteur et de guidance partagent l'adaptateur de
  contrôles de graphe ; il édite la configuration empruntée sans exécuter d'algorithme.
  Le rapport conserve le diagnostic natif de préparation et le mode actif du
  contrôleur, distinct de la configuration d'acteur demandée qui reste inchangée.
- La préparation complète optionnelle peut refuser un groupe que le mode historique
  publiait sans ce certificat : les pas sont cumulés, pas attribués de nouveau à
  chaque acteur. Sur les grands cas qualifiés comme refus, le compteur d'arrivées
  reste inchangé mais certains états au repos sont perdus après refus du groupe.
  Ce contrat n'est donc pas une qualification de progression collective ;
  [mesures, comparaisons négatives et limites](../test/benchmarks/reports/studio-movement-preparation-20261020/README.md).
- Le graphe minimise la longueur géométrique et ne représente ni coûts de terrain
  pondérés ni états de direction. Une requête source cinématique, une direction
  d'arrivée imposée ou des poids de coût actifs sont refusés avant freinage ; ils
  ne sont pas silencieusement ignorés par la reprise.
- Les signaux d'annulation de l'acteur et de l'exécution commune sont conservés,
  avec l'échéance la plus proche. Les observateurs de requêtes voxel sont refusés.

Le service natif conserve les coins puis les propositions entre paires proches.
Lorsqu'une extrémité est isolée dans un de ces graphes, il propose aussi des
contacts et sorties de tangentes dans le plan XY observé. Chaque nouveau point
et corde passe le même certificat de corps/terrain ; les anciennes arêtes restent
admises et leurs contrôles ne sont pas recommencés. Cette extension finie partage
le ledger et les quotas cumulatifs de la tentative, sans option ni plafond ajouté.
Un refus `noPath` ne démontre toujours pas l'impossibilité géométrique.

Il existe une seule tentative par propriétaire préparé. Un refus n'installe aucun
préfixe et restaure les flags de freinage qu'il avait modifiés. Une révision de
scène/support ou un état observé modifié avant publication invalide le groupe.
La permission de fin de cohorte peut ensuite finaliser les régions par son
propriétaire distinct ; les deux phases de freinage sont sérialisées.

## Observation et limites

Les alertes natives et `first_failure` restent conservées. Le mode n'autorise pas
implicitement à poursuivre un rapport arrêté sur échec : utiliser l'observation
explicite `--observe-stalls`, ou reprendre la session Studio en tenant compte du
réglage « Pause au premier échec ». Une fin observée après une alerte reste
distincte d'un verdict de navigation réussi.

Le rapport `stationary_guidance` contient le résultat de la transaction et le maximum
de mémoire observé à ses points de contrôle (`peak_preparation_bytes`, nom historique).
Les buffers transitoires de graphe/fitting restent admis par le même ledger mais
leur pic complet n'est pas instrumenté. Ce champ n'est donc ni ce pic ni le RSS.
Les acteurs remplacés exposent `stationary_guided` et le chemin
natif courant ; le rendu et la timeline utilisent le preview du plan réel.
`stationary_guidance_work` distingue les checks de préparation du total cumulé et
de leur limite de préparation. Les lectures atomiques par compteur peuvent s'intercaler :
elles ne constituent pas une transaction cohérente du travail concurrent ultérieur.

Le proposant essaie les quatre coins par obstacle, puis ajoute des sorties entre
paires proches après `noPath`, sous les quotas cumulés. Les bornes des deux graphes
figurent ci-dessous ; `noPath` ne prouve pas une impossibilité géométrique. Aucun solveur CBS,
déplacement de voisin garé, garantie de complétude, correction de physique hôte
ou progression universelle n'est ajouté par cette stratégie.

## Coûts

Pour n membres, B garés et p plans préparés, la capture parcourt O(n) observations
et retient O(B) corps partagés. Chaque plan retient O(F) signaux, son support O(1)
et sa route/courbe admise. Le proposant natif conserve sa préparation dense
O((V₁²+V₂²)B), V₁≤4B+2 et V₂≤4B+3B(B−1)/2+2, plus le terrain et
la recherche ; il admet O(max(V₁+E₁,V₂+E₂)) buffers. Le second graphe suit
uniquement `noPath` du premier, libéré entre les deux. Expansions et contrôles de
paires sont cumulés ; les limites simultanées de nœuds/arcs/mémoire restent
celles de l’utilisateur. C et Java demandent au registre natif la borne de
sortie ; Studio conserve seulement les points du chemin admis.
Un chord direct parcourt O(B) corps. Le support ajoute les polls O(F) et les
tentatives CAS sous contention, sans garantie de latence lock-free.
Les commentaires de chaque optimisation précisent les hypothèses et coûts exclus.
Cette intégration ne revendique pas un gain CPU global.
