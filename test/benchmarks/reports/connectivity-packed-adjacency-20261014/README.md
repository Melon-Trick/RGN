# Adjacences sortantes compactes — 14 octobre 2026

PLAN-001 / ARCH-001. Référence **8de61304**, GCC13 Release x86_64 WSL et Windows.
Le stockage sortant de `GraphStorage` réutilise le contrat `IndexedAdjacency`
déjà livré pour les entrées LPA*/D*. Les vecteurs par nœud et leur ancien alias
sont retirés ; un seul buffer offsets/indices utilise le ledger partagé.
La projection d’endpoint consulte l’index immutable validé avant publication.
Les lecteurs restent constants et empruntés, les graphes indépendants partagent
leur snapshot, et toute admission/validation échouée conserve la publication précédente.
Aucun réglage, mode public, ABI ou algorithme Java n’est ajouté.

| Catégorie | Vérification retenue | Résultat |
| --- | --- | --- |
| Contrats et ownership | 45 variantes : zéro/isolés, tailles, échelles, trois ordres et doublons ; oracles de rangées/poids aller-retour, lecteurs après clear, rollback/refus de self portal et libération ; graphe clairsemé sous plafond ; GCC/Clang UBSan | Candidat vert, référence rouge au plafond clairsemé ; 522 observations incrémentales identiques par exécution, deux compilateurs |
| Ressources et profils | Trois cartes originales, PMU matériel, Heaptrack, deux piles CPU DWARF64K/199 Hz et huit triplets contrôlés après échauffement | Allocations **3,049,893→766,987 (−74.85%)** ; mémoire de routage −562 768 à −1 688 304 octets, autres champs hors temps identiques |
| Consommateurs | 191 contrats Windows, dont 102 Studio/24 scènes ; publication, multi-domaine, MAPF, C++/C/Java FFM, Javadoc/Gradle et publication locale ; Recast édité aller/retour | Passent dans ce périmètre ; 407 enregistrés, pas de qualification native-all |
| Historique | 21 contrats absolus et 21 comparaisons avec contrôles de référence, workloads/baselines/seuils inchangés | Passent ; routes, résultats et ressources examinés par le framework |
| CBS et mouvement | Huit exacts originaux 1M/4096/64 Mio ; huit bornés à 24 agents, facteur 1,25, temps/mémoire utilisateur 1 s/64 Mio | Huit refus exacts inchangés ; **192 arrivées sûres**, oracle corporel balayé, configuration consommée et PMR validés |

Préparation contrôlée : référence **18.506 s**,
candidat **19.306 s**, même référence de contrôle
**19.853 s**.
Le seuil de non-régression historique passe ; **aucun gain CPU global robuste
revendiqué**. Les compteurs matériels et les durées Heaptrack/perf sont diagnostiques,
pas des contrôles temporels. Le pic Heaptrack complet passe de **119,96 à 117,71 Mo**
(valeurs affichées arrondies) ; il ne désigne ni le plafond CBS ni le RSS du produit.
Les 4,10 Ko rapportés à la sortie par Heaptrack sont identiques sur les deux
captures ; les gardes ledger vérifient séparément la libération des publications.

![Allocations](allocations.png)
![Chronométrage contrôlé](timing.png)

Orange : référence ; bleu : sorties compactes ; violet : référence de contrôle.
Axes à zéro, trait pointillé : seuil de non-régression inchangé.

![CPU référence](reference-flamegraph.png)
![CPU candidat](candidate-flamegraph.png)

Largeur : poids CPU ; hauteur : profondeur ; couleurs : symboles. Les parts
inclusives se recouvrent. Parents et feuilles inconnus : **0 %** dans les deux
captures ; affichage abrégé à poids conservés. SVG recherchables
[référence](reference-flamegraph.svg) et [candidat](candidate-flamegraph.svg).

| Benchmark historique | Référence ms | Candidat ms | Verdict |
| --- | ---: | ---: | --- |
| clearance | 33.626 | 33.245 | passed |
| registry-pipeline | 644.444 | 653.964 | passed |
| navigation-pipeline | 458.626 | 465.746 | passed |
| kinematic-pathfinding | 1220.687 | 1286.664 | passed |
| runtime-scalability | 1590.176 | 1598.324 | passed |
| world-state | 32.284 | 31.813 | passed |
| snapshot-cow | 103.206 | 102.666 | passed |
| production-runtime | 182.721 | 186.086 | passed |
| volume-query | 46.409 | 46.774 | passed |
| surface-navigation | 37.970 | 38.090 | passed |
| navigation-engine | 37.581 | 35.692 | passed |
| ground-navigation | 224.528 | 214.547 | passed |
| ground-streaming | 496.318 | 501.899 | passed |
| ground-scenarios | 18.794 | 19.588 | passed |
| avoidance | 70.548 | 70.265 | passed |
| multi-domain | 17.861 | 17.947 | passed |
| trajectory | 84.928 | 85.360 | passed |
| trajectory-retarget | 38.680 | 39.851 | passed |
| path-following | 100.036 | 98.162 | passed |
| advanced-runtime | 72.305 | 72.389 | passed |
| link-publication | 6.841 | 6.763 | passed |

La modification de disposition privée a été propagée aux **sept unités** découvertes
par les dépendances Ninja, dont MAPF et multi-domaine. Toutes sont recompilées
avant création de l’archive candidate. Référence et candidat restent immuables,
identifiés par SHA ; compilateur/options Release conservés. UBSan instrumente
le graphe et les harnesses, les autres unités utilisent leurs archives Release
de disposition cohérente. Aucun nouveau worktree ou mapping IDE. Baseline
numérique **164** conservée ; aucun dossier/package source devenu vide.

Le premier fixture injectait un self portal interdit par le contrat public :
test corrigé pour vérifier son refus, production et warnings conservés.
Les reçus refusés restent dans les preuves. La première capture DWARF32K avait
deux piles candidat partielles (0,0549 % du poids CPU, aucune feuille inconnue) ;
elle reste conservée et les deux captures finales utilisent DWARF64K.

Les huit exacts ne sont pas des arrivées certifiées. Le GPU matériel, la GUI
interactive et la physique externe ne sont pas qualifiés. L’objectif d’optimisation
reste ouvert : prochaines pistes à attribuer, filtres/clearance/sampling et bornes
CBS, sans augmenter les plafonds ni promettre une progression universelle.

[Résumé](summary.json), [preuves complètes](evidence.zip),
[piles référence](perf-reference.zip), [piles candidat](perf-candidate.zip),
[manifeste](manifest.json). **949 entrées** relues et
vérifiées intégralement par CRC/SHA, archives séparées inférieures à 50 Mio.
