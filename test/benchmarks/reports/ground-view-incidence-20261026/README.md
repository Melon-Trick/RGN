# Certificat Ground : incidence par vue et preuve directe

Base **23d22bc5** ; STREAM-001/ARCH-001/REG-002, avec consommateurs KIN-001.
Les six refus de plans streamés du diagnostic sont corrigés : **41 arrivées sur
43 routes avec actions par OS**, contre 35 dans la référence Linux précédente ; **52 actions exécutées
et acquittées sur 54 sélectionnées**. Les deux refus du contrôleur monolithique
restent ouverts, avant l'action. Ces parcours sont cinématiques, pas des contacts
physiques Jolt. Les routes avec actions partent des endpoints résolus du provider,
avec centre de rayon nul/hauteur 2 sur un bake .6/2, et un hôte proposant 32 pas
par action puis un acquittement. Les arrivées des autres parcours concernent
aussi l'endpoint résolu selon le contrat existant ; aucune égalité avec le but
demandé n'est ajoutée. Aucun changement d'ABI, de mode, de réglage ou de budget.

## Cause et contrat partagé

L'ancien comptage soudait toutes les arêtes de mêmes coordonnées en un seul
maillage. Des snapshots sélectionnés et valides séparément peuvent pourtant
superposer leurs représentations : trois petites géométries natives déclenchent
alors une fausse incidence globale non manifold ou coorientée.

Le certificat vérifie maintenant l'incidence de chaque vue **avant** déduplication.
Il conserve ses demi-arêtes locales et prouve les liaisons entre vues par une
arête 3D exactement commune et opposée, ou un recouvrement coplanaire prouvé.
Les frontières non prouvées restent conservées, notamment entre plans différents.
Aucun point déplacé, aucune connexion déduite d'une proximité ; une vue malformée
reste refusée, même si d'autres vues contiennent les mêmes triangles.

