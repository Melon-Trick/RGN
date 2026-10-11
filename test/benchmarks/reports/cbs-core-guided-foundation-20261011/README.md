# CBS : fondation de recherche guidée par contradictions

**11 octobre 2026 · PLAN-001 / ARCH-001 · base `0caa41c3`.**
Diagnostic C++ maison, GCC13 Release et Clang22 ASan/UBSan. Aucun moteur externe
intégré, aucun nouveau mode public, aucune substitution dans la bibliothèque native.
Le moteur livré reste celui de `454c3d2b` : dix grands bornés/216 arrivées conservés,
huit grands exacts encore ouverts. Les retraits précédents ont réduit le sous-arbre
CBS de175 à166 headers de production : une façade supprimée, huit services
hors composition déplacés vers les références de test.

## Résultat et décision

Le nouveau moteur apprend des sous-ensembles de budgets incompatibles, puis réutilise
leurs explications. Sur deux/trois/quatre paires indépendantes, les appels au solveur
passent de4/8/16 à3/4/5, avec les mêmes optima2/3/4. La régression échoue sur la
référence sans cette réutilisation (sortie2) et passe sur le noyau retenu.
Les états admis restent7/15/31 : supprimer des appels répétés ne supprime pas
l'explosion de la frontière de recherche.

Les huit modèles finis à24 acteurs refusent encore au million. À100 millions,
ils refusent tous à4096 admissions de nœuds, après6,82–30,47 millions d'unités et
1,63–2,03 Mo de pic PMR. Une borne additive par contradictions disjointes réduit
le petit cas à5/7/9 états, mais régresse sur les grands modèles : six refusent
à100 millions et les deux autres à4096 nœuds après82,60/85,21 millions.
**Cette borne est écartée du noyau retenu.** Ses sources et échecs restent une
entrée de comparaison, pas une stratégie activée.

Ces modèles contiennent des certificats déjà appris. Ils ne rejouent ni la
géométrie ni les arrivées Studio ; ils ne certifient pas les interactions avec
un hôte ou un agent inconnu. Les unités privées, les pics PMR et les durées
non contrôlées ne constituent pas une qualification des quotas publics, du RSS
ou du gain CPU. Aucun seuil existant n'est relâché.

## Cinq catégories retenues

1. **Hypothèses et raisons.**12000 modèles booléens, dont5273 conditionnels,
   96000 requêtes avec plusieurs hypothèses ;56010 contradictions, dont20915
   sous-ensembles vides prouvant une impossibilité du modèle de base. Chaque
   sous-ensemble appartient aux entrées et est vérifié par énumération indépendante.
   Les96000 replays sans hypothèses vérifient leur caractère temporaire.
2. **Coûts individuels.**1200 catalogues de2–4 acteurs, deux routes et dates0–2,
   unités multipliées par1 ou1000000000 ;14400 budgets,7298 contradictions et
   7102 solutions. Options, plafonds, contraintes et coûts sont contrôlés par
   un oracle indépendant ;14400 replays vérifient l'absence de fuite de gardes.
3. **Recherche et réutilisation.**1200 contrôles d'optimalité/infeasibilité et
   4800 seuils globaux face à l'énumération ; trois régressions avant/après sur
   les paires indépendantes. Les anciennes références passent aussi :30000
   contrôles d'optimalité,90000 seuils froids,720 étapes de fusion et2160 seuils.
4. **Ressources et architecture.**320 préfixes locaux et320 préfixes parent pour
   les hypothèses, puis320/320 pour la recherche ;32 caps de nœuds et dix caps
   mémoire. Six refus de nœuds et huit refus mémoire dans cette dernière suite,
   aucun assimilé à UNSAT ; propriétaires libérés après interruptions.
   Les limites numériques, cycle de vie et anciens caps passent. GCC strict,
   Clang22 ASan/UBSan et complexité cognitive Release à25 passent le noyau final.
5. **Grands modèles et essai refusé.**Huit catalogues aller/retour avec corps
   mixtes, ordre et repère variés, sous1M puis100M ; résultats négatifs conservés
   pour la référence, la réutilisation et la borne écartée. Les optima externes
   restent les comparateurs du [rapport précédent](../cbs-global-oracles-20261011/README.md).

## Contrats et limite architecturale

La recherche dépend seulement de `CoreBudgetCatalog` : budgets minimaux, prochain
coût atteignable et résolution sous budgets. Elle n'inclut aucune implémentation
de catalogue. La composition fournit le catalogue, l'admission et le stockage.
`AssumptionCoreSolver` expose des hypothèses temporaires et une vue empruntée du
sous-ensemble contradictoire ; le catalogue copie ce résultat avant la requête
suivante. Un refus de ressources lève une interruption, jamais une preuve UNSAT.
Les explications sont valides pour le catalogue immuable et les exclusions
croissantes. L'ordre de recherche est exact sur ce catalogue fini, pas sur toutes
les routes possibles d'un monde.

Les coûts admis sont non négatifs, sur une grille entière positive, avec somme
des coûts maximaux au plus2^53−1. Les coûts natifs arbitraires et leur conversion
exacte restent à qualifier. Les responsabilités physiques restent dans leur
composition existante ; aucun algorithme n'est copié dans Java.

**Prochaine action : remplacer l'énumération des boîtes par une relaxation de coût
compacte exploitant ensemble les contradictions apprises.** Mesurer les huit
modèles sous les caps initiaux avant toute composition physique, puis préserver
les dix bornés et qualifier contrats, quotas et parité C++/C/Java/Studio.
Les mécanismes de production vivants seront retirés avec leur remplacement
démontré. PLAN-001 et ARCH-001 restent ouverts.

## Reproduction et conservation

- [summary.json](summary.json) : états, métriques et empreintes des sources.
- `evidence.zip` : logs, receipts, commandes et modèles normalisés autonomes.
- `producers.zip` : sources retenues et deux références isolées ; aucun binaire
  externe ni nouveau fichier de production. Extraire `retained/` dans
  `build/cbs-core-guided-20261011` d'un checkout à la base indiquée. Le script
  `build.py` compile chaque fixture, `final_verify.py` les exécute ; sous WSL,
  `verify_core.py` exécute les sanitizers et `review_core.py` la complexité.
  Rejouer les `model.txt` de l'archive avec `main.exe 1000000` ou `100000000`.
  Le régénérateur des modèles demande les entrées du rapport global ; les
  modèles retenus permettent de s'en passer pour les replays autonomes.
- `manifest.json` : SHA-256 des archives et de chaque entrée ; CRC et empreintes
  vérifiés par `retain_foundation.py`. L'exécution reste privée, hors CI publique.

La stratégie est informée par [LazyCBS](https://ojs.aaai.org/index.php/ICAPS/article/view/3471)
et [EECBS](https://ojs.aaai.org/index.php/AAAI/article/view/17466). Ce prototype
ne prétend reproduire leurs algorithmes ou leurs garanties hors du modèle décrit.
