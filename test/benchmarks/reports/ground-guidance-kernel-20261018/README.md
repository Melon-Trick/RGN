# Guidage Ground stationnaire partagé — 18 octobre 2026

Le noyau natif propose des polylignes autour d’occupations explicitement immobiles.
Il remplace le graphe/recherche inline du laboratoire par la géométrie partagée,
le graphe retenu et les trois stratégies CPU existantes. **Ce lot ne livre pas
encore la reprise de guidage dans Studio/Engine/C/Java.** PLAN-001 reste partiel.
Les verdicts originaux des trois scènes à 64 restent `failed` ; les continuations
sont des compositions privées supplémentaires et leurs plafonds sont explicites.

## Contrat et architecture

- Port privé `motion/control/guidance/stationary_ground.h` : observations empruntées
  immuables, rayon conservateur autour du centre physique, vitesse/accélération
  nulles, terrain injecté, contrôles et quotas explicites. Aucun agent externe
  n’obtient d’autorité de commande. Aucune configuration/défaut/ABI public ajouté.
- Quatre coins circonscrits par occupation alimentent un graphe fini. Les points
  restent sur le plan XY observé du mobile ; les deux extrémités gardent leurs
  coordonnées 3D exactes. La contrainte balayée complète décide du support.
  `noPath` n’établit pas une impossibilité géométrique : ni complétude ni optimalité
  universelles ne sont revendiquées.
- Certificat scalaire de bornes partagé avec `intent_forecast_collision.cpp`, mêmes
  soustractions et ordre pour le consommateur historique ; `LinearSeparation`
  et les deux réserves numériques natives restent obligatoires.
- Reconstruction du routeur unique par adaptateur : facade publique et scratch
  d’identifiants utilisent le même moteur, ordre et contrôle. Scratch privé peut
  changer sur refus, mais son compte publié reste nul ; le port de guidage laisse
  sa sortie externe intacte sur refus.
- Ledger des réglages capturé par valeur avant callback ; buffers géométriques,
  graphe et recherche admis. Pas de garantie RSS : entrées/sorties hôtes, métadonnées
  d’allocateur et petits propriétaires vides sont exclus explicitement. Ni buffer
  ni callback retenus après l’appel. Les exceptions hôtes non typées se propagent.
- Contrôle avant chaque observation, pendant géométrie/recherche et avant publication,
  révision de terrain vérifiée après oracle et en sortie. Allocateur, tri/construction
  d’adjacence et callbacks non préemptibles. Backend incompatible refusé explicitement.

## Complexité et limites des optimisations

Pour B occupations, V≤4B+2 sommets et E arcs admis : préparation dense O(V²B)
visites larges, plus callbacks de terrain, puis coûts propres du graphe/tri/routeur ;
buffers O(V+E) sous ledger. Le chemin direct certifié évite le graphe : O(B) visites,
O(1) espace local. Le filtre par axe coûte O(1) par paire, sans changer le parcours
O(B) ni le quota étroit. Libérer l’entrée d’arcs avant recherche retire sa rétention
concurrente ; le coût O(E) de destruction/allocateur reste distinct du swap.
Reconstruction dans le scratch hôte : O(P) écritures/O(1) espace local pour P nœuds,
au lieu des deux vecteurs de sortie dynamiques ; recherche et admission du scratch
restent séparées. Les commentaires propriétaires détaillent ces invariants.
Aucun gain CPU global n’est revendiqué.

## Cinq catégories de validation

1. Géométrie/transformations : 216 variantes = trois modes CPU × trois échelles ×
   quatre rotations × deux sens/ordres × trois hauteurs d’extrémité. Oracle indépendant
   long double pour chaque segment ; extrémités exactes, réserves natives et ledger
   final nul. Hauteurs plate, un ULP réel et dénivelé explicite.
2. Refus/exécution/ownership : quotas de corps/paires/nœuds/sortie/mémoire, annulation,
   échéance, staleness, réglages originaux mutés dans le callback, état réutilisable,
   occupation mobile/NaN/non-représentabilité et backend incompatible ; sortie intacte.
   Port de reconstruction comparé à la facade, puis exécuté sans allocation disponible.
3. Consommateurs : scope `ground-guidance`, **32/32 CTests Windows**, suite Java FFM
   et publication locale ; corpus Recast Dungeon/Undulating édités dans les deux sens.
   Compilateurs, sanitaires partiels et lint ciblé consignés dans l’archive.
4. Composition physique privée : trois captures à 64, aucune barrière ajoutée,
   voisins garés immobiles ; freinage, fitting puis certification physique natifs.
   Les audits indépendants contrôlent séparations/dynamique/arrivées dans leur périmètre.
5. Non-régression/mesures : anciens benchmarks, identités binaires, refus absolus et
   profil CPU conservés ; détails chiffrés dans les reçus. Pas de qualification GPU
   matériel, de physique hôte externe ni de progression générale.

## Défaut trouvé et résultats négatifs conservés

Une précondition expérimentale imposait une égalité exacte de hauteur entre
extrémités. La capture tournée diffère seulement par arrondi de l’intégrateur et
échouait avant géométrie. Cette précondition a été supprimée ; aucune tolérance
ajoutée et aucune coordonnée aplatie. La régression généralisée couvre l’ULP et un
vrai dénivelé ; la contrainte de terrain garde le dernier mot. Les premiers refus,
compilations diagnostiques et l’essai Windows à nom de cible invalide sont retenus.

