# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T28c — Reprendre à une frontière régionale observée

### Contexte et exigences

Le [raccord local T28a](docs/kernel.md#guide-recovery) garde
l'autorité au sein d'un guide. La [reprise après arrêt T28b](docs/kernel.md#stop-replanning)
réutilise une recherche locale depuis l'état réellement arrêté.
Les [relais régionaux natifs](docs/kernel.md#native-moving-regional-handoff)
préparent le guide suivant sous quota avec un permis lié à la
frontière canonique et une branche de freinage. Une déviation à
cette frontière peut invalider le passage. Qualifier la décision
et la reprise sans charger le détail du reste du trajet.

### P01 — Séparer le permis courant, le raccord et le repli

Identifier une frontière où le propriétaire, l'état physique,
les deux révisions et le permis sont encore vérifiables. Préparer
le raccord depuis l'état complet observé dans la couverture
résidente. Vérifier le gabarit, le modèle, la continuité et le
repli sous les budgets existants. Le permis canonique reste lié
à son état exact. Toute publication depuis un nouvel état exige
une nouvelle preuve et la confirmation atomique de l'hôte.

Si la preuve échoue, conserver la protection applicable et
demander l'issue physique prévue par le contrat. Une région
absente doit rester distincte d'un passage impossible. Le
recalcul régional ne peut utiliser qu'un port ou une ancre
physiquement confirmés. Garder le préfixe observé et la
destination, sans dupliquer le graphe ni les régions.
Éviter un raccord par projection géométrique et la réutilisation
d'un permis exact après une déviation.
[Botea, Müller et Schaeffer, recherche hiérarchique](https://www.researchgate.net/publication/228785110_Near_optimal_hierarchical_path-finding_HPA) ·
[Detour, limites du raccord local](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, états de collision inévitable](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

### P02 — Renouveler le premier mouvement sous la même autorité

Le reçu de fin de fenêtre peut conserver une frontière déviée
si l'appui, l'état hôte, l'horloge et le propriétaire concordent.
L'hôte fournit une nouvelle référence de permis liée à l'état
observé et à un freinage admissible. L'exécution reprépare la
première phase suivante sous le grant existant. Sa durée, sa fin
et le suffixe restent les mêmes. L'hôte contrôle observation et
permis ensemble avant effet. Un reçu inconnu fige la transition
et les deux fenêtres jusqu'à résolution. Le refus ou l'absence
de nouveau permis mène à une interruption observée.

Comparer à une nouvelle recherche pour chaque écart, qui ferait
perdre un suffixe encore utilisable, et à une projection sur la
route, qui ne prouve pas la faisabilité du mouvement. La reprise
reste bornée à un essai physique. Elle dépend de la couverture
du monde et des capacités de freinage déclarées par l'hôte.
[Detour, réparation locale](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validation des trajectoires](https://ompl.kavrakilab.org/stateValidation.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, effets et reçus](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### Critères de fin

1. Exercer en Ground et Volume une déviation à la frontière et
   confirmer le raccord ou le refus sous la bonne autorité.
2. Vérifier le renouvellement du permis depuis la pose réelle,
   la révocation et les reçus inconnus, avec un repli observé.
3. Rejouer la perte de couverture et le refus d'un passage. Le
   préfixe déjà parcouru reste distinct de l'arrivée.
4. Mesurer les crédits et la mémoire sur des suites de fenêtres
   de longueurs différentes, avec une résidence physique bornée.

### Prochaine action

Auditer les permis des relais régionaux et leurs branches de
freinage. Identifier le propriétaire de la preuve depuis une
frontière déviée, puis exercer le refus et le repli avec les
contrats natifs régionaux existants.
