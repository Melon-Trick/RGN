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

### P02 — Arrêt groupé depuis une observation plus récente

Le groupe possède déjà une transaction de freinage validée à partir
du snapshot courant. En cas d'impulsion, l'ordre d'interruption du noyau
désigne la dernière observation acquittée, alors que la version hôte
a changé. Authentifier l'ordre contre le reçu existant. Accepter une
version plus récente uniquement pour le premier freinage sous preuve
groupée, au même temps, sous la même révision et la même autorité.
Revalider les versions au moment de publier. Les avances nominales
et les reçus d'arrêt en cours gardent leur appariement exact.

Le conducteur détecte l'écart avant de demander une avance nominale.
Il draine les reçus d'arrêt sous le même grant physique et conserve les
destinations et les budgets de l'intention. Après l'arrêt confirmé, il
retire l'ancien espace de travail avant de reconstruire les routes.
L'annulation interrompt la reprise tout en laissant les reçus se régler.
Ce protocole applique les sources de P01 à la transaction existante.
Continuer le créneau nominal après divergence laisserait sa preuve
initiale dépendre d'un état périmé.

### P03 — Pas de simulation de la démonstration

Le pas de 0,05 s hérité du parcours solo peut produire deux intervalles
binaires distincts entre les horloges locale et absolue. La transaction
de freinage refuse cette différence. Ground et Volume coordonnés
partagent le pas de 0,125 s configuré par Studio. Ce choix conserve
la vérification exacte du temps et permet d'activer la reprise pendant
une édition de profil. Un assouplissement par tolérance demanderait
une preuve conservatrice de couverture des intervalles arrondis.
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[Shewchuk](https://www.cs.cmu.edu/~quake/robust.html) ·
[Ogita, Rump et Oishi](https://epubs.siam.org/doi/10.1137/030601818)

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
