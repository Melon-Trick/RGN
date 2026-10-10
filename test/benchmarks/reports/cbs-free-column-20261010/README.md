# CBS : dégénérescence de l’affectation et coût géométrique restant

PLAN-001 / ARCH-001, **10 octobre 2026**. Référence `58b4e17f35ba6a9642e5aeb30080e4e3a9000fd2`,
Windows x86_64, GCC 13 Release, CPU, ABI 1.124. Le raffinement CBS choisit
désormais une colonne libre quand les coûts réduits sont exactement égaux.
**Les huit grands catalogues exacts restent refusés au quota original.**
Les dix grands bornés arrivent, avec rapports complets inchangés hors durées.
Ce lot ne clôt aucun ticket et ne démontre pas un gain CPU sur les grands CBS.

## Correctif et contrats

Dans une matrice dégénérée, continuer dans une colonne déjà affectée construit
une chaîne d’augmentations alors qu’une colonne libre de même coût termine la
recherche. Le choix libre préserve l’optimum ; les coûts strictement inférieurs
gardent leur priorité. Aucune tolérance flottante n’est introduite.

Un seul kernel Hungarian rectangulaire conserve les checks, potentiels,
admissions et workspace existants. Le contrat `AssignmentColumnPreference`
porte exclusivement le départage pur, déterministe et `noexcept`. Deux
implémentations statiques possédées satisfont ce contrat : ordre ascendant
historique, et préférence libre. La composition CBS injecte cette dernière
dans `CbsMonotoneRetainedRefinement`; les formations gardent le premier choix,
y compris leurs traces de coûts et de checks. Aucun registre dynamique,
nouveau mode public, ABI, algorithme Java ou allocation n’est ajouté.
Les petits wrappers restent deux implémentations réellement consommées ;
l’ancien corps de l’algorithme est déplacé dans le kernel, sans copie résiduelle.

L’examen strict des trois unités ciblées passe sous Clang 22. Complexité
cognitive mesurée : kernel `nextColumn` 11, potentiels 8, augmentation 5,
orchestration 3 ; préférence 1, raffinement 10, nouvelle fixture ≤10.
Le scan de mesure découvre aussi `constrainedPairBounds` préexistant à 22
dans `cbs_domain_contract_tests.cpp`, hors filtre strict de ce lot : à traiter
sous ARCH-001 / PLAN-001, avec la validation de formation préexistante à 35
et le moteur CBS à 22. Aucune conformité globale annoncée.

## Cinq catégories vérifiées

1. **Optimum et départage** : 3 072 matrices rectangulaires, six formes dont
   les domaines vides, quatre échelles binary64 (dont sous-normales), quatre
   familles et 32 graines, contre une énumération indépendante. Les 3 840
   cas/traces historiques restent verts. Sur quatre matrices constantes,
   les checks passent de 16→12, 536→144, 12 424→1 200 et 224 704→8 320
   pour 2, 8, 24 et 64 lignes. Remplacer la nouvelle préférence par l’ancienne
   fait échouer ce garde ; le mutant compile et est refusé.
2. **Bornes CBS** : 5 120 graphes entiers contre oracle indépendant de couverture
   et de permutation ; 576 raffinements (288 historiques, 288 sous nouvelle
   composition), deux largeurs de slots, six échelles, toutes les 24 permutations.
   Admissibilité, monotonie, refus et workspace contrôlés. Les 3 456 compositions
   physiques compilées du produit conservent les quinze colonnes CSV, y compris
   objectif, travail, nœuds, PMR et refus.
3. **Ressources et interruption** : seize limites d’annulation, cinq budgets PMR,
   aucune allocation supplémentaire du solveur, toutes les allocations libérées.
   GCC strict et ASan/UBSan Clang 22 passent. L’observateur privé vérifie onze
   cas en cinq catégories, scopes imbriqués/exception, minima froids/partiels,
   collecte/affectation et conservation du travail ; mutation refusée et
   ASan/UBSan passent. Ses compteurs fixes ne sont pas intégrés au produit.
