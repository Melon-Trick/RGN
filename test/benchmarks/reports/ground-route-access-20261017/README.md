# Ground : distinguer recherche spatiale et admission collective

17 octobre 2026, base `c1e2bfb7`. Diagnostic natif privé, **aucun algorithme
intégré** et aucune arrivée supplémentaire revendiquée. Le cas de départ reste
en échec, avec58 fins observées sur64 et six acteurs non terminés au mode9.
[Événements, alertes et autres familles](../ground-crowd-access-20261017/README.md).

## Résultat

Le rejeu natif des3600pas retrouve exactement les64 positions du rapport source.
Il vérifie aussi les vitesses **et** accélérations natives nulles des64 acteurs,
la même affectation des buts et les corps sphériques. Les requêtes suivantes
ne changent aucun contrôleur ni état d'exécution.

| Méthode sondée depuis les six positions bloquées | Résultat spatial |
| --- | --- |
| Routage Ground ordinaire | 6 routes terrain, toutes traversent des corps figés |
| Même requête, pression souple d'occupation existante | 6 mêmes polylignes |
| Filtre corporel des seuls agents garés | 6 refus `noPath` |
| Filtre corporel de tous les autres agents | 6 refus `noPath` |
| Graphe privé de visibilité, tous les autres corps figés | 3 candidats géométriques sur6 |
| Même sonde, seuls les58 corps garés sont des obstacles | 6 candidats géométriques sur6 |

La dernière ligne ignore les collisions avec les cinq autres acteurs encore
actifs. Elle demande donc une admission collective ; elle n'est pas un plan
simultané sûr. L'absence de candidat dans la sonde finie ne prouve pas une
impossibilité géométrique. Les marges positives de certains candidats sont de
l'ordre du nanomètre : ce ne sont pas des trajectoires physiques exécutables
ni une garantie de robustesse numérique d'un contrôleur.

Les sources expliquent le refus : les six requêtes ordinaires sélectionnent
un seul polygone. `ground_query_path.cpp` retourne ce corridor directement
quand les références de départ et d'arrivée sont identiques ; la validation
de `QueryPolicyInvocation` rejette ensuite un segment reconstruit interdit.
Elle n'invente pas un détour au sein du même polygone. Un coût souple peut
changer le choix entre corridors disponibles, sans ajouter des états spatiaux
autour des corps dans ce polygone. C'est une limite de cette représentation,
pas une preuve d'épuisement du CBS ou d'infaisabilité physique de la scène.

Attention au compteur historique : `Path::expandedNodes` Ground est rempli
avec le nombre de polygones du corridor dans `ground_corridor_materialization.cpp`.
La valeur1 confirme ici un corridor d'un polygone ; elle ne mesure pas les
expansions effectives de la recherche. Ne pas l'utiliser pour attribuer un coût
CPU ; sa sémantique reste à revoir sous REG-002/ARCH-001.

## Portée de la sonde

Le graphe privé propose les quatre coins du carré circonscrit à chaque disque
de Minkowski, plus départ et but. Les coordonnées sont arrondies vers
l'extérieur avec `nextafter`, sans marge comportementale cachée. Chaque arête
acceptée consulte le support terrain retenu du plan natif et teste les corps
de l'ensemble sélectionné. Dijkstra choisit un chemin parmi ces seuls sommets.
Les buts, rayons, budgets, terrain et réglages utilisateur ne sont pas changés.

Pour Ncorps et V≤4N+2sommets : préparation O(N²), recherche dense O(V²),
tests corporels au pire O(V²N), plus le coût des appels à l'oracle terrain ;
espace auxiliaire O(V+N), sans matrice d'adjacence. Ces coûts et hypothèses sont
commentés près du prototype. Son stockage n'est pas intégré au ledger de
production et son nombre de tests corporels n'utilise pas encore un contrat
de travail partagé : **ce prototype ne doit pas être livré en l'état**.

## Quatre catégories vérifiées

1. **Capture native réelle** :3600pas sous observation explicite,64 poses et
   buts exactement conservés,64 vitesses/accélérations nulles, capsules de hauteur
   égale au diamètre. Les alertes source restent dans le rapport initial.
2. **Contrats de requête** :24requêtes ordinaires/coût/filtre,12recherches
   spatiales privées. Les filtres refusent sans chemin partiel ; leur message
   identifie le segment reconstruit. Les candidats respectent la limite publique
   d'expansions choisie dans la scène et conservent leurs extrémités exactes.
3. **Oracle indépendant** : distances segment-sphère recalculées en Python
   double précision pour les21polylignes retournées ;12polylignes ordinaires
   détectées en collision, neuf candidats sans pénétration contre leur ensemble
   d'obstacles. Trois contrôles de traversée sont négatifs. Rotation90° et
   translation ne changent pas les verdicts de cet oracle ; **le solveur natif
   n'a pas été rejoué sur ces transformations**.
4. **Preuves et frontières** : image native inspectée, échelles identiques ;
   sources/commandes/identités conservées. SDK Linux `5db7aa25…` et rapporteur
   `f683c24f…` restent bit-identiques au lot livré. Aucun défaut, ABI, mode ou
   source native propriétaire modifié ; aucune campagne globale, performance,
   FFM, corpus Recast ou physique hôte nouvelle revendiquée.

![Routes candidates dans les deux groupes](routes.png)

Bleu : polylignes candidates contre les seuls corps garés ; gris : corps garés ;
orange : acteurs non terminés ; croix : buts conservés. Les trois routes du
groupe de gauche restent à coordonner entre elles. La figure ne représente
ni une exécution ni six arrivées obtenues.

## Décision et suite

La prochaine unité vise un **contrat natif de candidats spatiaux dans le
corridor capturé**, distinct de l'admission physique collective. Il doit
recevoir observations corporelles, support retenu et réglages existants,
partager budgets/mémoire/annulation et conserver les stamps. L'orchestration
sélectionnera les candidats ; le certificat physique existant gardera le dernier
mot. Aucun algorithme à placer dans Studio/Java, aucune reprise automatique d'un
prototype non admis. Les nouveaux choix publics éventuels devront garder la
parité C++/C/Java/Studio et les stratégies sous contrats séparés.

Valider ensuite les courbes et les moteurs sur ces chemins, la coordination
des acteurs actifs, les autres familles/poses/ordres, les anciens corpus et
benchmarks, avec profils CPU lors d'une véritable intégration. Les neuf anciens
blocages et les grandes réservations restent ouverts ; CBS borné livré conserve
son périmètre accepté, sans réouvrir l'exigence des huit grands optimums exacts.

[Qualification](qualification.json), [index SHA256](evidence-index.json),
[sources privées, entrées, sorties et commandes](evidence.tar.xz).
Exécutable diagnostique gelé localement ; aucun helper inutilisé ajouté à la
production. Les reports Linux vivants sont écrits sous `/tmp`, puis copiés
après achèvement. Le générateur Python ne fait que relire les résultats natifs
et produire les contrôles/figures.
Archive :14 fichiers vérifiés individuellement,919 000octets, SHA256
`070c3a2729201873c6aeb954fcda6bbf2be8002652ae9eeeb1e1885b51df5b84`.
