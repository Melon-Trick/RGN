# Freinage initial publié dans le vrai Runner

Lot du 22 octobre 2026, PLAN-001 / ARCH-001. Le freinage et le maintien
fonctionnent dans le consommateur Studio C++, sous appel explicite. La reprise
collective reste ouverte ; aucun des neuf grands cas Ground n'est déclaré clos.
`remaining` reste à **108/212**, 104 entrées ouvertes et 11 tickets actifs.

## Contrat et développement

[Contrat public du consommateur](../../../../docs/initial_braking_cohort.md),
[parcours C++/Java](../../../../docs/sdk_development.md),
[carte des propriétaires](../../../../docs/frameworks.md).

`Runner::prepareInitialBrakingCohort` compose les préparations natives existantes,
sans nouvelle stratégie de recherche ni copie d'algorithme Java. La capture
commune des sources a un seul corps dans `publication_workspace`. Tous les
contrôleurs sont isolés avant le premier oracle. `PreparedCohortTrajectories`
adapte les prévisions immuables au même staging/table/capture/commit que le
composite stationnaire. Les anciens corps/imports remplacés ont été retirés.

Le commit des acteurs conserve l'élan, l'orientation, le support, les cibles et
les arrivées. Table et unique exécuteur sont installés avant destruction des
anciens payloads. Une identité de freinage immuable autorise le renouvellement
au repos exact ; un contrôleur ordinaire en attente conserve sa trajectoire.
Les plafonds, marges et horloges proviennent de l'appelant et du propriétaire
public de configuration. Aucun défaut, baseline numérique ou ABI SDK n'est changé.

## Cinq catégories de validation

1. **Contrats physiques et refus.** 24 variantes Ground +24 Volume : trois
   échelles, rotation/translation, ordre, capsule/boîte, lissage et mouvements
   3D. Publication physique bit à bit, arrêt natif réel et occupation après
   l'horizon initial. 20 refus couvrent capacités, ressources, collision,
   interruption et mutations tardives ; deux cas de réentrance/exception de
   publication. Deux anciens clients distinguent freinage et suivi au repos.
   Le témoin lié aux archives complètes figées refuse le freinage à 0,71875 s ;
   le correctif maintient cette occupation sans tronquer le suivi ordinaire.
2. **Consommateurs Studio réels.** Deux routes Recast par mode ordinaire,
   arrêt après 20 vrais pas, reçu/rapport/reset et refus de remplacement de
   l'autorité déjà installée. Admission mémoire refusée sans reclamation
   étrangère, puis nouvel appel réussi : le garde du Runner est libéré.
   Par OS, trois ordres historiques à 128/256/272 donnent six publications
   complètes et trois refus sans préfixe. Chaque publication arrête 64 corps,
   conserve les cibles et zéro arrivée, exécute 213 frames et maintient les
   64 occupations au-delà de la fin initiale. Le travail natif vaut 2 112 pas
   (33 par mobile). Les scènes accordent 16 384 pas **par acteur**, marge0,05 m,
   hold1 s et ledger2 Mio ; leurs octets sont conservés, aucun réglage relevé.
3. **Retours de développement et ports.** Windows38/38 contrats puis5/5 finaux ;
   15/15 avant les derniers changements incluent le vrai panneau ImGui et le
   desktop. Linux37/38 lors de l'ajout d'un test d'instrumentation incorrect,
   puis13/13 finaux après sa réparation, sans changement de production.
   Gradle check/nativeTest/build/verifyPublication passent par OS, un graphe
   par campagne ; aucun runner Java standalone ajouté. Corpus Recast, mondes
   édités, directions, réservations, modèles/actions et formations conservés
   dans le scope historique. Les neuf tests de composition des scopes passent.
   Le scope permanent `initial-braking` est composable avec `bindings`.
