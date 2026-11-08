# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T138 — Replanifier après un arrêt déplacé devant un voisin autonome

### Contexte et exigences

[T137](docs/kernel.md#ground-local-topology-reuse) qualifie les
32 passages Ground sous le plafond standard. Le chantier
multi-agent de [remaining.md](remaining.md) garde un cas ouvert
dans [T36b](docs/studio.md#external-transition-detour).
Après une transition refusée par la preuve sur un voisin autonome,
le conducteur Studio replannifie si le reçu d'arrêt confirme la
même pose et la même heure. Un freinage qui change cette frontière
rend le refus initial impropre à filtrer le nouveau départ.
La reprise doit préserver l'autorité d'arrêt, les observations,
le budget cumulé et le but du déplacement.

### P01 — Exercer un arrêt dont la frontière change

Construire un cas Volume où l'arrêt est d'abord inconnu et son
règlement confirme une pose ou une heure différente. Enregistrer
le reçu initial, la version de l'observation finale, le voisin
courant et les crédits avant toute recherche. Comparer un voisin
qui libère le passage et un voisin qui le bloque encore. Lier
chaque preuve à son instant et à sa couverture. Les tests gardent
le même propriétaire jusqu'à la confirmation d'arrêt.
[Hönig et al., exécution observée de plans multi-agents](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Phillips et Likhachev, dépendance temporelle des collisions](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[RFC 5531, corrélation du reçu et de la commande](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### P02 — Reprendre sous observation et preuve courantes

Comparer une reprise depuis le nouvel arrêt observé avec
l'arrêt définitif actuel. L'ancien refus peut expliquer la
demande de reprise. Le filtrage d'un départ différent exige une
nouvelle preuve de couverture et de collision au départ réellement
observé. Réutiliser le constructeur et le contrôle hôte existants,
puis soumettre la nouvelle commande à l'admission normale.
Préserver le but, les quotas cumulés et la limite d'une tentative.
L'annulation, un reçu incohérent, un voisin périmé ou un quota
épuisé conservent un refus ou un arrêt explicite. Un filtre
conservé après changement de pose ou d'heure bloquerait des
départs valides et pourrait ignorer une nouvelle interception.
Une recherche temporelle complète ajoute une famille et dépasse
ce raccord de sécurité.
[Hönig et al., exécution et réconciliation](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Phillips et Likhachev, configuration et instant](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[RFC 5531, distinction entre transport et effet](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### Critères de fin

1. Vérifier un nouveau départ après arrêt déplacé ou tardif,
   une obstruction qui persiste et un départ redevenu possible.
2. Vérifier le reçu incertain, l'annulation, l'observation externe
   périmée, les quotas et l'arrivée au but initial sans
   publication partielle.
3. Rejouer les catégories Volume et les régressions directes du
   suivi et de l'évitement sous Windows et Linux, avec les cas
   directs sous ASan/UBSan. Documenter le domaine et les limites.

### Prochaine action

Tracer `RefusedDeparture::confirmStop`, `SceneJourney::synchronize`
et la preuve hôte. Construire le cas d'arrêt modifié avant de
dissocier le motif de reprise et la preuve du nouveau départ.
