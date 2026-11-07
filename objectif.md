# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T31 — Exécuter un passage régional coordonné dans l'hôte de forces

### Contexte et exigences

Le [goulet T30](docs/kernel.md#coordinated-regional-passage) qualifie
le choix d'ordre, les maintiens, le règlement des deux permis et
les arrivées dans un monde analytique à deux corps. Les parcours
régionaux et les parcours coordonnés du [Studio](docs/studio.md)
utilisent déjà le même `ForceHost` dans deux compositions distinctes.
L'hôte de forces refuse actuellement un contrôle régional lorsqu'une
politique coordonnée est présente. U02, U07–U09 demandent de qualifier
leur composition avec les mouvements, budgets et observations réels
de l'hôte de développement.

### P01 — Composer les contrôles dans l'unique transaction hôte

Auditer la préparation du repli régional et les méthodes
`ForceCoordination::admit`, `advance` et `completed`. Valider les
deux preuves avant l'effet qui engage la fenêtre. Appliquer le
programme déjà préparé et confirmer ses deux identifiants au même
reçu. En cas de refus ou de reçu inconnu, conserver la branche
physique applicable et les protections jusqu'au règlement.
Commencer par deux corps Volume et un seul port protégé à la fois,
avec maintien effectivement admis du corps différé. Le contrôleur
Studio rend observables l'ordre, la protection, le refus et l'arrivée.

Écarter deux intégrateurs par corps et l'assouplissement global
du garde de compatibilité. Chaque combinaison admise doit prouver
son freinage et ses effets sur les pairs. Les groupes simultanés,
les réceptions sur support et les entrées joueur gardent leurs
contrats et seront qualifiés séparément.
[Hönig et al., exécution avec observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, branche de repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, règlement des effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### Critères de fin

1. En Volume, deux corps traversent le même passage régional
   dans l'ordre validé et arrivent sous contrôle des hôtes de forces.
2. Un refus avant effet et un reçu inconnu préservent les protections
   applicables, le maintien du pair et la restitution sûre des fenêtres.
3. Vérifier les régressions directes des transferts régionaux seuls
   et du parcours coordonné Studio, avec mesure des crédits et de la résidence.
4. Rendre l'ordre et l'issue visibles dans une scène Studio reproductible
   sous les budgets de test existants.

### Prochaine action

Vérifier l'ordre des validations dans `ForceHost::begin`, l'achèvement
coordonné à la frontière et le repli via `safetyTick`. Monter le
premier banc de forces sur le transfert à deux permis. Réutiliser
le registre et la validation de trajectoires, puis raccorder le
contrôleur et l'inspecteur après la validation CPU.
