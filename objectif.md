# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T38 — Reprendre un parcours coordonné après un écart observé

### Contexte et exigences

Le conducteur Studio partage ses créneaux entre
[Ground](docs/studio.md#coordinated-ground-desktop) et
[Volume](docs/studio.md#coordinated-volume-desktop). Il peut drainer
un créneau nominal jusqu'au repos. La
[reprise solo](docs/studio.md#studio-deviation-recovery) part de l'état
arrêté confirmé et conserve l'intention sous les grants restants.
U02, U06 et U07 demandent une reprise cohérente sous autorité physique
et en présence d'un pair. Il faut rendre la reprise coordonnée possible
quand les états réels divergent du prochain créneau.

### P01 — Réutiliser la frontière d'arrêt et reconstruire l'admission

Comparer un raccord local sous une admission fraîche à une nouvelle
recherche après arrêt. Le premier exige une couverture du mouvement
proposé et du pair pendant tout le raccord. La première qualification
privilégie la seconde option aux frontières au repos. Elle rend explicites
les états qui autorisent une reprise et ceux qui exigent encore un repli.
Pour une observation en mouvement, auditer les replis de ForceGroup.
Un reçu inconnu conserve son propriétaire. La reprise attend un état
arrêté commun et vérifiable avant de reprendre les deux buts sous les
crédits restants. Préparer la séparation avec le calendrier existant et
ne publier qu'après validation contre les observations courantes.

Detour borne le raccord local par les données atteignables. Hönig et
al. distinguent l'avancement réellement confirmé des horaires nominaux.
D* Lite motive le recalcul depuis un départ modifié. Ces travaux guident
les frontières de la composition. Les modèles continus, les reçus et
les contraintes d'appui restent validés par RGN et son hôte.
[Detour](https://recastnav.com/classdtPathCorridor.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Koenig et Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

### Critères de fin

1. Après un préfixe exécuté, observer un écart et reprendre vers les deux
   buts depuis les poses réelles, avec un temps monotone et des corps séparés.
2. Vérifier l'interruption pendant un reçu en attente, l'annulation de
   l'intention et un refus visible si le départ ou la séparation ne peut
   plus être validé.
3. Mesurer les crédits cumulés et la résidence de la reprise. Rejouer les
   cas directs Ground et Volume avec le même conducteur.

### Prochaine action

Auditer les frontières entre `CoordinatedJourney`, `ForceGroup` et la
reprise solo. Identifier le point de réception commun qui peut renouveler
les routes sans modifier les poses ni la propriété. Construire le banc de
déviation à partir d'une observation réelle de l'hôte de forces.
