# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T40 — Planifier des avances simultanées sous preuve de séparation

### Contexte et exigences

Le calendrier de coordination prévoit aujourd'hui un seul corps mobile
par créneau. ForceGroup sait appliquer plusieurs mouvements au même
instant et vérifier leurs trajectoires continues avant effet. U02 et
U07 demandent une coordination efficace sous quotas. Deux routes qui
peuvent avancer ensemble doivent pouvoir partager un créneau, y compris
quand le plafond de créneaux interdit leur sérialisation.

### P01 — Ajouter une proposition simultanée bornée au calendrier existant

Comparer l'énumération de tous les sous-ensembles à une proposition
groupée explicite, en plus des avances individuelles et du maintien.
La première a jusqu'à 2^G choix pour G corps. Une avance conjointe
bornée peut réduire la durée sur les routes compatibles tout en
gardant un nombre de choix linéaire. Auditer l'encodage des actions,
le décodage d'un chemin copié et l'heuristique. Le maximum des
transitions restantes est une borne admissible quand plusieurs
corps avancent en même temps. Qualifier l'optimalité seulement dans
l'espace de propositions déclaré.

Chaque proposition inclut tous les maintiens et la preuve continue de
séparation. Une nouvelle observation exige la vérification existante
avant publication. Le calendrier et le conducteur gardent leur
propriétaire actuel. Silver motive la coordination espace-temps et
les attentes. Andreychuk et al. motivent le contrôle continu des
conflits. Hönig et al. distinguent le plan du règlement réellement
observé. Le lot reste sur des routes déjà préparées à créneaux communs.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Andreychuk et al.](https://ijcai.org/proceedings/2019/6) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Une avance de tous les parcours encore actifs

Le mode simultané propose un seul créneau supplémentaire où chaque
corps dont la route est inachevée avance d'une phase. Les corps déjà
arrivés tiennent leur pose. Le créneau est omis si moins de deux
corps peuvent avancer. Les avances individuelles et le maintien
conservent leurs identifiants. La nouvelle action est distincte,
vérifiée sur le chemin copié et n'emprunte que les compteurs de
phases déjà détenus par le calendrier.

Ce mode est explicite dans le calendrier et dans Studio. Les
passages régionaux à un seul transfert utilisent le mode sériel.
Les choix restent linéaires et la preuve vérifie tous les corps.
Les références de P01 motivent le maintien, le contrôle continu
et le règlement après observation. L'énumération arbitraire des
sous-groupes et les durées hétérogènes restent ouvertes.

### Critères de fin

1. Les routes compatibles avancent réellement ensemble dans le même
   créneau sous le conducteur Studio. Mesurer les créneaux, le travail
   et la résidence sur une référence sérialisée comparable.
2. Exercer un conflit qui conserve une solution sérialisée, un conflit
   sans solution et une observation ou un budget insuffisant.
3. Valider les actions copiées et l'équivalence du coût A* et Dijkstra
   dans le modèle déclaré. Rejouer les tests Ground, Volume, arrêt
   et reprise directement touchés.

### Prochaine action

Auditer les consommateurs de `CoordinationSlot` et le format des actions
de `CoordinationSchedule`. Préparer une preuve de compatibilité des
mouvements simultanés et un banc où le plafond de créneaux distingue
l'avance groupée de la sérialisation.
