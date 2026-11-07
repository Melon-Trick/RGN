# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T57 — Étendre la coordination régionale au-delà de la paire

### Contexte et exigences

[T55](docs/studio.md#studio-larger-physical-groups) et
[T56](docs/studio.md#studio-larger-ground-recovery) qualifient
le groupe ordinaire avec quatre corps au sol et cinq en vol.
Le passage régional Studio partage déjà du détail sous quota
et règle des transferts physiques simultanés pour une paire.
U02, U07, U08 et U18 demandent que le groupe puisse continuer
sur plusieurs régions avec une résidence physique bornée.

### P01 — Identifier les invariants propres au transfert régional

Auditer les limites à deux dans le propriétaire régional,
la transaction physique et les permis. Comparer une
transaction régionale étendue à des transactions par paire
et à la conservation des routes ordinaires complètes. Des
paires indépendantes ne suffisent que si chaque interaction
intergroupe est couverte. Les routes complètes retiennent le
détail au-delà de la fenêtre dont l'agent a besoin.

Préserver les frontières de révision, les observations
individuelles et la rétention des fenêtres jusqu'au reçu.
Les détails partagés et les fenêtres physiques doivent
rester sous les plafonds existants. Le calendrier et le
résumé de route peuvent croître avec la cardinalité et
doivent être mesurés séparément.
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371) ·
[Detour, maillage tuilé](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al., règlement observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Qualifier la frontière de transaction avant le pilote

La transaction ForceGroup parcourt déjà tous ses membres,
avec préparation des hôtes dans le scratch et publication
après vérification. Le rattachement régional et le pilote
de passage supposaient une paire. Le rattachement accepte
désormais une liste ordonnée sous les limites du groupe.
Le propriétaire des permis vérifie les offres et dépendances
avant de céder l'autorité. Le grant réserve aussi toutes les
écritures du rattachement avant le premier changement.

Une transaction par paire isolerait des interactions du
groupe. Retenir la route physique entière sortirait du
contrat de résidence régionale. Le banc de frontière utilise
le même ForceGroup et deux fenêtres par corps. Il compare
deux hôtes à trois, avec un maintien au premier segment.
Les sources de P01 motivent l'horizon borné, la rétention
du détail et le règlement séparé des reçus.

### P03 — Exécuter un créneau conjoint pour le groupe configuré

Le pilote dimensionne les hôtes, observations, commandes et reçus sur les
couloirs configurés. Les fenêtres physiques restent propres à chaque corps
et partagent le même détail régional immuable. Une transaction valide tout
le groupe et les baux sortants restent protégés jusqu'au dernier reçu.
Une phase stationnaire peut transférer la couverture d'un corps à pose
constante, avec la même validation physique qu'une trajectoire mobile.

La première unité traite un créneau conjoint complet. Le créneau série
existant reste celui de la paire. Lorsque le créneau complet est rejeté
pour un groupe plus grand, le pilote renvoie un résultat hors capacité.
Un sous-groupe de déplacement peut encore être admissible. Le banc
reprend le même modèle Volume pour deux et trois corps et mesure
séparément les fenêtres actives, les tuiles et les résumés de route.
Les sources de P01 fondent la décomposition en fenêtres, la propriété des
tuiles et le règlement sur reçus. Le choix du créneau complet est une
limite de cette unité d'intégration. Le [banc et ses résultats](docs/studio.md#studio-regional-group-course)
sont documentés, avec 56 tests régionaux par OS et cinq cas instrumentés.

### Critères de fin

1. Faire traverser plusieurs fenêtres à plus de deux corps
   sous une transaction coordonnée, avec maintien physique
   des membres hors du mouvement proposé.
2. Vérifier le reçu différé, le refus de quota ou de
   révision et la libération de toutes les fenêtres.
3. Comparer travail, résidence et pics à la paire sur
   le même modèle. Distinguer le coût par fenêtre de la
   rétention sur le trajet entier.
4. Rejouer les régressions directes Windows/Linux et les
   nouveaux cas sous ASan/UBSan.

### Prochaine action

Raccorder les créneaux partiels du calendrier existant au pilote régional.
Utiliser la région courante et les observations pour les maintiens des
membres qui ne traversent pas. Qualifier un conflit du créneau complet
résolu par un sous-groupe, puis rejouer les critères de fin. Le maintien
à pose constante de P03 qualifie un transfert stationnaire dans un
créneau complet.