Le bundle Studio gelé contient un objet d’owner différent de sa source actuelle :
`rested_retarget.cpp` est recompilé explicitement et substitué, les 86 autres sources
sont contrôlées par empreinte. La link map interdit le chargement de l’ancien objet.
Aucune qualification de l’ancien objet comme source courante n’est revendiquée.

## Suite nécessaire

Introduire l’ownership indépendant du support (sans alias retenant le plan source),
puis composer préparation, permissions, read-set, freinage et commit collectif dans
les propriétaires réels. Ajouter la parité C++/C/Java/Studio sous configuration
publique et rejouer la matrice historique, les deux capsules lentes et les topologies
encore refusées. Ne pas cocher ces obligations sur les seuls succès privés.

## Références

Le principe de roadmap de visibilité s’appuie sur [LaValle, Planning Algorithms](https://lavalle.pl/planning/node245.html).
La proposition finie autour de sphères n’hérite pas du théorème de complétude d’un
graphe polygonal exact ; aucune implémentation externe n’est intégrée.

## Résultats retenus et attribution

| Capture | Arrivées observées au repos | Pas supplémentaires | Budget explicite |
| --- | --- | --- | --- |
| original | 64/64 au total | 4 | 3 Mio / 3600 pas |
| reverse | 64/64 au total | 2 | 3 Mio / 3600 pas |
| quarter-turn | 64/64 au total | 2489 | 3 Mio / 3600 pas |

Les 132392 records comparés (20 paires de CSV) sont identiques à la qualification
incrémentale précédente hors seule colonne `milliseconds`. Tous les faits JSON des
trois compositions sont identiques à l’essai natif préliminaire. GCC/Clang :
25 reçus chacun ; ASan/UBSan :10 reçus, instrumentation partielle (les trois unités
modifiées et les deux nouveaux contrats, SDK historique restant non instrumenté).
Cinq unités strictes passent ; proposant nouveau cognitive15, reconstruction12,
fixture≤15 ; solve21/certification22 hérités restent visibles. Six contrats Python
du runner passent. Aucun fichier source modifié ne dépasse600 lignes.

Les21 qualifications relatives et21 contrats absolus passent dans cette campagne :
huit exécutables modifiés remesurés, treize identiques réutilisent leur preuve datée.
Streaming : métrique de requêtes222,227ms sous320 pour ce run de contrat ; les
refus antérieurs336,661ms et suivants restent dans leurs rapports. Le comparatif
mesure le processus complet : référence486,432ms,candidat480,497ms,contrôle482,264ms.
Ces mesures n’établissent ni gain CPU robuste ni résolution générale de la variabilité.

La flamme exploitable contient7066 échantillons (période pondérée14,160s CPU),
aucune perte signalée et0% de marqueur [unknown] dans les piles pliées ; ce compteur exclut les fonctions non résolues dont la bibliothèque est connue. Parts inclusives chevauchantes :
`proposeStationaryGroundRoute`2,04%,routeur0,028%,`forecastIntentActor`26,95%,
`improveStops`35,75%,`LocalAvoidanceSystem`87,05%. Les absences peuvent provenir
d’inlining ; ne pas les lire comme un coût nul. La préparation spatiale ne domine
pas ce profil complet ; la reprise physique représente l’essentiel du travail observé.
Aucun pourcentage de coût spécifique n’est déduit du mot `json` dans les signatures.

Capture4096pages refusée par mlock ; capture512pages sans perte réutilisée après
correction d’un chemin de comparaison périmé dans le post-traitement. Pas de
nouvelle exécution nécessaire : comparaison avec le résultat courant strictement
identique. Données brutes gelées sous le chemin/SHA de `profile.json`.

![Trois continuations natives auditées, échelles identiques](continuations.png)

Légende : trait bleu=trajectoire native,croix orange=départ supplémentaire,
vert=fin au repos certifiée dans l’audit privé. Coordonnées recentrées par scène,
échelle identique. Le délai original60s et son verdict failed restent conservés.
[Flamme actuelle](flamegraph.svg). [Identité du SDK](native-sdk-identity.json),
[exécutable](native-identity.json), [audits](native-summary.json).

## Reproduction et preuves

Boucle Windows : `python tools/test/development.py --scope ground-guidance --build
build/Windows/editor --configuration Release --publication`. JDK25/MinGW et caches
existants explicités dans `windows_shared_r2.ps1`. Ne pas compiler une seconde fois
Java après Gradle `nativeTest`.

Archive : scripts de qualification GCC/Clang/sanitaires, reçus exacts, sources
qualifiées, configurations/captures/audits, corpus, preuves rouges/vertes, benchmarks,
identités et piles pliées. Les reçus Linux réemploient les commandes Ninja du cache
comme modèles et un SDK vérifié par SHA ; le snapshot de commandes n’est pas une
référence Git ni une nouvelle branche. Recompiler uniquement les unités listées,
remplacer leurs membres canoniques d’archive, puis relier les fixtures. Les autres
sources/objets Studio sont protégés par empreinte et le consommateur courant substitué.
Les rapports WSL sont écrits sous /tmp puis copiés complets. Les binaires/SDK et les
données perf restent dans les chemins Linux conservés, avec leur empreinte ; ils ne
sont pas des sources du dépôt ni une garantie de qualification globale.

[Archive de validation](validation.zip) : 12,394,107 octets ; SHA-256 `f4457243c1dd751b8fabb69fa1cbbfd79ecab3938e1dd658426d717402f5cd33`.

Précision de résolution : [audit des piles brutes](../support-consumers-20261018/README.md). Les métriques archivées restent inchangées ; le compteur historique plié ne qualifie pas la résolution de tous les symboles.