4. **Régressions historiques.** Neuf paires de rapports complets sur des scènes
   inchangées ; seuls les champs CPU existants du comparateur sont exclus.
   Les deux refus initiaux à zéro pas restent des refus. Les grands replays
   gardent leurs verdicts failed et 61/23/25 états terminaux observés.
   Les témoins complets sont figés par SHA ; leur provenance n'est pas annoncée
   comme une reconstruction propre exacte du HEAD. Le SDK natif reste identique
   au candidat complet des 21 benchmarks précédemment qualifiés : cette preuve
   d'identité ne constitue pas 21 nouvelles mesures CPU.
5. **Architecture, mémoire et profil.** Huit unités compilent sous Clang22 et
   passent les checks stricts de leur périmètre ; le test final est revu ensuite.
   Le premier scan élargi conserve hors de ce périmètre le padding Runner43 et
   l'initialisation redondante ActorObservation.dynamics, sous ARCH-001/LINT-002.
   Memcheck sans exécuter Jolt :31 612 allocations/libérations,20 284 626 octets
   **cumulés**, zéro fuite/erreur ; ni pic RSS ni mémoire Jolt ne sont qualifiés.
   Les corps/comments de coûts distinguent transport, copie native, callbacks,
   allocations et réclamation. Le nouveau vecteur a un coût de métadonnées
   constant par owner ; son payload d'un octet/membre n'existe qu'en présence
   d'un contrôleur freiné. Les trajectoires standard/table restent sous leurs
   propres capacités, distinctes du ledger. Les cas64 retiennent202 464 octets
   admis après publication, sans prétendre borner tout le processus.

## Profil et inspection visuelle

Profil d'un **seul workload complet** : construction,256 frames ordinaires,
freinage64 et maintien prolongé ; Linux/GCC13 Release,499 Hz,stacks DWARF.
2 726 échantillons, zéro perte et zéro pile inconnue ; sortie fonctionnelle
ordinaire/échantillonnée identique. Les poids inclusifs observés sont50,48 %
pour makeIntent,12,73 % pour BodyAudit et4,15 % pour stepReservedExecution ;
la feuille PositionSampling.sample vaut14,60 %. Les0,11 % de préparation
initiale ne constituent ni une mesure isolée fiable de cette phase ni un gain.
Aucune nouvelle optimisation CPU, borne temps réel ou qualification universelle.

![Trajectoires et vitesses effectivement publiées](initial-braking.png)

Axes communs par ordre ; cercle=premier échantillon,étoile=repos,
trait=vitesse physique,pointillé=limite choisie. La légende décrit l'appel réel,
sans arrivée finale. Image inspectée, puis régénérée depuis la matrice finale
avec le même SHA. Le [profil natif interactif](flamegraph.svg) conserve les stacks
et poids ; [rendu inspecté](flamegraph.png) des mêmes rectangles/labels.

## Preuves et limites

[evidence.zip](evidence.zip) retient commandes, logs, JUnit, scènes/rapports,
recettes des clients, profils, refus et empreintes. [manifest.json](manifest.json)
relie les sources et artefacts ; `python verify.py --current` contrôle leur
intégrité. Les archives/exécutables complets de référence restent locaux sous
build, avec empreintes retenues. Aucun objet natif de production n'est substitué.

Les premiers échecs sont conservés : test utilisant un pointeur brut de
cancellation à la place du shared_ptr, reçu oublié par reset (corrigé), imports
signalés par Clang et test supposant à tort un callback de reclamation dans
SharedBudgetAllocator. Son contrat interdit tout callback ; l'assertion corrigée
vérifie ce refus atomique et la poursuite du Runner. L'échec initial de montage
du témoin rouge (include test_lab manquant) est distinct du vrai refus reproduit.

L'opération reste explicite : pas de bouton GUI nouveau, de chargement/reset
actif, de transfert depuis un exécuteur réservé, de retry ni de changement de
route implicite. Le prochain contrat est le transfert au repos avec contrôles,
ledger,échéance et crédits conservés, puis la coordination/routabilité restante.
Les modes et refus exacts CBS restent conservés dans le périmètre accepté.
