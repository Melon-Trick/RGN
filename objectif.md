# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T32 — Publier les pas régionaux coordonnés sur une horloge commune

### Contexte et exigences

Le [passage T31](docs/studio.md#studio-regional-passage) qualifie deux
traversées successives sous forces, avec règlement des deux permis.
Le pas actuel du pair est publié avant celui du voyageur. Un refus
tardif du deuxième pas peut séparer les horloges. Le
[groupe physique existant](docs/kernel.md#coordination-group) sait
préparer des états hôtes et publier un groupe, mais ses copies
emprunteraient les contrôles régionaux et les registres de permis.
U02, U07 et U09 demandent de régler cette frontière dans le même
hôte, sous quotas et avec observations fiables.

### P01 — Préparer les effets et les protections avant publication

Auditer les données écrites par l'avance, le maintien, le
changement de fenêtre et les reçus. Réutiliser la préparation
du groupe et les contrôles du permis. Une préparation emprunte
les preuves immuables et ne modifie aucun contrôle externe.
Vérifier les deux effets, les versions, le travail et le plafond
de scratch avant publication du pas et de ses reçus. La reprise
d'un reçu inconnu lit les effets déjà réglés. Garder les branches
de freinage et les baux jusqu'au règlement approprié.

Écarter la copie superficielle de l'hôte avec des permis mutables
partagés et la restauration d'une pose après un effet visible.
Le modèle de groupe reste sérialisé côté hôte. La première
qualification porte sur les deux corps Volume de T31.
[Herlihy et Wing, point de publication](https://www.cs.cmu.edu/~wing/publications/HerlihyWing90.pdf) ·
[Birrell et Nelson, effets et reçus](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Hönig et al., exécution à partir d'observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. La paire publie les pas et reçus sous une horloge commune,
   y compris au transfert régional et à la fin du maintien.
2. Un refus de géométrie, de révision ou de quota chez le second
   corps laisse les deux poses, horloges et protections cohérentes.
3. Un reçu inconnu bloque une nouvelle publication incompatible
   et se règle sans rejouer un effet.
4. Mesurer le travail et le scratch, puis vérifier les régressions
   directes des groupes et des passages régionaux.

### Prochaine action

Tracer les écritures dans `ForceHost::applyTrace`,
`ForceGroup::transact` et le registre coordonné. Introduire le
plus petit point de préparation réutilisable qui garde les
protections empruntées sans effet. Ajouter le cas de refus
tardif sur les deux corps du scénario existant.
