# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T28e — Piloter la reprise après déviation dans Studio

### Contexte et exigences

Les [raccords locaux](docs/kernel.md#guide-recovery) et
[régionaux](docs/kernel.md#regional-frontier-recovery) savent continuer
sous la même autorité depuis une observation valide. La
[replanification locale](docs/kernel.md#stop-replanning) et le
[recalcul régional](docs/kernel.md#regional-stop-replanning) savent
repartir après un arrêt confirmé. Ces capacités natives laissent à
l'hôte la décision de les enchaîner. Studio doit permettre de vérifier
leur effet sur un corps réellement déplacé, avec les diagnostics et
les budgets visibles. Le cadre s'applique aux parcours Ground et Volume
et prépare la navigation très longue distance demandée en U08.

### P01 — Conserver l'intention, laisser l'autorité régler l'arrêt

Brancher le pilotage au propriétaire du parcours existant. Une
politique opt-in peut continuer par un raccord local valide puis,
en cas de déviation irrécupérable, reprendre une fois depuis un arrêt
confirmé vers la destination courante. Un reçu inconnu suspend
l'admission et conserve l'autorité en cours de règlement. Une
annulation explicite arrête l'intention. Un changement de destination
ou de révision exige une décision distincte. L'hôte fournit les
mouvements, la couverture et les budgets. Afficher le raccord,
l'arrêt, la nouvelle recherche et leur résultat dans l'inspecteur.

Un recalcul déclenché à chaque écart gaspillerait les raccords
locaux valides. Forcer le suivi jusqu'à la destination malgré un
refus pourrait violer la couverture ou la physique de l'hôte.
Réutiliser les primitives, rapports et contrôles existants. Les
perturbations reproductibles et leurs enregistrements relèvent de
Studio et du mode développement.
[Detour, correction et limites du corridor](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, effets et reçus](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Koenig et Likhachev, replanification depuis un nouveau départ](https://publications.ri.cmu.edu/d-lite)

### P02 — Relancer un plan Studio avec les crédits restants

Pour les parcours locaux Ground et Volume, conserver la direction,
la révision du monde et la preuve d'arrêt dans `SceneJourney`.
Un raccord appliqué conserve l'exécution. Un refus de raccord ou
une déviation en cours de phase peut mener à un nouvel épisode
après le reçu d'arrêt. Réutiliser le builder statique déjà consommé
par Studio, depuis l'état complet, sous les deux grants cumulés.
La relance ne réinitialise ni la physique ni les crédits. Une
action explicite de l'utilisateur possède son propre cycle de vie.

Écarter un second pilote et le remplacement de la pose par une
projection sur le guide. Les bancs injectent une impulsion bornée
dans le même hôte et vérifient le reçu avant tout changement de
propriétaire. L'inspecteur expose les décisions du parcours.
[Detour, correction locale](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, issue physique](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, réconciliation](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### Critères de fin

1. Rejouer en Ground et Volume une perturbation récupérable et
   une perturbation qui exige un arrêt puis un nouveau départ.
2. Vérifier annulation, reçu inconnu, destination modifiée et
   couverture perdue. Seule l'arrivée observée règle la destination.
3. Exercer le même enchaînement sur un trajet régional de développement
   et observer le recalcul vers la destination avec un passage différent.
4. Inspecter les décisions dans Studio et mesurer le travail et la
   résidence des parcours touchés avec les arbres de test existants.

### Prochaine action

La [tranche locale](docs/studio.md#studio-deviation-recovery) couvre
Ground et Volume, annulation, reçu inconnu, autre destination et
couverture manquante. Poursuivre le critère régional. `ForceHost`
refuse actuellement toute commande munie d'une révision régionale.
Identifier comment lier le permis de frontière et son repli à la
transaction de mouvement réelle. Exercer le parcours régional
dans un scénario Studio avec deux passages physiquement distincts,
en réutilisant le raffinement et le recalcul depuis arrêt du noyau.
