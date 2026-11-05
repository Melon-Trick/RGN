# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16g : composition de steering multi-axes

### Contexte et exigences

U06 et le [document utilisateur](docs/edgn/steering.txt) demandent de
pouvoir réguler une distance, se déplacer tangentiellement et rester
orienté vers une cible en même temps. Le [catalogue](docs/steering_coverage.csv)
suit les 126 intentions. Le [steering natif](docs/kernel.md#steering-preferences)
compose des préférences de translation et la [régulation relative](docs/kernel.md#steering-relative-range)
couvre déjà la distance et la bande. Le calcul d'orientation, son
raccord à la locomotion et les compositions restent à qualifier.

La tranche doit utiliser les stratégies natives substituables, les
profils et les budgets existants. Le modèle hôte déclare ses capacités
et fournit les observations nécessaires. Le propriétaire existant
prépare et publie le mouvement complet après validation physique.
Préserver le document utilisateur et les usages de translation seuls.

### Travail et critères de fin

1. Auditer les entrées de steering, les repères, le corps, la forme du
   candidat et les reçus. Comparer une orientation contrainte au plan,
   une rotation complète et un raccord hôte. Définir les effets des
   cibles coïncidentes, du demi-tour, d'un repère dégénéré et d'une
   capacité de rotation absente.
2. Comparer les règles de composition lorsque les axes se partagent
   une limite physique. Documenter les unités, les priorités et les
   erreurs avant le code. Étudier [Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html)
   pour la séparation entre steering et locomotion,
   [Shoemake](https://www.cs.cmu.edu/~kiranb/animation/p245-shoemake.pdf)
   pour la représentation et l'interpolation des rotations, et
   [Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf) pour
   l'état angulaire et son effet sur le corps. Comparer leurs hypothèses
   au suivi actuel avant de choisir un contrat.
3. Réaliser une première composition radiale, tangentielle et orientée.
   Réutiliser la régulation existante, les registres et le builder.
   Garder des implémentations séparées par mode et des réglages publics
   pour les limites. La validation porte sur la pose du corps pendant
   toute la phase, avec le même propriétaire de mouvement.
4. Qualifier trois à cinq catégories ciblées, dont le calcul par axe,
   la composition simultanée, la réalisation sur support et en volume,
   les refus de repère/capacité et les ressources. Préserver les
   régressions directes du steering et du suivi. Mettre à jour le
   catalogue pour les seules intentions démontrées, documenter et
   livrer par lots.

### Prochaine action

**D67 — Réalisation physique de la composition.** Les
[préférences D66](docs/kernel.md#steering-multi-axis) calculent ensemble
la distance, la tangente et le cap. La suite doit faire passer ces
préférences dans le pipeline de préparation et dans l'unique
`MovementExecution` avant publication.

La première réalisation prépare une phase locale explicite via le
builder commun. L'hôte choisit le modèle et déclare une capacité
de locomotion qui résout l'extrémité puis vérifie la trajectoire
orientée entière avec le pipeline physique existant. L'évaluation,
la résolution et la validation partagent les crédits de travail.
Les préférences sont des consignes de fin de phase pour les axes
sélectionnés. L'hôte refuse une consigne qu'il ne peut réaliser
sous les limites du profil, y compris l'accélération et les contacts.
Un axe absent reste à la disposition de la locomotion.

Le cap calculé par D66 laisse le roulis libre. L'identité `hostState`
porte la pose, la vitesse angulaire et les autres contraintes dont
l'hôte a besoin. Le modèle décrit la pose pendant toute la phase.
Le reçu fournit l'identité physique observée et l'exécution la
compare au modèle. Un quaternion dans chaque état de recherche
augmenterait le coût même pour les corps invariants en rotation.
Le champ `MovementProgram::extension` peut décrire la courbe du modèle
mais ne suffit pas pour comparer la pose observée aux reçus.
La politique de suivi garde ses invariants de trajectoire et de
jonction. La première phase locale ne modifie aucun guide existant.

Reynolds (S01) sépare les préférences du modèle de locomotion.
Shoemake (S124) et Baraff (S125) motivent la distinction entre cap,
pose complète et vitesse angulaire. LaValle
([chapitre 5, §5.3.4](https://lavalle.pl/planning/ch5.pdf))
borne le déplacement des points du corps entre deux configurations.
Redon et al. ([S114](https://gamma-web.iacs.umd.edu/ARTICULATE/))
montrent l'usage d'enveloppes par intervalles avant le test fin.
La documentation [Box2D](https://box2d.org/documentation/md_collision.html)
indique que son approximation de temps d'impact peut manquer des
collisions en rotation. Le raccord exige donc une couverture
conservatrice de la phase entière fournie par l'hôte. Le noyau
n'intègre aucun de ces solveurs. Une enveloppe trop large peut
conduire à un refus conservateur.

Le builder vérifie le corps, le repère, la source et l'instant de
l'observation. L'exécution exige la même version et le même instant
au départ, puis l'hôte vérifie atomiquement le droit d'appliquer
la commande. Le contrat de révision du monde couvre les modifications
de repère, de corps et de capacités. Les données durables de pose
appartiennent à l'hôte, sous quotas explicites. Le builder ne garde
ni préférence, ni référence empruntée aux callbacks.
Un horizon ou un premier pas maximal irreprésentable sur l'horloge
observée est refusé avant résolution.

Préparer des cas sur support et en volume qui combinent distance,
tangente et cap, dont un obstacle que le corps touche en tournant
autour d'un centre fixe. Couvrir les limites numériques, l'autorité,
les quotas et les régressions directes de translation. Marquer la
réalisation dans le catalogue après preuve.

Validation D67 obtenue sur le code final. Les cinq nouveaux cas et
les vingt régressions directes passent sous Windows et Linux. Les
cinq nouveaux cas passent sous ASan/UBSan. Le SDK installé se
compile et s'exécute dans les consommateurs CMake des deux OS.
Le format et le nommage des quatre unités ciblées passent.
