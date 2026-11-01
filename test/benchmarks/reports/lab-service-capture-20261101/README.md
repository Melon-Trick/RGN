# Capture physique Lab consommée par Service

1er novembre 2026, ARCH-001/KIN-001 ; parent `7be41db97`.

Le vrai `PhysicsDrivenMovementPreparation` passe maintenant dans la fixture de
qualification par `ServiceUpdate::update`, les étapes Service, leur admission
réservée et le reçu logique, avant l'application séparée du même WorldAttempt.
Aucun `INavigationMotionModel` ne contient un World ou un worker. Le producteur
emprunte la capture et son ledger existants, sous la même sérialisation.

La fixture Ground expose ses inputs déjà construits sous `GroundFixtureSource` :
terrain, réglages de build et bornes. Un seul propriétaire assemble les valeurs ;
le consommateur Service construit son provider depuis cette vue immuable, sans
recopier les réglages. L'Engine historique de fixture reste inchangé ; il ne
commande pas le corps dans ce témoin. Le Service possède sa route et son curseur,
WorldAttempt garde l'unique application physique. Le contrôleur indépendant de
référence utilise le même leaf Service sous rollback, jamais un second World.

Les consommateurs historiques gardent leurs six arguments via un adaptateur
statique. Setup, validation, création Terrain/Engine/World, permissions de repos
et ordre du callback sont inchangés. La vue ne peut pas survivre au callback ;
elle ne transmet aucune autorité et n'ajoute ni allocation, clone de terrain ou
défaut. `extraction.json` compare l'assemblage original à ce même noyau, les
contrôles d'application réutilisés et la réservation extraite à l'identique.
La construction du provider Service conserve ses propres coûts/budgets natifs,
distincts du ledger physique et de son quota déclaré de worker/capture.

Les helpers existants d'application et de réservation sont partagés, sans copie
de logique. Le même rayon englobant la capsule, son offset centre/ancre et les
mêmes horloges sont utilisés. La préparation physique directe fournit d'abord
une référence indépendante ; son travail reste consommé. Le vrai producteur
capturé effectue ensuite exactement un appel derrière Service, avec le même
nombre d'intégrations et le même débit de préparation. État corporel complet,
contrôles et dérivées restent exactement ceux de la référence. Origine et stamp
du leaf préparé sont conservés par les propriétaires Service existants.

Trente variantes par OS couvrent trois échelles, deux axes/sens et cinq catégories :
application, conflit réservé, source mutée avant application, quota indisponible
et réglages incompatibles avec la capture. Six applications réelles par OS
acquittent exactement position, vitesse et dérivée. Le conflit garde sa cause
native et ne publie pas de mouvement applicable. Quota et mismatch conservent
leurs exceptions originales, sans retry, fallback modèle ou remboursement.

Le cas de mutation tardive est volontaire : Service a déjà produit un candidat
et un reçu logique valides lorsque l'hôte change la source. WorldAttempt refuse
alors `staleSource`, consomme cette tentative d'application et n'avance pas le
World ; aucun acquittement n'est inventé. Un stamp terrain/origine ne certifie
ni fraîcheur vivante, contact physique ou application. Ce témoin ne suppose
aucune transaction physique externe ou rollback du monde par le Service.

Trois seuls CTests passent avant/après sur Windows et Linux, scopes
`lab-physics-branch` et `lab-terminal-profile` : branche physique, terminal linéaire
et terminal naturel. Les10 593 anciennes lignes Windows et10 815 Linux restent
exactes après retrait du seul nouveau bloc. Les deux CSV CLI historiques sont
identiques octet pour octet par OS, sans inférer une équivalence entre OS.
Leurs arrivées, refus, intégrations et crédits antérieurs sont conservés.

Huit décisions finales strictes/cognitives et le format couvrent les quatre
sources. Les premiers diagnostics sont conservés : `runCase` ambigu par ADL
avec le helper réutilisé et include direct du handle Engine manquant. Le helper
Service est renommé et l'include ajouté ; aucun seuil ou warning relâché.
Les builds/outils configurés sont réutilisés ; aucun SDK, binaire ou worktree
copié, aucune campagne Native/Java/Studio non concernée lancée.

Le coût propre de la vue/adaptateur est O(1) en temps/pile, sans allocation ; les
références ne s'échappent pas. Préparation, requêtes, construction de provider,
fitting, backend, allocations et libérations gardent leurs coûts séparés.
Aucun gain CPU revendiqué, aucun budget/défaut/ABI public changé. Les allocations
du provider et du Service ne sont pas présentées comme des octets de capture Jolt.

Le lot qualifie un pas corporel ordinaire dans cette composition privée, pas
encore le parcours Service physique complet avec arrêt et arrivée. Suite :
séparer préparation/application des séquences terminales existantes pour pouvoir
composer leurs candidats avec Service avant toute nouvelle exposition publique.
Le tube natif contrôle les segments sphériques proposés ; aucune enveloppe Jolt
continue entre observations, foule dense, action ou autre corps n'est déduite.
ARCH-001/KIN-001 restent partiels ; compteur128/222 et11 tickets inchangés.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-physics-branch --scope lab-terminal-profile
--path test/lab/tests/support/ground_world_fixture.h
--path test/lab/tests/support/physical_preparation_contract.h
--path test/lab/tests/support/service_capture_contract.h
--path test/lab/tests/physics_branch_tests.cpp`.

Scratch8MiB par plateforme, sorties closes compressées et vérifiées, archive
vérifiée avant retrait exact du scratch. Les arbres configurés sont conservés.
`storage.json` borne le contrôle final Linux sans prétendre reconstituer toute
la rétention historique de `/tmp`. `python -B verify.py` vérifie sans compiler.
