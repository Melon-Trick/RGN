# Objectif RGN

## Tâche courante — Hiérarchie, historique et minuteries de mission

U25 et U33. Le graphe natif partage ses définitions, ordonne ses transitions
et publie un pas par événement sous quotas. Les [preuves en C++](docs/architecture.md#mission-state-machine)
couvrent la publication logique, les gardes et l'isolement. Cette tranche
ajoute les états composés, la reprise, le temps logique et les sous-machines.
Le [backlog](remaining.md) suit les actions, Robot et Java.

### Contrat et choix

- Compiler un chemin actif hiérarchique avec des liens parents, une limite
  de profondeur et un enfant initial explicite par état composé. Détecter
  les cycles et les références hors du parent au chargement. Examiner
  les transitions du plus spécifique vers ses ancêtres. À chaque niveau,
  conserver priorité, ordre de déclaration et suspension sur indéterminé.
  Un chemin unique suffit à ce lot. Plusieurs régions actives impliqueraient
  une résolution de conflits supplémentaire. Les actions parallèles font
  l'objet du prochain lot.
- Mémoriser l'historique des états composés déclarés, sous quota et dans
  l'instance. La reprise choisit le dernier enfant actif ou le dernier
  descendant selon le mode déclaré. En l'absence d'historique, suivre
  l'enfant initial. Une entrée ordinaire suit aussi l'enfant initial.
  La publication de reprise utilise la même frontière que les faits.
  Une copie complète de l'instance pour chaque entrée multiplierait les
  écritures et la mémoire.
  [Harel, Statecharts](https://www.weizmann.ac.il/math/harel/sites/math.harel/files/users/user50/Statecharts.pdf) ·
  [W3C SCXML, historique et sélection](https://www.w3.org/TR/scxml/#history) ·
  [Boost Statechart, historique](https://www.boost.org/doc/libs/latest/libs/statechart/doc/tutorial.html).
- Les minuteries utilisent la date monotone fournie à la mission. L'entrée
  arme un délai déclaré, la sortie annule les échéances associées. À chaque
  pas, sélectionner une seule échéance ou un événement externe selon une
  règle d'ordre documentée. Une échéance suspendue reste due jusqu'à un pas
  financé ou l'annulation par sortie. Vérifier les additions temporelles et
  réserver la mise à jour avant publication. Une horloge système ou un thread
  de rappel obligerait l'hôte à synchroniser des mutations et rendrait le
  rejeu dépendant du calendrier d'exécution.
  [W3C SCXML, délai et annulation](https://www.w3.org/TR/scxml/#send) ·
  [libuv, échéances ponctuelles](https://docs.libuv.org/en/v1.x/timer.html) ·
  [ROS 2, abstraction du temps](https://design.ros2.org/articles/clock_and_time.html).
- Partager les définitions de sous-machines. Déclarer leurs ports d'entrée
  et de sortie, vérifier les schémas des deux côtés et borner le nombre
  d'instances emboîtées et leurs crédits. L'activation et la complétion
  utilisent un pas préparé sous le même crédit que la machine parent.
  Comparer un graphe aplati à une composition d'instances et mesurer la
  mémoire réservée avec plusieurs références à la même définition.
  [W3C SCXML, invocation et résultat](https://www.w3.org/TR/scxml/#invoke) ·
  [BehaviorTree.CPP, ports de sous-arbre](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_06_subtree_ports/) ·
  [Boost Statechart, portées et transitions](https://www.boost.org/doc/libs/latest/libs/statechart/doc/tutorial.html).

### Validation et prochaine action

Compiler et exercer la hiérarchie d'abord, puis raccorder les délais et les
ports. Mesurer cinq catégories portant sur la validité de la structure,
la sélection enfant/ancêtre et le retour par historique, l'ordre et
l'annulation des délais, la composition typée de deux missions et la
publication sous refus. Rejouer les dix tests des deux lots natifs dont
la tranche dépend. Qualifier le travail et la mémoire sur une profondeur
et un nombre d'échéances fixés par leurs limites publiques.