4. **Consommateurs** : framework 1/1 ; CBS/Recast 21 tests natifs passent sur
   le scope initial 21/22, dont corpus externe édité dans les deux directions.
   Le seul refus est le garde de packages, gêné par les permissions du dossier
   temporaire ; scope CBS 19/19 avec TEMP/TMP dans le workspace. Coordination
   38/38 natifs, puis bindings 7/7 et suite Java FFM/Javadoc/publication locale
   après autorisation d’accès au cache Gradle. Formation 9/9 avec Java ; routage
   édité 5/5. Les deux refus d’environnement initiaux sont conservés.
5. **Rejeu et référence de performance** : 36 rapports, huit exacts et dix bornés
   comparés au produit initial, mêmes caps et scènes. Dix bornés, **216 arrivées
   par rôle**, trajectoires et places finales auditées par les helpers Studio,
   rapports complets identiques sauf champs `_ms`/`_ns`. Les huit exacts s’arrêtent
   à un million, zéro arrivée ; leurs trails initiaux ne qualifient pas une
   exécution physique. Benchmark `navigation-engine` : seuils absolus, huit
   triplets et contrôle référence/référence passent (38,019 / 38,277 / 40,492 ms,
   plafond 43,019 ms). Les payloads de toutes les sections de 19 autres binaires
   sont identiques ; leurs preuves datées sont héritées, dont l’ancien refus
   streaming. Ce lot n’est pas un nouveau verdict global 20/21 ou 400/400.

## Huit exacts toujours ouverts

Tous gardent travail 1 000 000, nœuds 4 096, scratch 64 Mio ; simulation
partagée 1 800 pas / 120 secondes. Les nœuds et le pic PMR au quota changent :

| Catalogue 24 | États avant → après | Pic PMR avant → après (octets) |
| --- | ---: | ---: |
| Aller standard | 396 → 402 | 5 228 832 → 5 234 472 |
| Aller corps variés | 531 → 574 | 5 818 604 → 5 846 944 |
| Aller ordre inversé | 376 → 379 | 5 210 236 → 5 213 692 |
| Aller transformé | 380 → 388 | 5 135 656 → 5 145 884 |
| Retour standard | 210 → 213 | 5 119 548 → 5 122 980 |
| Retour corps variés | 291 → 384 | 5 670 212 → 5 740 332 |
| Retour ordre inversé | 221 → 224 | 5 132 212 → 5 135 664 |
| Retour transformé | 233 → 238 | 5 136 732 → 5 140 188 |

![Huit exacts au quota](rgn-free-column-exact.png)

![Huit bornés arrivés](rgn-free-column-bounded.png)

Rouge : refus au quota ; bleu : arrivée vérifiée. Échelle commune et nombre
de contrôles natifs, sans mesure de vitesse. Les deux bornés à douze agents,
absents de l’image, arrivent aussi ; détails dans `measurements.json`.
Plus d’états sous le quota ne prouve ni convergence ni baisse de mémoire :
le scratch du solveur est stable, mais le front retenu augmente légèrement.
La mémoire du processus, GPU, autres plateformes et GUI interactif ne sont
pas qualifiés ici.

## Attribution et essais refusés

Sur le retour mixte exact original, collecte du graphe 32 292 et affectation
319 178 contrôles. L’essai isolé de préférence libre abaisse l’affectation à
136 894 ; les autres tâches augmentent avec le front exploré, total toujours
au million. Sur le retour standard, affectation 16 159→10 159 seulement.

Le profil froid/partiel conserve intégralement le rapport du retour standard
original : 379 tentatives froides / 39 reprises partielles. Le géométrique froid
consomme **376 383** contrôles, l’enrichissement 110 756, les hits 23 327, la boucle
15 863. Les reprises coûtent respectivement 37 246 / 9 746 / 2 994 / 1 792.
La répétition de géométrie sur les identités froides domine donc les reprises.
Ces attributions sont des observations exclusives du produit initial, pas
des mesures du nouveau produit ni un justificatif pour supprimer des charges.

