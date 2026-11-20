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

  Le noyau retient le préfixe commun aux deux chemins lors d'une
  transition. Les états conservés n'ont ni sortie ni nouvelle entrée.
  Seuls les états composés quittés enregistrent leur historique. Une
  feuille terminale imbriquée laisse ses ancêtres traiter les événements.
  L'état initial global doit être à la racine. Une instance expose sa
  feuille active et réserve une seule case pour chaque état composé
  déclarant un historique. Une définition plate évite la table
  hiérarchique.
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

  Une échéance prête passe avant la file externe. Les échéances prêtes
  sont ordonnées par date puis déclaration. Une échéance n'est consommée
  qu'à la publication du pas. Les timers restants d'un ancêtre conservé
  gardent leurs dates. Un vecteur borné par instance retient les seules
  échéances actives et un index mémorise la plus proche. Cela rend
  l'interrogation O(1) et la remise en ordre linéaire dans le nombre
  d'échéances actives. Un tas indexé réduirait certaines mises à jour au
  prix d'une table de positions et d'une annulation plus coûteuse à
  préparer. Le plafond d'échéances actives limite le coût du vecteur.
- Partager les définitions de sous-machines. Déclarer leurs ports d'entrée
  et de sortie, vérifier les schémas des deux côtés et borner le nombre
  d'instances emboîtées et leurs crédits. L'activation et la complétion
  utilisent un pas préparé sous le même crédit que la machine parent.
  Comparer un graphe aplati à une composition d'instances et mesurer la
  mémoire réservée avec plusieurs références à la même définition.
  [W3C SCXML, invocation et résultat](https://www.w3.org/TR/scxml/#invoke) ·
  [BehaviorTree.CPP, ports de sous-arbre](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_06_subtree_ports/) ·
  [Boost Statechart, portées et transitions](https://www.boost.org/doc/libs/latest/libs/statechart/doc/tutorial.html).

  Préparer une chaîne de sous-machines liée à la feuille active. Chaque
  cadre retient sa définition partagée, sa mémoire et son calendrier.
  Le parent déclare les événements transférés, les faits de retour et
  l'événement de fin. Les entrées transférées utilisent le pas en cours.
  Les sorties de fin et la libération du cadre appartiennent à sa
  publication. Un événement de fin réservé peut être traité au pas
  suivant. Les transitions propres au parent peuvent quitter un état qui
  possède une sous-machine et mettre fin à son cadre.
  Étudier une chaîne de cadres itérative sous un quota racine commun pour
  borner la pile, même lorsque plusieurs niveaux partagent les mêmes
  définitions. L'aplatissement du graphe reproduirait les déclarations à
  chaque montage. Une file indépendante par port dupliquerait des
  entrées déjà bornées à la racine.

### Validation et prochaine action

La hiérarchie, l'historique et les échéances sont implémentés.
Sur Windows x64, quatre catégories nouvelles et dix régressions passent.
La sortie de référence à profondeur deux utilise 32 crédits, sans
scratch et avec 384 octets retenus par instance dans sa configuration.
Le pas sans entrée ni échéance prête utilise un crédit. Rejouer les
14 cas sur Linux x64. Implémenter les ports de sous-machine et vérifier
leur composition typée, l'isolement, la fin et la sortie anticipée
sous quotas. L'ensemble de la tranche reste ouvert dans le backlog.
