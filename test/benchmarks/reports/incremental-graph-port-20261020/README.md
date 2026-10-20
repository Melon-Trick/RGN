# Vue de graphe du noyau incrémental — 20 octobre 2026

`RouteStateKernel<Graph>` partage désormais la même réparation LPA* inverse /
D* Lite entre représentations, derrière le contrat statique `RouteGraphView`.
`RouteTopology` adapte le snapshot matérialisé existant. L’orchestrateur conserve
validation, construction, modes CPU/GPU, quotas et publication ; aucun mode,
réglage, catalogue ou ABI public ajouté. L’ancienne définition du solveur est
retirée, son alias conserve le consommateur existant.

Le port fixe identité, ordre des arêtes, coûts, heuristique, durée de vie,
absence de callbacks/allocation et discipline des mutations. Les arêtes sont de
vraies valeurs/références `Edge`, sans proxy seulement convertible. Le noyau ne
connaît plus de snapshot/provider concret. Le contrat isolé lie uniquement le
framework mémoire, sans Engine ni fournisseur de navigation.

Pour V nœuds, état mutable O(V), mêmes six buffers au ledger. Les opérations de
tas restent O(log V) ; une mise à jour coûte O(T_out(v)+log V), T_out incluant
le parcours des entrées filtrées dans une représentation calculée. Le stockage
et les traversées du graphe appartiennent à l’adaptateur. Construction, allocation,
reclamation et contrôles d’exécution ont leurs coûts propres. Aucun gain CPU ni
amélioration asymptotique revendiqué par cette extraction.

## Qualification

Les résultats, commandes, sélections exactes et limites sont dans
[qualification.json](qualification.json), avec leurs données sous empreintes
dans [evidence.zip](evidence.zip). Le [vérificateur](verify.py) contrôle ces
preuves datées ; il ne remplace pas la réexécution des contrats.

1. Identité du corps algorithmique après les seules substitutions explicites
   de type et d’accès au graphe. Aucun second algorithme de recherche livré.
2. Deux représentations : 72 graphes dirigés, huit tours de mutation chacun,
   oracle exhaustif indépendant, arêtes nulles/bloquées, égalités et focus mobile.
   Comparaison des scores, successeurs, clés, tas, positions et crédits d’expansion.
3. Interruption après un nœud complet puis reprise ; exécution sans allocation
   sous ledger plein, refus de nouvel état et libération de tous les crédits.
4. Consommateurs C++/C/Java, deux corpus Recast édités dans les deux sens et
   politiques historiques selon les sélections datées ; benchmarks protégés.
5. GCC13/Clang22, ASan/UBSan et Memcheck sur le contrat isolé. La qualification
   de l’ensemble du projet, du GPU matériel ou du desktop interactif est exclue.

Résultats finaux : 25 contrats Windows et 25 Linux, FFM/publication sur les deux
plateformes ; 21 contrats absolus par rôle, 14 binaires identiques et sept séries
comparées selon la politique historique (huit paires avec contrôles), toutes
passantes. Memcheck : 1 258 allocations/libérations, zéro erreur/fuite. Aucun gain
CPU global attribué aux variations observées. Les caches de SDK et exécutables
sont conservés localement sous `/home/riege/rgn-validation/incremental-graph-port-20261020`.
La première reconstruction Linux a passé son contrat isolé ; son reçu structuré
temporaire n’a pas été copié, seul son log est conservé. Le passage final conserve
reçu, JUnit et tous les logs avant fermeture du processus WSL. Un adaptateur local
utilise Git Windows pour les seules métadonnées du checkout sur disque Windows ;
compilation et exécution natives restent Linux GCC13.

Le premier essai Windows conserve son refus de fixture pour alias manquant ;
le premier passage des consommateurs conserve le refus de propriété Java,
[corrigé séparément](../java-preparation-ownership-20261020/README.md).

## Portée Ground

Le prototype privé de graphe implicite instancie ce même noyau et reproduit
exactement son résultat diagnostique précédent : une prévision termine, une
seconde route échoue encore au fitting/suivi. Ce n’est ni une publication ni une
réparation collective livrée. Il ne prend pas en charge tous les modes publics ;
la guidance de production conserve ses compositions existantes. Les neuf grands
refus locaux Ground restent ouverts, ainsi que PLAN-001/ARCH-001.
