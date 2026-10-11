# CBS : noyau natif de contraintes apprises

**11 octobre 2026 · PLAN-001 / ARCH-001 · référence native `454c3d2b`.**
Windows GCC13 Release, CPU, ABI1.124. Aucun algorithme de bibliothèque externe
intégré. Le moteur livré conserve ses dix bornés/216 arrivées. Aucun remplacement
activé, aucun ticket clos ; les huit grands exacts restent ouverts.

## Résultat

Le noyau maison retrouve les **huit optima finis de référence**, avec stockage
PMR et apprentissage de clauses. Ces preuves utilisent4,23–60,81 millions d'unités
dans le diagnostic autonome : **aucune ne tient dans son million**. Ce modèle
contient les certificats physiques déjà appris ; il ne rejoue pas la géométrie
et ses options ne constituent pas des arrivées natives.

La composition native partage réellement l'admission, la mémoire et les services
physiques existants. Chaque unité du noyau passe par l'admission du parent avant
d'être créditée. Les dix bornés et huit exacts sont rejoués à1800 pas, avec les
scènes et réglages originaux : **huit bornés passent/168 arrivées**, les retours24
avec ordre ou repère modifié refusent au million, ainsi que les huit exacts.
Le remplacement reste donc refusé. Les quatre cas standard12/24 passent dans
les deux sens ; ce résultat ciblé ne qualifie pas toutes les variantes.

Les compteurs et objectifs changent : les deux12 passent en82478/82381 unités,
contre126192/138871 livrées ; les deux24 standard en647499/665248, contre
588893/469603. Les objectifs24 standard sont129,2500067409128 et
132,4666735753417. Les variantes mixtes donnent aussi des objectifs différents.
Ces nombres ne sont pas une mesure de gain CPU ; les routes, coûts et ressources
restent à examiner avant toute sélection d'implémentation.

## Cinq catégories de preuve

1. **Isolation.** Les384 objets de la bibliothèque de référence sont identifiés ;
   seul `navigation_cbs_reservations.cpp.obj` est substitué dans la composition
   privée. Les empreintes de la bibliothèque et du runner livrés restent identiques.
2. **Oracles indépendants.**12000 modèles booléens, dont5243 avec décisions
   conditionnelles ;60000 appels avec hypothèse et12000 ajouts incrémentaux.
   Les deux compositions de catalogues passent chacune15000 optima et45000
   seuils testés avant l'optimisation, face à l'énumération indépendante.
   Deux groupes de trois acteurs sont fusionnés dans240 catalogues :720 étapes,
   2160 seuils, permutations et coûts multipliés par1 ou1000000000.
3. **Admission et ownership.**120 préfixes de quota local,256 d'admission parent,
   refus mémoire à un octet,16 refus numériques et six refus de cycle de vie.
   Les propriétaires sont libérés après réussite et interruption ; le parent
   refuse avant tout crédit local. La limite entière2^53−1, les exclusions
   signées extrêmes et les routes sans délai sont vérifiées. GCC strict et
   Clang22 AddressSanitizer/UndefinedBehaviorSanitizer passent le noyau final.
4. **Contraintes temporelles et références globales.** Les cycles de somme
   négative/nulle conservent leurs dates minimales, le cycle positif est refusé.
   Trois contradictions à plafonds1000/1000000/1000000000 passent en355 unités
   avec l'encodage compact. L'ancien encodage sans détection directe consomme
   7296 unités au premier plafond et refuse les deux autres à10000 ; le refus
   est conservé. Les huit modèles appris à24 acteurs retrouvent exactement les
   coûts des [oracles globaux](../cbs-global-oracles-20261011/README.md), hors
   quotas natifs. Retirer les bornes partielles régresse notamment sur le retour
   standard, refusé même à100 millions : cet essai n'est pas activé.
5. **Consommateur Studio natif.**18 replays complets, scènes identiques,
   configuration consommée identique, oracles de corps balayés et de dynamique.
   Les refus et les deux régressions bornées sont conservés. Le code de sortie3
   est intentionnel pour un rapport de navigation sans certification de physique
   hôte ; aucune interaction GUI ou physique Minecraft n'est qualifiée.

## Organisation et limites avant intégration

Le prototype comporte neuf headers de noyau : contrats, admission/stockage,
modèle numérique, Boolean learning, contraintes temporelles, bornes, catalogue,
composants et phase. La composition physique est séparée. Les consommateurs
utilisent `LearnedBooleanSolver`, `BooleanTheory`, `AlternativePhase`,
`CertificateRootFloor`, `CertificatePartition` et `FiniteCatalogKernel` ; les
callbacks d'admission sont empruntés pour l'appel synchrone. L'affectation
primal-dual et la borne par cycles réutilisent les services RGN existants.
Les anciens champs et clauses de l'encodage à deux gardes sont retirés du noyau
courant ; les snapshots précédents restent des entrées de validation.

La complexité cognitive Release du noyau et de son protocole est contrôlée à25
par Clang22, après séparation des opérations de propagation, apprentissage,
préparation et publication. Cela ne constitue pas une qualification globale.
Sous ARCH-001/PLAN-001 restent : adaptation du port physique, fallback/capacités
pour objectifs ou temps non admis, sémantique des limites de nœuds (propositions
complètes contre décisions SAT), diagnostics, enregistrement et parité des
consommateurs C++/C/Java/Studio. La composition privée accepte seulement le coût
d'arrivée et les catalogues dyadiques admis. Les helpers du moteur livré ne sont
pas morts et ne doivent pas être supprimés avant un remplacement qualifié.

Le regroupement suit les certificats courants, puis fusionne à l'arrivée de
nouvelles contraintes ; il ne certifie jamais une indépendance physique future.
Les états routes/capacités sont immuables après admission, les certificats sont
monotones et les hypothèses de seuil sont gardées. Le mode exact publie seulement
après preuve ; un épuisement de quota ne signifie pas infaisabilité.

Prochaine action : réduire le coût de preuve et les régressions d'ordre/repère,
avec causes issues des contraintes et tests partagés, puis reprendre les contrats
historiques et la parité avant intégration. CPU/RSS, autres plateformes, Recast
avec ce prototype et conformité globale ne sont pas qualifiés. Aucun ancien
succès de main n'est perdu puisqu'aucun remplacement n'est sélectionné.

## Artefacts

- `summary.json`, `measurements.json` : état vérifié et comparaisons natives.
- `evidence.zip`, `producers.zip`, `manifest.json` : rapports, scènes ouvrables,
  logs, objets substitués, sources de diagnostic et empreintes SHA-256 ; CRC et
  contenu de chaque entrée sont vérifiés par `retain.py` conservé dans les sources.
- `comparaison.png` : travail des dix bornés et nombres d’arrivées vérifiées.
  Le compteur de nœuds du prototype est un nombre de propositions complètes ;
  il n'inclut pas les décisions SAT et ne prouve pas une parité de ce budget.

La référence native, les exécutables et les campagnes privées restent sous
`build/`. Les temps bruts sont non contrôlés. Les régressions de comportement
restent bloquantes ; les quotas et tolérances n'ont pas été relevés.
