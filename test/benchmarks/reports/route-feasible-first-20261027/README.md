# Première route complète sous le quota partagé

STREAM-001 / ARCH-001 / REG-002. Exécutions du 27 octobre 2026, finalisation
du rapport le 28. Parent : `385586e9`, extraction du propriétaire séparée du
présent correctif. Ce lot concerne uniquement la recherche multidomaine à coût
personnalisé et ses régressions directes ; aucun nouveau mode, ABI ou réglage.

## 1. Cause et contrat

Undulating links échouait sans aucun mouvement, avec une politique de coût
identité : 6 786 états, 6 784 transitions orientées, deux graines, quatre
providers de destination. Le guidage géométrique s'arrêtait à 256 expansions
sans route complète, puis les deux fronts répétaient le préfixe : 384 + 384
expansions supplémentaires, quota total de 1 024 épuisé sans solution.

Le guidage dispose maintenant du même quota cumulé jusqu'à une première route
complète ; le reliquat vérifie/améliore celle-ci par Dijkstra bidirectionnel.
Le prototype instrumenté trouve les premiers trajets aux expansions 287 et 409
dans les deux sens, avant/après édition du monde. Ce sont des candidats, jamais
des bornes inférieures géométriques pour une politique arbitraire. Le critère
d'arrêt de preuve reste la somme des minima des fronts face au coût courant.
Un incumbent au plafond n'est pas certifié optimal, conformément au contrat
public existant de `MultiDomainSettings.maximumHighLevelExpansions`.

Suppression du plafond caché `min(256, B/4)` et du membre devenu inutilisé ;
aucun crédit remboursé, quota renouvelé, retry ou défaut augmenté. Le déclencheur
structurel à deux fronts est conservé. Indices/labels/read-set appartiennent à
la tentative synchrone existante ; matérialisation, provenance, admission et
autorité ne changent pas. Complexités/allocations exclues sont commentées dans
le propriétaire ; aucune amélioration asymptotique revendiquée.

Deux alternatives restent conservées et rejetées : priorité fondée sur le coût
réel seul (même échec), et Dijkstra pur (refus dès le premier cas à 512 + 512
expansions). Le guidage existant reste utile ; aucun de ces essais n'est intégré.

## 2. Régression permanente et portée ciblée

La nouvelle fixture est rouge avec l'ancien plafond : « feasible-first chain
lost within total quota ». Elle passe après correctif : **108 chaînes dirigées**,
trois domaines, trois quotas, trois multiplicateurs (dont coût nul), ordre
d'enregistrement et translation variés. L'oracle indépendant de chaîne unique
vérifie coût et extrémités ; 108 quotas insuffisants restent refusés exactement
au plafond sans chemin, et 108 requêtes inverses restent `noPath`.

Les **576 comparaisons Floyd-Warshall** et **2 352 variantes de pruning**
existantes passent. Le calcul matriciel et sa comparaison sont séparés dans
la fixture, en conservant expressions et ordre : dette cognitive locale 47
supprimée, diagnostic initial conservé.

`tools/test/development.py`, scopes explicites `route-owner` + `route-corpus`,
deux chemins C++ déclarés : **7/7 contrats par OS**. Quatre contrats directs :
multi-domain-cost, multi-domain-pruning, multi-domain, multi-domain-publication.
Trois consommateurs Recast concernés : Dungeon, Undulating walk et links.
Après la seule extraction de fixture, seul `route-guidance` est rejoué par OS ;
le SDK Linux reste identique au bit près. Aucun test Java/Studio/GPU/CBS ajouté.

## 3. Corpus externe et limites physiques

Les trois contrats rejouent leurs requêtes, éditions et deux directions sous
leurs seuils inchangés. Links termine en **566,680 s Windows / 374,963 s Linux**,
sous sa limite originale de 600 s. Leurs sorties complètes sont archivées,
car le stdout JUnit des tests réussis est tronqué par CTest.

| Cas courant (32 départs chacun) | Arrivées | Refus physiques initiaux |
| --- | ---: | ---: |
| Dungeon | 30 | 2 |
| Undulating walk | 14 | 18 |
| Undulating links | 16 | 16 |
| Total par OS | 60 | 36 |

Les deux OS concordent ; aucun cas courant classé route non supportée. Les 36
refus initiaux restent ouverts : réussir une route ne certifie pas une pose ou
une réponse physique admissible. Ces 96 entrées courantes diffèrent du relevé
daté du 24 septembre (41/96, 20 refus initiaux, 35 transitions non supportées).
**Aucun 41→60 sur entrées identiques n'est revendiqué**, ni clôture de sa case.

## 4. Revue, mémoire et coût

Revue stricte et cognitive propres sur les deux fichiers finaux. Les SDK
contiennent 429 membres avant/après par OS : seul l'objet bidirectionnel change,
aucun membre ajouté/retiré. Memcheck de la fixture étendue : 114 584 allocations
et libérations, 50 013 437 octets cumulés, zéro octet retenu et zéro erreur.
Callgrind : 146 312 801 instructions ; annotation conservée et inspectée.
Les estimations de providers et relaxations dominent ce workload ; aucun gain
CPU global déduit de ce profil, qui inclut les nouvelles chaînes.

Comparatif de la branche réellement concernée, même objet de workload pour
les deux rôles : trois anciennes fixtures, propriétaire de `8063632d` substitué
uniquement dans la référence, SDK courant dans le candidat. Huit triplets
contrôlés passent les seuils conservés (10 % + 5 ms), médianes 8,067 / 7,981 ms.
Ce n'est pas une accélération significative revendiquée ni un comparatif entre
un ancien refus et une nouvelle réussite. Aucun SDK complet dupliqué.

## 5. Preuves, stockage et suite

![Mesures ciblées : refus physiques distingués des contrats réussis](qualification.png)

`verify.py --check-source` vérifie les sources sélectionnées, les résultats et
l'intégrité de l'archive ; sans l'option, cette preuve reste datée. Les échecs,
essais rejetés, commandes, sorties complètes et profils sont conservés dans
`evidence.zip`. `storage.json` décrit le retrait du scratch après vérification.
Les builds configurés sont réutilisés, aucun writer runtime ajouté.

La faisabilité reste dépendante du graphe, des providers et du quota utilisateur.
Un guidage peut encore épuiser un budget sur d'autres graphes ; cette campagne
finie ne prouve ni dominance universelle ni optimalité au plafond. `remaining`
reste **126/222 cochés, 96 ouverts**, 11 tickets actifs. Suite : isoler le contrat
des refus physiques initiaux et rapprocher les anciennes entrées retenues,
sans transformer un refus de support en admission implicite.

Référence primaire pour le critère bidirectionnel : [Goldberg, algorithmes point
à point](https://www.microsoft.com/en-us/research/wp-content/uploads/2016/02/goldberg-sofsem07.pdf).
La qualification reste celle du code et des preuves ci-dessus.