Quatre familles d’essais restent privées, aucun grand exact résolu :
sonde du cache de premier contact (retour standard 207 états), sélection par
gain scalaire retenu (334/262/405 états retour standard/mixte/aller), même
sélection et préférence libre (369/363 retour standard/mixte), puis lecture
des minima complets sur masques courants et préférence libre (415/386/347).
Toutes s’arrêtent au million avec zéro arrivée. Leurs compositions de référence
et snapshots sont conservés ; ces différences ne constituent pas une
qualification de gain. Aucun de ces sélecteurs ni nouveau port privé n’est
activé dans main.

La prochaine action est de comparer une **classification géométrique partagée
des délais relatifs**, sous contrat explicite et budget actuel, sans supposer
les intervalles de conflit monotones ou sans trous. Commencer par le noyau
commun des trajectoires ; préserver les preuves entières, l’échauffement,
l’horizon final, les chemins inconnus et les contre-exemples historiques.
Ne pas remplacer un coût réel par une simple suppression de checks.

## Sources consultées et reproduction

Le départage libre figure dans le solveur rectangulaire officiel
[SciPy](https://raw.githubusercontent.com/scipy/scipy/main/scipy/optimize/rectangular_lsap/rectangular_lsap.cpp),
consulté le 10 octobre : principe adapté au kernel existant, aucune bibliothèque
ou copie de son implémentation intégrée. Les bornes de dépendance par paires
restent fondées sur [Li et al., IJCAI 2019](https://jiaoyangli.me/files/2019-IJCAI.pdf).
Le [CCBS des auteurs](https://github.com/PathPlanning/Continuous-CBS) distingue
conflits continus et intervalles dangereux. Le travail récent
[Optimal Multi-Agent Path Finding in Continuous Time](https://arxiv.org/abs/2508.16410)
révisé en août 2026 invite à vérifier les hypothèses de complétude et
d’optimalité ; ses résultats ne qualifient pas le catalogue fini de départs
de RGN. Aucune tolérance ou relaxation de preuve n’en est déduite.

`evidence.zip` contient rapports/scènes/logs, corpus, observateurs, scopes,
échecs initiaux, sanitizeurs, strict et comparatif ; `manifest.json` donne le
SHA-256 de chaque pièce. `producers.zip` garde les scripts et snapshots privés
hors produit, sans binaires. `receipt.json` porte les identités des archives.
`audit_retained.py` vérifie directement ces pièces, les 36 rapports et les
principaux verdicts. Les rapports de scènes contiennent les caps consommés.

Pour reconstruire : restaurer les producteurs sous
`build/cbs-refinement-sink-20261010`, conserver une build Release de la référence
et son archive/runner dans `production-reference`, puis utiliser les arbres
configurés et `tools/test/development.py` (scopes listés ci-dessus).
Les scripts privés dépendent des producteurs conservés dans le rapport
précédent `cbs-pair-minima-20261010`, et des scènes historiques sous
`cbs-ees-20261009/history-inputs` ; seuls ces **inputs** sont utilisés.
`campaign.py` consomme le vrai produit compilé, `compare_production.py` compare
le corpus compilé, `red_green.py` vérifie le mutant, `sanitize.sh` et
`observer_sanitize.sh` utilisent WSL Clang 22. `verify_archives.py` vérifie les
384 payloads : deux objets changés dans le produit ; les essais n’en substituent
qu’un par rapport à leur parent déclaré. `link_benchmarks.py`,
`validate_sections.py` et `benchmark_gate.py` appliquent le protocole partagé.
`finalize.py` rassemble toutes les configurations depuis leurs dossiers,
indépendamment des fichiers de mesures intermédiaires écrasés par des reprises.
`render.py` utilise le renderer existant, sans calculer un résultat de navigation.
