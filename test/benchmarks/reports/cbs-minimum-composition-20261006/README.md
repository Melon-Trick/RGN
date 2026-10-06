# Composition du minimum de paire CBS

PLAN-001 / ARCH-001, 6 octobre 2026, référence `f43b9567`.

Le domaine construisait une stratégie concrète dans sa méthode de calcul. La
composition possède maintenant cette dépendance et la déplace à la construction,
sous `CbsRoutePairMinimumStrategy`. Le consommateur invoque explicitement la
stratégie const. Le défaut sélectionne toujours le même producteur partagé ;
aucun dispatch supplémentaire, calcul recopié, lecture, stockage PMR, callback
de contexte conservé, mode public, ABI ou code Java ajouté.

La durée de vie est celle du domaine synchrone. Une stratégie non copiable peut
posséder son état ; les oracles, le snapshot et le stockage sont empruntés pour
l'appel seulement. Le résultat typé déjà intégré demeure le seul calcul des
minima ; sa projection du coût, le premier scalaire primé, les identités,
la normalisation et les budgets restent partagés. La dépendance vide utilise
`no_unique_address`, sans agrandir le domaine par défaut dans les deux
compilateurs Linux mesurés : **144 octets, alignement 8**, avant et après.

## Cinq catégories bornées

1. **Substitution réelle et ownership.** Fixture CI active sous NDEBUG, 60 cas
   et 120 préparations froides/chaudes : cinq configurations, ordre inversé,
   capacités1/7/16, slots56/64. Le pli partagé est forcé à visiter les paires
   sous son contrat de sélection, sans recopier son algorithme. Une stratégie
   sans constructeur par défaut ni copie possède sa participation et emprunte
   une trace plus longue ; déplacements, invocation const, destruction et
   libération sont vérifiés. Les coûts attendus8/9/16 et noPath sont indépendants
   de la stratégie. Objectif, masques, options, admissions, oracle, conflits,
   travail et pic PMR concordent avec le producteur historique. Clang22,
   GCC13 Linux/Windows et ASan/UBSan donnent la même sortie.
2. **Refus et snapshots.** 52 préfixes d'annulation/budget et six seuils PMR,
   mêmes refus et charges exactes sur les deux layouts, libération après refus.
   Cas de coupure, noPath, suppression d'une route et minima propagés inclus.
   La trace ne conserve que des copies des identités/résultats ; une estimation
   partielle ne devient jamais un gain positif. Le premier essai de fixture
   sans conflit ne visitait pas le port, et échoue explicitement ; source et
   sortie sont conservées dans `contracts/initial-port-unvisited`. La fixture
   finale injecte l'éligibilité de visite dans le pli partagé. La sélection
   physique de production reste inchangée et couverte par les anciens contrats.
3. **Architecture et consommateurs.** Stratégie dans son fichier CBS propriétaire,
   contrat étroit documentant ownership/const/priming/charges, composition du
   domaine distincte du calcul. Découverte des autres instanciations et tests
   historiques conservés. Deux unités réelles Clang-tidy strictes passent ;
   minimumPairCost7, méthodes du domaine au plus13, nouvelle fixture au plus22
   (axes finis et assertions de référence), inventory sans seuil masqué. GCC13
   compile aussi l'objet réel Studio. Aucun verdict global ARCH-001 ;
   Placement.validate35 et les autres constats propriétaires restent ouverts.
4. **Développement, Recast et Studio.** Runner sur l'arbre réutilisé : CBS11,
   CBS/Recast18 avec mondes édités et les deux sens, coordination35, Gradle
   nativeTest/Javadoc/publication passent ; aucun runner Java additionnel.
   Les cinq replays natifs conservent tous les champs non temporels, travail et
   scratch : deux12 arrivent, trois24 au million. Quatre fichiers propriétaires
   intégrés, overlay GCC exact, 1 487 entrées natives préexistantes vérifiées.
   Ensuite le vrai Studio est reconstruit sur main par `tools/editor/run.ps1` :
   launcher3/3, chemins relatifs/espaces/import et refus sans build ; capture
   import inspectée. Les huit refus24 globaux restent ouverts.
5. **Régressions historiques contrôlées.** Binaires modifiés :19 benchmarks
   byte-identiques, navigation-engine passe son contrat absolu et huit rounds
   avec contrôles de référence. Huit catalogues2/16/64/128 dans les deux sens
   passent les gardes de ressources et timings processus/natif. Seuils10 %/5 ms
   inchangés, aucun résultat inconclusif accepté. Replays/builds terminés et
   daemon Gradle de validation arrêté avant mesure. Aucun gain CPU, total de
   mémoire, longue session ou autre plateforme revendiqué.

![Compteurs natifs exacts](resources.png)

Vert : égalité/baisse ; rouge : hausse. Tous les écarts sont zéro ; mêmes axes
par métrique. Le zéro ne constitue pas une arrivée des24 ni un gain CPU.

![Import dans le vrai Studio reconstruit](studio-import.png)

Prochaine action : brancher une observation privée des résultats typés déjà payés
sur cette composition, avec début/fin du pli et propriétaire du snapshot,
puis mesurer les paires complètes réutilisables avant toute nouvelle borne.
Normalisation, identité périmée, coût partiel, objectif incompatible et quota
ne donnent aucun crédit. Le diagnostic forestier antérieur reste exclu après
son refus de +88 559 contrôles. Onze tickets, huit refus24, Ground/GPU/streaming
et ARCH global restent ouverts ; aucun dossier propriétaire devenu vide.

Sources, scènes, traces, refus initial, rapports, commandes et producteurs dans
`evidence.zip` ; CRC et SHA-256 de chaque entrée vérifiés. Références binaires
conservées dans le dossier Linux de validation, Git détaché intact.
