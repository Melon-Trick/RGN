# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T77 — Reprendre sur Paper après un arrêt et une réouverture

### Contexte et exigences

U03, U05, U18 et U21 demandent un parcours physiquement observé,
avec réparation et reprise sur les mêmes propriétaires. [T76](docs/build.md#minecraft-ground-closure-in-motion)
termine à un arrêt hors état canonique. [T73](docs/build.md#binding-observed-stop-resumption)
qualifie déjà le connecteur avec un reçu et une observation de la même
révision. Une réouverture après l'arrêt change la révision de collision.
Le noyau exige aujourd'hui que le reçu d'arrêt porte la même révision
que l'observation qui lance la préparation du connecteur.

### P01 — Rattacher le corps à la révision rouverte avec une preuve fraîche

Auditer le contrat de reprise de la session pour le cas inter-révisions.
L'ancienne autorité doit avoir confirmé son arrêt. Exiger une observation
nouvelle du même corps libre, dont l'état physique complet est identique,
sous une révision plus récente du même monde déjà adoptée par la
planification et publiée comme courante. Pour ce lot, cette transition
doit passer par un connecteur explicite préparé et vérifié dans le nouveau
monde. L'admission doit rester liée à cette nouvelle observation.
Conserver les vérifications des reprises dans la même révision et
les autres consommateurs de la preuve d'arrêt.

Recopier l'ancienne observation sous une autre révision inventerait
une preuve. Relâcher le contrôle de révision pour tous les consommateurs
réduirait leurs garanties sans qualifier leurs mondes. Si le support,
la pose ou le modèle du corps diffèrent, traiter le cas séparément
à partir d'un état confirmé et d'une nouvelle préparation.

### P02 — Exécuter le connecteur et le suffixe dans le banc Paper

Réutiliser la fermeture de T76. Rouvrir après l'arrêt confirmé,
relever le corps réellement immobile sous la nouvelle révision
et copier un chemin canonique du graphe rouvert avec ses actions.
Choisir une action incidente explicite et vérifier le raccord depuis
l'arrêt jusqu'à l'état canonique, puis confirmer l'arrivée physique.
Garder le temps des observations monotone entre les deux autorités
et leur donner des identités et des grants distincts.
[LaValle, planification avec retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord physique d'états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Paper, observation en fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html)

### Critères de fin

1. Qualifier la reprise inter-révisions avec un connecteur validé et
   le refus d'une observation ancienne, modifiée ou sans reçu établi.
2. Vérifier les régressions de reprise dans une même révision et
   d'admission depuis une observation exacte.
3. Sur Paper, confirmer l'arrêt hors état canonique, le raccord et
   l'arrivée avec une nouvelle autorité après la réouverture.
4. Rejouer les cas natifs et Java concernés et le banc Paper ciblé
   sur Windows et Linux x64.

### Prochaine action

Auditer la validation du reçu et du connecteur dans la session et
ajouter un cas de reprise après adoption d'une révision. Ensuite,
raccorder la nouvelle observation et l'horloge du banc Paper.