La distinction entre géométrie identique et connectivité combinatoire est exposée
par [CGAL, réparation des maillages](https://doc.cgal.org/latest/PMP_Mesh_repair/index.html).
Notre choix est de conserver la propriété de chaque vue dans le certificat ;
il ne réalise pas une union booléenne volumique. Les préconditions de cette
opération sont [distinctes](https://doc.cgal.org/5.6.1/Polygon_mesh_processing/index.html).
Ces références motivent le modèle ; les preuves de ce code sont les régressions
ci-dessous. Aucune dépendance CGAL ajoutée.

Les cinq contrats restent portés par les propriétaires existants : intention et
configuration Engine ; proposition privée MotionPlan ; certificat Ground derrière
TrajectoryConstraint/ClassifiedTrajectoryQueries ; admission par les propriétaires
existants du plan ; autorité de mouvement Engine et propositions/acquittements
hôtes séparés. Aucune seconde orchestration ni chemin concurrent ajouté.

## Audit du corridor sélectionné

| Obligation | Propriétaire et preuve | Limite conservée |
| --- | --- | --- |
| Vues/cellules sélectionnées | MotionPlan et constructeur Ground valident ordre, bornes, domaine et géométrie avant publication ; contrats Ground/motion-route/ports | Les données baked et captures doivent satisfaire leur contrat d'immuabilité |
| Unions et coutures | 144 variantes natives : trois éventails, échelles, quarts de tour, ordre et translation ; cordes entre snapshots certifiées | Aucun raccord par epsilon, coin isolé ou vue malformée |
| Source malformée masquée | 144 négatifs restent refusés ; une sonde isolée sans le garde échoue exactement sur ces 144 négatifs | La sonde n'est jamais liée au SDK courant |
| Étages et discontinuités | Régressions existantes trous, T-junctions, plans superposés, enveloppes proches, marches et actions ; Recast édité aller/retour | Pas de fusion de plans simplement proches ni de marche déguisée en courbe |
| Corps et dégagement | Dimensions vérifiées contre chaque bake ; marge supplémentaire et distance aux frontières restent contrôlées après la preuve centrale ; corpus aux rayons 0/.25/.6/.75 | Certificat d'enveloppe de surface, pas simulation de contact/headroom hors bake |
| Qualité, temporalité, quotas | Déviation publique + bande raster capturée ; sources retenues, stamp, ordre et compteurs préservés ; triangle total avant déduplication et cap de paires inchangés | Admission revalide les sources ; pas de retry ou renouvellement implicite |

Cet audit clôt l'obligation existante de certification du **corridor Ground
sélectionné**, avec ces hypothèses et refus. Il ne clôt ni l'exécution physique,
ni les deux contrôleurs restants, ni les autres domaines ou tous les parcours.

## Cinq catégories de validation

1. Régression native : avant correctif, 144 unions et 384 intérieurs attendus
   échouent ; les négatifs restent passants. Après, **144 variantes** passent
   avec quotas exacts et refus des sources malformées, isolées ou masquées.
   La sonde sans garde confirme le rôle du contrôle, sans changer la production.
2. Consommateurs : **29 contrats par OS**, C/Java, Studio headless, Gradle check,
   nativeTest/FFM, build et verifyPublication passent sur le SDK final. La revue
   stricte des deux unités ne signale aucun diagnostic. Mise en forme Clang 22
   appliquée aux lignes modifiées ; quatre objets et archive native identiques
   avant/après formatage, sans recycler un échec comme réussite.
3. Corpus externes : six configurations Recast, avant/après édition et deux sens,
   **1 536 comparaisons par OS**, zéro perte/hors-support/erreur ; quatre extras
   de projection et 37 différences d'actions conservés. **41/43** parcours avec
   actions et **30/64** parcours étendus arrivent par OS. Les 16 refus de corps
   et 18 refus d'observation restent attendus ; zéro limite d'itérations.
4. Équivalence et mémoire : **73 728 requêtes / 221 184 champs identiques au bit
   près** avant/après la preuve anticipée, pour classifySegment, contains et
   preferredRoom, sur neuf géométries. Les résumés des parcours réels sont aussi
   inchangés après cette optimisation. Trois contrats Memcheck : **965 182
   allocations/libérations**, zéro erreur/fuite, contre 2 660 912 avant ; volume
   alloué cumulé 71 114 111 → 47 963 991 octets. Ce n'est pas un plafond RSS.
5. Performance : **21 gardes absolus** et trois clients modifiés qualifiés aux
   seuils inchangés ; 24 objets de workload identiques. Trajectoire : médiane
   totale 92,834 → 78,372 ms (**−15,6 %**) ; phase Ground par plan 2,380 → 1,701 ms
   (**−28,5 %**), sur ce benchmark de 100 trajets Volume et 20 plans Ground.
   Aucun gain CPU général déduit. Le contrôle navigation-engine initial était
   inconclusif, candidat sous le seuil ; deux cohortes fixes de huit triplets
   passent ensuite toutes deux. Les deux autres clients passent leur comparatif.

![Parcours et coût mesuré](qualification.png)

Vert : arrivées ; orange : refus de plan streamé ; rouge : refus de contrôleur.
Même population de 43 routes avec actions : avant mesuré sous Linux, après sur
les deux OS. Les panneaux de temps affichent les
médianes du benchmark qualifié, pas celles d'une simulation physique.

## Travail évité dans la requête de couverture

Le profil ciblé attribue environ un tiers des cycles propres à covers. Quand une
face prouve déjà toute la corde sur [0,1], la méthode accepte maintenant cette
même preuve immédiatement ; le BFS aurait accepté cette face comme graine.
Les vérifications de rayon et de frontière restent dans classifySegment.

Pour T triangles et P paires d'adjacence, le prétraitement garde son coût
O(T log T + C + P log P), avec C borné par le contrat. La validation par vue
ajoute un passage de facteur constant et réutilise le buffer d'arêtes O(T).
La preuve centrale trouvée à la face k coûte O(k) évaluations au lieu de toujours
O(T) ; le pire cas reste O(T+P). Le vecteur d'intervalles réserve toujours O(T)
mémoire auxiliaire ; ce cas évite les allocations et l'initialisation visited/
pending. Aucune mémoire retenue ou cache ajouté. Allocations, callbacks et
restitution mémoire gardent leurs coûts propres. Commentaire détaillé au point
d'implémentation, mesures et limites dans ce rapport.

Le premier essai temporel et la confirmation bornée mixte restent archivés.
Les vingt répétitions PMU avant optimisation donnaient des instructions quasi
identiques (+0,024 %), sans preuve d'un surcoût intrinsèque du correctif d'incidence.
Le hot spot commun a ensuite motivé la preuve directe ; les seuils n'ont pas changé.
Le benchmark utilise une seule vue Ground : ne pas extrapoler ce coût de
prétraitement aux grandes unions proches du cap.
[Profil référence](trajectory-reference.svg), [prototype avant preuve directe](trajectory-prototype.svg).

![Profil courant réservé](flamegraph.png)

[Flamegraph interactif courant](flamegraph.svg) : largeur = cycles estimés
échantillonnés ; trois replays réservés, **12 941 échantillons, zéro perdu**.
Il inclut préparation, requêtes et contrôleur ; certaines bases DWARF sont inconnues.
Ce profil courant ne prouve pas une amélioration avant/après ni une horloge globale.

## Reproduction, stockage et refus conservés

qualification.json indexe les résultats. evidence.zip conserve sources avant/après,
commandes, sorties et erreurs initiales ; raw-profiles.json localise les conteneurs
bruts compressés dans le scratch ignoré. verify.py vérifie l'archive, les résultats
et, avec --check-source/--check-references/--check-profile, les sources, 20 clients
retenus et profils locaux. Le reçu cleanup.json compte les octets logiques retirés
après vérification, sans revendiquer une contraction du VHD.

La revue automatique a refusé le lancement parallèle de Clang/Memcheck pendant
les observateurs. Ils ont ensuite été exécutés séquentiellement et passent. Le
premier Gradle Windows a refusé l'accès au verrou du cache sandbox ; la reprise
Java ciblée puis le graphe final complet passent. Ces refus ne sont pas effacés.

**remaining : 123/222 validées, 99 ouvertes.** Prochaine action : isoler les deux
refus monolithiques avant action dans leur propriétaire de contrôle, puis reprendre
continuité physique/actions et monde autoritaire. Aucun ticket global clos.
