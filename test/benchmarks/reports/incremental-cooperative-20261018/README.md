# Contrôle coopératif du routeur retenu — 18 octobre 2026

`NavigationProviderRoutes` contrôlait les interruptions avant/après le solveur,
mais ne les transmettait pas à la préparation et aux boucles retenues. Une
annulation reçue pendant le premier scratch pouvait laisser effectuer les
64 ou 1 024 expansions du champ entier avant le refus public.

Le port privé `incremental_detail::RouteExecution` emprunte le `QueryControl`
existant et réutilise le même état sérialisé : préparation, réparation, backend
et sortie contrôlés. Les cinq appels du provider passent par ce port. Aucun
nouvel mode, export, défaut, quota ou ABI public ; les trois appels directs
sans contrôle conservent leur contrat. L’observer à coordonnées voxel est refusé
par le provider avant ce port : il ne convient pas aux régions du graphe.

## Invariants et coûts

Les refus publient des sorties vides. Une interruption observée avant installation
d’un nouvel état retire le candidat privé et conserve l’ancien. Une réparation
achevée reste réutilisable ; les contrôles ne sont jamais stockés dans le cache.
LPA*/D* interrompent entre mises à jour complètes de sommet et arêtes incidentes.
Le CPU batch ne publie que des rounds complets. Un ledger entrant distinct est
refusé ; génération/stamps et les budgets existants restent vérifiés.

Les commentaires détaillent le mécanisme, les tailles, le temps et le stockage.
La spécialisation sans contrôle retire les checks du kernel de réparation et
le CPU conserve ses deux tableaux O(N) pour tout le solve. Pour R rounds et
E arêtes, temps historique O(R·(N+E)), contrôles O(R·(E+1)·(1+F)) supplémentaires
pour F signaux, état emprunté O(1). Aucun solver ni scratch recréé par checkpoint.
Vulkan ajoute O(C·(1+F)) checks sur C dispatches existants, sans transfert ni
travail GPU supplémentaire. Ce sont des coûts locaux, pas un gain CPU mesuré.
Allocations, adjacences, re-keying, copies, destructions et dispatch/fence déjà
lancé ne sont pas préemptibles ; aucune borne de latence temps réel n’est promise.

## Cinq catégories retenues

1. **Régression publique rouge/verte** : deux tailles de chaîne dirigée, champ
   direct et recherche via champ. La référence `2db42f9f` retourne cancelled
   après 64 expansions et une file vide ; le candidat refuse à zéro expansion,
   garde sa file puis reprend le même contexte. Les quatre reprises satisfont
   l’oracle indépendant coût=n−i−1. Ce compteur exclut l’initialisation du scratch.
2. **Contrats et ownership** : trois familles CPU, annulation primaire/runtime
   prioritaire sur deadline, timeout, ledger distinct, génération périmée,
   préparation interrompue conservant but/charge antérieurs, sortie sans préfixe
   et reprise. L’observation d’allocation est un shim d’exécutable isolé,
   jamais un hook de production ; one-shot/disarm/remplacement de faute testés.
3. **Anciens consommateurs** : 24 contrats Windows avec Java FFM/Spotless/Javadoc
   et publication locale, puis 49 contrats ciblés finaux — **71 distincts**.
   Les anciens consommateurs d’injection d’allocation, publications, formations,
   Recast et captures fines passent. Le premier scope privé avait oublié de
   construire formation-corpus : deux Not Run conservés, dépendance réparée,
   49/49 ensuite. Le premier refus SourceSize à 688 lignes est également conservé ;
   l’[extraction indépendante](../incremental-state-kernel-20261018/README.md)
   le résout sans relever le garde.
4. **Compilateurs et revue** : neuf exécutions par compilateur GCC13/Clang22,
   dont Recast Dungeon/Undulating modifiés dans les deux sens, et deux exécutables
   ASan/UBSan avec les sept unités natives modifiées instrumentées. SDK restant
   non instrumenté : qualification sanitaire partielle. Dix CSV, 66 196 records
   identiques GCC/Clang hors colonne milliseconds, sans prétendre à une égalité
   des bits internes non sérialisés. Huit unités strictes passent avec filtre des
   headers incrémentaux ; sources propres toujours contrôlées. Deux diagnostics
   d’IndexedAdjacency reproduits sur la référence restent hors correction et sous
   ARCH-001/LINT-002 ; aucune propreté globale revendiquée. Orchestrateur
   retenu et kernel CPU nouveaux/modifiés≤21 cognitif ; préparation provider
   héritée40 inchangée cognitivement.
   Le constructeur indisponible garde sa signature d’ownership par valeur : une
   suppression locale documentée évite de scinder le contrat entre builds.
   Vulkan activé compile GCC/Clang avec headers Ubuntu1.3.275 traités SYSTEM comme
   CMake. Le premier essai de commande non-SYSTEM est conservé. Sonde matérielle
   refusée : aucun device hardware shaderInt64 disponible, sans fallback CPU.
   Annulation/exécution GPU matériel et autres plateformes restent non qualifiées.
5. **Performances historiques** : 14 exécutables identiques réutilisent leurs
   preuves ; sept changés relancés, métriques et comparatifs alternés avec contrôles
   **21/21**. Absolus **20/21** : streaming336,661ms >320, refus conservé et statut
   global failed. Investigation des huit échantillons par rôle : référence dépasse
   aussi320ms deux fois (jusqu’à388,541), candidat une fois (357,840), contrôle de
   référence une fois (364,307). Checksum38496,1140points et32requêtes identiques
   pour les24échantillons. Chronos médians processus602,67/629,51ms, contrôle569,27ms :
   non-régression selon le protocole existant, aucun gain CPU ni cause unique
   attribuée à cette variabilité. Les seuils restent inchangés.

## Images et limites

[Dungeon](dungeon.png) et [Undulating](undulating.png) proviennent des CSV natifs
historiques sans annulation, LPA* inverse/coûts géométriques. Images inspectées :
axes en mètres/proportions égales ; orange=liens successifs, flèches=direction,
gris=cellules sans accès au but de cette capture. Les segments relient des régions
et ne certifient pas une trajectoire physique ni la connectivité entière du monde.

Ce lot corrige la propagation du contrôle, sans résoudre les blocages physiques
Ground. La guidance spatiale partagée, les deux capsules lentes, la rétention du
plan source par le support et les parités hôtes non qualifiées restent ouverts.
Les huit grands optimums CBS exacts restent hors critères de clôture acceptés.
Pas de nouveau rejeu Studio physique ni de flamegraph de ce lot ; les profils du
lot Studio précédent restent datés et aucun gain CPU global n’est revendiqué.

[evidence.zip](evidence.zip) contient sources, contrats, producteurs, commandes,
logs y compris refus, corpus/CSV, identités des références/SDK/binaires, benchmarks,
sanitizers, revues et images. [Intégrité](manifest.json). Les SDK/binaires et headers
Vulkan sont des entrées locales identifiées, non vendues dans cette archive.
