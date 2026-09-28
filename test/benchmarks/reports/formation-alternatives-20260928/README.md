# Affectations alternatives de formation — PLAN-001

28 septembre 2026 · Windows ARM64 · Release · ABI 1.114.

Une place accessible peut être occupée pendant tout l'horizon réservé. Le
minimum de coût du matcher ne suffit alors pas. L'énumérateur natif de Murty
réutilise le matcher hongrois pour proposer les affectations suivantes, par
coût croissant, sans répétition. Engine et Studio réessaient leur admission
physique ; aucun objectif ou horaire partiel n'est publié.

Configuration chaînée C++ `assignments(n)`, Java `maximumAssignments(n)`,
champ C `maximum_assignments` ; les anciens préfixes C et le constructeur Java
historique conservent un seul choix. Le job autonome propose `next()`.
Quotas de candidats et travail, délai et annulation sont communs à la séquence.
Le quota exactement épuisé renvoie `budgetExceeded` ; la régression échoue
avant correction. [Contrat, algorithme et limites](../../../../docs/studio_formations.md).

## Validation conservée

- Campagne complète : **241/242** en **423,20 s**, dont **78,91 s** de build.
  Seul refus : liste attendue des exports C non mise à jour. Les corpus Recast,
  mondes modifiés, deux sens, contrats historiques et Studio passent.
- Après correction : **10/10**, tests Python, Java FFM/check/Spotless/Javadoc
  et publication passent en **49,65 s**. Le nouveau contrôle Python de parité
  passe ensuite : il ignore seulement le temps mural d'affectation, garde les
  durées simulées, places et compteurs, et ne modifie pas les rapports sources.
- Profil minimal : **8/8 et Java**, **85,50 s**, dont **70,30 s** de build.
- Oracle exhaustif rectangulaire de toutes les affectations réalisables,
  ordre des coûts, égalités, arêtes interdites, pénalités, annulation et quotas ;
  les **210** anciens cas de matching et **255** dispositions sont conservés.
- Engine : place occupée pendant 100 s dans les deux sens, refus avec un choix,
  arrivée sur la place alternative avec quota 8, propriétaire externe conservé.
- Studio : **48** scènes historiques plus **4** nouveaux replays occupés,
  Ground/Volume aller-retour. L'agent hors formation reste immobile.
- GUI/headless : mêmes résultats, affectations, trajectoires, compteurs et
  durées simulées. Captures natives inspectées ; rendu des traces ci-dessous.
- **15/15 unités clang-tidy** ; duplication : seulement les **3** anciens
  clones d'imports Java, identiques au lot précédent. Le seuil zéro brut reste
  donc en échec ; aucune prétention à zéro duplication global.
- **5 comparatifs historiques** contre `209a4af3` : `advanced-runtime`,
  `runtime-scalability`, `navigation-engine`, `registry-pipeline`, `multi-domain`.
  Huit alternances avec contrôle de référence ; contrats et seuils inchangés.
  Cette sélection ne clôt ni REG-002 ni tous les benchmarks du dépôt.

![Déplacements et vitesses](formations.png)

[Capture Ground](ground.png) · [Capture Volume](volume.png)

Le groupe rejoint des places finales : cette opération ne maintient pas une
forme rigide pendant le mouvement et ne remplace pas CBS. Le premier groupe
admis n'est pas une preuve de durée globale optimale. Deux agents demandant
explicitement le même point exact ne sont pas déplacés vers d'autres buts sans
une demande de formation. La matrice Engine reste synchrone ; la mémoire des
partitions est bornée par le travail, pas encore par une admission RSS globale.
Actions/modèles composés, formations mobiles, CBS physique et GPU restent ouverts.

## Rejeu et fichiers

`python tools/test/development.py --scope formations` pour la boucle courte ;
`--scope full --publication` pour le catalogue complet. Le test physique rapide
`formation-alternatives-navigation` est séparé du test historique de deux minutes,
qui reste dans `full`. Aucun test historique supprimé.

[Résumé](summary.json), [manifest SHA-256](manifest.json),
[sources, commandes et rapports bruts](evidence.tar.xz). L'archive conserve les
échecs intermédiaires ; les scripts sous `build/domain-incremental` ont des chemins
de machine explicites. Le rendu utilise `tools/visualization/render_studio_formations.py`.

## Refus mémoire

Complément après `b0bfb0ad` : l'allocation de l'énumérateur et la copie de son
résultat pouvaient propager `bad_alloc`, laissant le job démarré sans résultat.
Les deux publications passent maintenant par la même frontière d'échec.
Le test injecte successivement les **14 allocations de `execute()`** et les
**29 allocations de `next()`**, puis atteint le premier appel sans injection.
Chaque refus termine avec `budgetExceeded`, sans place partielle, et interdit
une reprise ambiguë. Le test échoue avant correction.

Validation finale : **10/10 ciblés**, Python (dont la parité), Java et publication
en **45,77 s** ; profil minimal **1/1 en 4,26 s** ; **3/3 unités clang-tidy**.
Les campagnes larges et comparatifs ci-dessus restent ceux du lot précédent :
ils ne sont pas présentés comme un second passage de cette correction mémoire.
[Rapports et sources](allocation-failure.tar.xz),
[manifest SHA-256](allocation-failure-manifest.json).
