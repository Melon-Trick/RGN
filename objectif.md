# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27b — Regard anticipé selon le passage

### Contexte et exigences

U23 distingue le regard, les commandes directionnelles et
le mouvement effectivement observé. T27a qualifie les entrées
planaires en Studio, y compris le regard latéral tant que
les touches peuvent réaliser la direction demandée. Il faut
maintenant choisir où regarder avant un passage exigeant,
sans contraindre systématiquement le regard sur les portions
simples. Le saut de démonstration est une description hôte.
Voir le [contrat U23](docs/navigation.md#player-input-and-gaze)
et le [banc d'entrées](docs/studio.md#player-directional-input).

### P01 — Composer le regard depuis les repères hôtes

Comparer un verrouillage de la vue sur la vitesse, un horizon
fixe sur le guide et la sélection de repères selon l'approche.
Privilégier les repères hôtes associés aux phases préparées.
Un passage peut fournir ses marges de déclenchement et ses
cibles d'appel et de réception, sans déduire la difficulté
d'un nom de mouvement. Quand ces marges ne sont pas engagées,
laisser la consigne de regard libre. Le profil fournit les
seuils, les limites de rotation et l'horizon de consultation.
La consigne de caméra reste distincte de son orientation
observée et du contrôle du corps. Examiner les repères et
l'observation dans le même cadre de révision avant de s'en servir.

Matthis et al. observent une adaptation du regard à la difficulté
du terrain. Patla et Vickers étudient le regard avant les appuis
imposés. Diaz et al. distinguent les informations utiles à
différents instants de l'approche d'un obstacle. Ces résultats
motivent les repères et leur anticipation. Les seuils du jeu
et leur comportement seront qualifiés dans Studio.
[Matthis et al., terrain naturel](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/) ·
[Patla et Vickers, placement du pied](https://doi.org/10.1007/s00221-002-1246-y) ·
[Diaz et al., approche d'un obstacle](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0192044)

### Critères de fin

1. Qualifier un déplacement simple où une autre cible peut
   garder la priorité de regard.
2. Exercer une approche et une réception exigeantes dans
   un trajet Studio observé, avec des repères hôtes et
   une consigne qui tient compte du temps disponible.
3. Vérifier les limites de rotation, la perte des données
   et le retrait d'un repère lors d'une interruption ou
   d'un changement du guide, sous travail borné.
4. Documenter les limites du modèle et l'intégration
   nécessaire pour le joueur Minecraft.

### Prochaine action

Identifier où les phases et jonctions préparées sont
observables dans le parcours mixte Studio, puis choisir
le point de composition qui expose les repères à la caméra.
