# IndexedAdjacency : contrats de déplacement explicites

LINT-002 / ARCH-001, 24 octobre 2026. Référence `b6b3501f`.
La revue ciblée refusait11diagnostics : deux déclarations de cycle de vie,
trois imports directs et six observations après déplacement dans la fixture.
Le destructeur est explicitement par défaut. L'affectation reste potentiellement
levante (`noexcept(false)`) : deux ledgers distincts peuvent nécessiter une
nouvelle allocation, dont le refus doit préserver les graphes. La rendre
inconditionnellement noexcept terminerait le processus sur un refus normal.

Les postconditions existantes sont maintenant documentées : zéro nœud source
après transfert réussi, état conservé après admission refusée et auto-déplacement
sans invalidation. Une source déplacée peut conserver sa capacité/charge.
Les coûts O(1)/O(K) des transferts, où K compte offsets/indices stockés, précisent
les allocations, chevauchements et coûts de destruction exclus ; aucune nouvelle
optimisation, règle d'admission ou allocation n'est introduite.

## Cinq catégories de qualification

| Catégorie | Contrôles conservés |
| --- | --- |
| Revue |11diagnostics avant, zéro après sur le propriétaire/fixture ciblés ; destructeur explicite et affectation levante, deux imports directs ; configuration Clang-tidy inchangée |
| Déplacements et structure |40variantes existantes : cinq tailles, quatre topologies/ordres et deux directions, auto-déplacement, nœuds isolés et ordre original des arêtes ; mêmes assertions |
| Refus et durée de vie |Trois plafonds refusés, ledgers inégaux refusés/admis, endpoint invalide, deux débordements et propriétaire du budget détruit avant la vue ; Memcheck sans erreur/fuite |
| Contrôles négatifs |Deux témoins passent avec le même fixture ; quatre headers copiés cassés échouent : source non vidée en construction/affectation, vidage avant admission, noexcept forcé avec exception d'admission |
| Consommateurs et code produit |Quatre contrats avant/après par OS : adjacency, provider-incremental, incremental-execution, cbs-domain-contracts ;16objets et deux archives natives complètes identiques octet par octet |

## Annotations limitées et motivées

Quatre `NOLINTNEXTLINE` sont limités aux assertions de la fixture qui observent
le post-état **explicitement défini par IndexedAdjacency**. Six alertes de deux
analyses ne modélisaient pas ces garanties ou le refus avant transfert. Aucune
assertion n'est retirée, déplacée derrière une fausse réinitialisation, ou
remplacée par une observation plus faible. Aucun check global n'est désactivé.

La documentation officielle [use-after-move](https://clang.llvm.org/extra/clang-tidy/checks/bugprone/use-after-move.html)
explique l'analyse générique des appels std::move et ses limites de flot.
Le [checker Move](https://clang.llvm.org/docs/analyzer/checkers.html#cplusplus-move)
traite les méthodes d'objets déplacés selon des heuristiques générales.
La règle [noexcept](https://clang.llvm.org/extra/clang-tidy/checks/performance/noexcept-move-constructor.html)
distingue l'intention explicitement levante. Ici le contrat propriétaire, les
allocateurs et les mutations négatives motivent le choix ; la documentation
Clang seule ne prouve pas la sûreté de ce type.

Les quatre mutants utilisent uniquement des headers privés copiés. Les trois
premiers échouent sur les assertions d'origine ; le dernier s'arrête par
SIGABRT, cores désactivés pour ce seul sous-processus. L'essai initial de lien
du probe autonome sans le constructeur du budget est conservé comme échec de
montage ; le probe qualifié utilise l'archive native complète figée.

## Sources et limites

`qualification.json` décrit le périmètre ; `evidence.zip` conserve sources,
commandes, assertions, mutants et reçus. `python verify.py --check-source`
vérifie aussi les deux sources du checkout ; sans option, la preuve historique.
Aucun changement public C++/C/Java/Studio, ABI1.139, défaut, mode ou stratégie.
Les campagnes SDK/Recast/FFM et benchmarks de la référence sont réutilisées par
identité des archives, sans nouvel affichage de passages globaux. Aucun gain
CPU/RSS n'est revendiqué ; les annotations de test ne modifient pas le code produit.

LINT-002 reste ouvert pour le scan global : les804fichiers uniques de la base
native Linux configurée ne sont pas tous analysés. Les anciens21diagnostics sur
16unités sont historiques. Remaining reste120cochées/102ouvertes,11tickets actifs ;
les neuf grands refus Ground restent ouverts. Aucun helper nouveau ni chemin
concurrent ne remplace l'architecture de graphe existante.
