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

### P02 — État régional privé et observation préparée du pair

L'audit trouve les écritures dans `ForceRegionalControl` emprunté
et l'appel à `completed` à la fin de chaque avance. Déplacer
l'offre, la frontière et leur version dans l'état de `ForceHost`
rend ces données privées à sa copie de préparation. La
configuration régionale reste une valeur qui emprunte la couverture.
Retirer le contrôle externe et ses trois propriétaires consommateurs.

`ForceGroup::advanceRegionalPair` réutilise l'intégration et
la publication des états hôtes. Il prépare le maintien puis le
voyageur sous le plafond de transaction existant. Le registre
vérifie l'observation préparée du maintien pendant cette seconde
préparation. Différer la complétion des permis jusqu'à la publication
des deux états, en conservant l'observation encore propriétaire.
Revalider les sources, modèles et observations avant publication.
Réserver les deux lectures des reçus avant l'effet.

La première composition est une paire Volume sérialisée, avec
un maintien au repos et des pas physiques égaux. Les temps
locaux de phase peuvent différer. Le transfert à durée nulle
garde l'admission commune déjà qualifiée et le pair au même
instant. Un reçu inconnu conserve la commande et les fenêtres.
Le staging et sa publication coûtent O(1) temps et mémoire pour
la paire fixe. La validation physique et les scans des permis
gardent leurs propres coûts et le même grant cumulatif.

Écarter la restauration du maintien après un refus tardif, la
libération anticipée de sa protection et une seconde trajectoire
calculée pour la publication. Cette décision applique au banc
sérialisé le point de publication, la séparation effets/réponses
et les dépendances d'exécution des trois travaux consultés.
Elle ne qualifie pas un hôte concurrent ou des groupes arbitraires.
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Birrell et Nelson](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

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

La [qualification T32](docs/studio.md#studio-regional-pair-step)
regroupe les mesures et les refus injectés. Les tests ciblés
Windows et Linux, les sanitizers, les trois scénarios Studio
et le contrôle du nommage passent. Commiter et passer au
règlement du repli physique commun.
