# Propriétaire de tentative bidirectionnelle — 27 octobre 2026

ARCH-001/STREAM-001/REG-002 ; référence `8063632d`. L'algorithme ne change pas
ici : la fonction de complexité cognitive **128** est remplacée par un propriétaire
privé de tentative et des étapes nommées, toutes sous le seuil de revue 25.
Un seul fichier de production change, sans nouveau fichier/API/mode public.
Le refus de recherche Undulating reste reproduit : ce lot ne le déclare pas corrigé.

## 1. Contrat et responsabilités

`BidirectionalAttempt` possède files, labels, indices, budget de travail cumulé
et read-set. Il emprunte le graphe épinglé, les options et vues du même appel
synchrone. Préparation des indices, initialisation des fronts, changement de
phase, relaxation dirigée et matérialisation sont distincts. Le wrapper conserve
son interface. Priorités, ordre de parcours, prédicats, expressions flottantes,
quotas et refus restent identiques. La mémoire reste sous le même allocateur ;
aucun crédit n'est remboursé quand les labels sont rouverts ou détruits.

Dans les cinq contrats, l'intent reste la requête/son graphe, la tentative produit
un candidat privé, `ProviderQueryReadSet` garde provenance/publications et
l'assembleur/caller gardent validation et remise du résultat. Il n'y a ni
publication de mouvement ni nouvelle autorité d'exécution dans ce propriétaire.
Le guidage ne constitue pas une borne inférieure admissible sous coût hôte
arbitraire ; Dijkstra conserve son rôle de vérification. Le contrat public
existant autorise un incumbent complet au quota sans certifier son optimalité.

## 2. Conservation et contrats directs

Quatre contrats par OS passent : multi-domain-cost, multi-domain-pruning,
multi-domain et multi-domain-publication. L'oracle dirigé conserve **576**
comparaisons (coûts positifs, réduits/asymétriques et nuls) ; les **2 352**
variantes de pruning restent conservées. Budgets partagés, mémoire refusée,
annulation, deadline, publications changées et directions restent couverts.
Aucune campagne physique/CBS/Java/Studio/GPU sans rapport n'est lancée.

La sonde géométrique sans mouvement donne une sortie exactement identique à
celle d'avant, coûts/statuts compris, jusqu'au refus original. Le fichier privé
restructuré puis le SDK réellement reconstruit conservent cette identité.
Sur **429 membres** de chaque SDK, seul bidirectional_route_search change ;
aucun ajout/retrait. Le commentaire de complexité final conserve aussi le SDK
Linux au bit près lors de sa recompilation.

![Validation ciblée du propriétaire](owner.png)

Légende : contrats réellement exécutés et fichier sélectionné seulement ;
« status 4 retained » est le refus conservé, pas une navigation réussie.

## 3. Revue et mémoire

La configuration Clang stricte et le contrôle cognitif passent. Le diagnostic
original 128 et les premiers refus de diff/liaison sont retenus. Memcheck rejoue
les oracles et contrats bornés : **36 716 allocations/libérations**, 16 787 813
bytes cumulés, zéro erreur/fuite et zéro octet vivant à la sortie. Le profil
Callgrind compte 52 849 291 instructions ; son annotation est conservée/inspectée.
Cette extraction ne revendique ni réduction asymptotique ni accélération CPU.

## 4. Coût et références

Les trois contrôles historiques affectés passent le framework sous ses mêmes
seuils et huit triplets contrôlés : multi-domain, Ground streaming et Engine.
Leur rôle est la non-régression des consommateurs ; ils ne suffisent pas à
qualifier le chemin interne bidirectionnel. Un comparatif supplémentaire
exécute donc réellement les trois fixtures de coût/recherche bornée, avec le
même objet de workload pour référence/candidat et le seul ancien propriétaire
substitué dans la référence : il passe également ses huit triplets contrôlés.
Aucune copie complète de SDK n'est créée.

## 5. Limites et suite

`remaining` reste **126/222 cochés, 96 ouverts**, 11 tickets globaux ouverts.
Le prochain correctif doit supprimer la coupure cachée à 256/un quart de quota
avant le premier incumbent, dans le même quota total. Le prototype géométrique
trouve ses premiers trajets aux pas 287 et 409 ; il reste séparé de ce commit.
La priorité fondée sur le seul coût réel a été rejetée : elle ne répare pas le refus.

Correction de vocabulaire : le champ `Path.expandedNodes` du Ground matérialisé
compte ici des polygones de corridor (`ground_corridor_materialization.cpp`),
pas les expansions du graphe. Les vrais compteurs sont instrumentés au niveau
de la recherche et exposés par `MultiDomainPathResult.highLevelExpansions`.
Le rapport précédent est clarifié, ses sorties brutes ne sont pas réécrites.

Sources primaires consultées : [Goldberg, algorithmes point à point](https://www.microsoft.com/en-us/research/wp-content/uploads/2016/02/goldberg-sofsem07.pdf),
pour la distinction borne admissible/critère d'arrêt bidirectionnel. La
qualification ci-dessus reste celle du code et des preuves conservés ici.

`verify.py --check-source` vérifie les sources sélectionnées ; sans l'option,
la preuve reste datée. Référence compacte et fixture fonctionnelle en attente
restent dans le scratch propriétaire, sous son plafond explicite de 40 Mo.
