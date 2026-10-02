# Studio : catalogues physiques et autres cartes

Qualification du **3 octobre 2026**, Linux x86_64 sous WSL Ubuntu,
Clang 22 Release/libstdc++ 13, JDK 25. GUI et headless partagent le runner testé ;
aucune interaction graphique ni autre plateforme n'est qualifiée par ce lot.
Build Ground/avoidance/GUI/Jolt activés, Vulkan/laboratoire désactivés,
benchmarks et visuels activés, profiling désactivé.

## Défaut et contrat corrigés

Studio perdait le témoin de conflit retourné par le catalogue natif. L'admission
commune arrêtait alors la formation au lieu d'essayer ses autres affectations
configurées. Le consommateur conserve maintenant ce résultat sur `noPath`.
Les refus de capacité, d'annulation et d'entrée invalide restent distincts.
Les réservations initiales sont réinitialisées à chaque tentative par le service
existant ; aucune recherche, stratégie ou règle de scène n'est ajoutée au runner.
Contrats, identités C/Java, quotas CBS et résolution du monde restent inchangés.

Le nouveau contrat C++ de cible occupée est **rouge avant**, vert après :
Ground/Volume × aller/retour, catalogue actif, un seul matching refusé puis
huit alternatives autorisées ; l'acteur immobile garde sa position. Les cas
historiques sans catalogue sont conservés.

Les huit scènes Ground finales sont identiques octet par octet avant/après
([comparaison et empreintes](scene-comparison.json)). La référence `cfde61e1`
réussit **6/8** : `warehouse-chicanes` aller refuse ses trois participants sous
LPA* et D* Lite. Le candidat réussit **8/8**, trois arrivées dans chaque scène.
Il s'agit d'un conflit de catalogue, pas d'une augmentation du budget.

## Cartes et configuration

Les terrains, objets, bornes, paramètres Ground et résolutions des quatre cartes
Studio existantes sont conservés. Trois sphères partent en file ; le retour
inverse aussi l'ordre d'entrée. Trafic, réservations CBS et catalogue physique
sont actifs. La fixture autorise explicitement six affectations (3!), avec
espacement Ground 0,9 m et Volume 1,5 m. Ce nouveau choix de fixture ne modifie
aucun défaut public et reste identique dans les deux exécutables comparés.

| Cartes | Mode exercé | Scènes | Résultat |
| --- | --- | --- | --- |
| `warehouse-chicanes`, `canyon-ledge` | Graphe fin, LPA*/D* Lite et champs, aller/retour | 8 | 24/24 arrivées |
| `flight-offset-rings`, `flight-shaft` | Requête Volume ordinaire explicitement sélectionnée, aller/retour | 4 | 12/12 arrivées |
| Les deux cartes Volume | Graphe fin, LPA*/D* Lite, aller/retour, plafond 65 536 nœuds | 8 | Refus `budgetExceeded` attendu avant mouvement |

Les **12 scènes réussies / 36 arrivées** passent les audits natifs et l'audit
indépendant de séparation continue des sphères entre pas. Chaque agent termine
à moins de 0,25 m de sa place affectée. Les contrôles vérifient aussi les
paramètres de trafic, champs et rapports. Le code de sortie 3 des replays
réussis conserve `physics=not_simulated` : ce n'est pas une qualification des
contacts d'un moteur hôte.

Les huit refus Volume sont des contrats de capacité, **pas des arrivées** :
zéro pas, zéro affectation ou route publiée, trois participants présents,
statut 4 et `route_budget_exceeded`. Leur quota et la résolution restent
inchangés. Aucun fallback automatique vers les requêtes ordinaires n'est ajouté.
Le rejeu fin direct `coordination_maps.py` conserve ces refus comme échecs de
navigation ; le test de capacité les vérifie séparément.

## Validation retenue

| Campagne | Résultat | Portée |
| --- | --- | --- |
| Contrats ciblés Studio | 5/5 CTest | Formations avec quatre nouveaux cas catalogue, 12 scènes, cinq contrats de composition, oracle de foule |
| Anciens consommateurs coordonnés | 5/5 CTest | Variantes coordination, slots/murs, occupation, catalogues à 12 et oracle |
| Studio élargi | 10/10 CTest | Catalogue de 24 cartes : 24/24 ; huit corpus/rapports Recast, mondes édités et deux sens ; huit refus de capacité |
| Coordination C++/C/Java | 35/35 CTest + Gradle réussi | FFM `nativeTest`, Spotless, Javadoc et publication Maven locale |
| Benchmarks séparés | 21/21 CTest | Workloads et seuils existants, un worker, hors autres compilations/campagnes |

Les 375 contrats du précédent lot de projection ne sont pas annoncés comme
une nouvelle campagne globale. Les 21 benchmarks ne constituent pas une mesure
contrôlée référence/candidat. Le refus historique de référence 369/373 et le
streaming à 363,485 ms > 320 restent sous REG-002, avec leurs preuves antérieures.
CBS Volume à 24 agents, les neuf blocages locaux Ground, la fluidité à 28 agents,
les corps non sphériques/contacts et les autres plateformes restent ouverts.

## Preuves et rejeu

[Archive des preuves](evidence.zip), [manifest SHA-256](manifest.json),
[sources testées](source-inputs.json). Les 246 fichiers de l'archive comprennent
les reçus CTest/Gradle, les scènes et rapports, le catalogue 24, les quatre cas
occupés avant/après, les replays Recast de formation, les images natives brutes
et leurs producteurs. Le manifeste permet de contrôler chaque entrée.

La copie Linux configurée a un HEAD ancien `8e9ead91` avec les modifications
de travail : **son HEAD seul n'identifie pas le candidat**. Les huit fichiers
de production, tests et configuration modifiés sont comparés après normalisation
LF avec le checkout principal et inclus avec leurs empreintes. L'exécutable
avant correspond à `cfde61e160f5c1ef748814b385b0fea717254bb5` ; le reçu visuel
conserve les empreintes des deux exécutables et la scène identique.

Sur un build configuré avec Studio et Ground :

```sh
python tools/test/development.py --scope coordination-maps --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope coordination-variants --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope coordination --build build/Linux/clang-dev --configuration Release --jobs 2 --publication
```

Le scope `coordination-maps` contient les six tests ciblés : les cinq premiers
sont retenus ensemble et la capacité dans la campagne élargie. Les producteurs
archivés conservent les politiques supplémentaires des campagnes et leurs
commandes exactes ; leurs chemins `/tmp` désignent les sorties de cette exécution.

![Même scène warehouse : avant 0/3, après 3/3](warehouse.png)

Image inspectée, mêmes axes et géométrie. Gris : terrain ; vert : corridor ;
bleu : route ; orange : mouvement. Cadres : corps/occupation ; rouge : refus.
Le panneau corrigé atteint les trois places en **24,92 s simulées** ; cette
durée de trajet ne mesure pas le coût CPU ni un gain de performance.
