# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T84 — Lisser les guides mixtes avant l'admission coordonnée

### Contexte et exigences

U18, U19, U21 et U24 demandent des stratégies composables par profil
et un moteur commun aux domaines. Le [lissage T81](docs/studio.md#studio-mixed-smoothing)
préserve les ports d'un guide individuel. Le
[calendrier T80](docs/studio.md#studio-mixed-group-transactions)
admet plusieurs guides physiques et conserve une autorité par corps.
Le lissage n'est actuellement pas disponible sur ce parcours coordonné.

### P01 — Valider le calendrier sur les trajectoires finales

Partager l'identification des ports et les permissions de lissage
entre la préparation individuelle et la préparation du groupe.
Appliquer les chaînes choisies par profil avant de construire le
calendrier. Toute preuve d'espacement, de maintien ou de jonction
doit viser les séquences finales et leurs révisions. Le propriétaire
du calendrier garde les quotas et l'admission atomique. Un refus
de préparation reste observable avant émission des commandes.

Une preuve calculée avant la transformation ne couvre pas un nouveau
balayage entre les mêmes positions. Un lissage dans chaque actionneur
fragmenterait la décision de séparation. Le calendrier peut reporter
des départs ou refuser le lot sous ses limites existantes. Cette
tranche couvre les guides préparés de la scène mixte. La retouche
du suivi pendant un créneau et les groupes régionaux conservent
leurs qualifications propres.
[Ratliff et al., lissage sous contraintes](https://personalrobotics.cs.washington.edu/publications/ratliff2009chomp.pdf) ·
[Hönig et al., calendrier sous contraintes cinématiques](https://ojs.aaai.org/index.php/ICAPS/article/view/13796) ·
[Čáp et al., coordination de trajectoires](https://repository.tudelft.nl/record/uuid%3A4955cbc8-9815-4a88-b52a-2c4eacafd69a)

### Critères de fin

1. Un trajet mixte coordonné adapte un tronçon autorisé avant
   le calendrier et conserve ses ports et leur continuité.
2. Le calendrier et les reçus portent les guides admis et
   chaque corps garde une seule autorité.
3. Un conflit ou un refus de transformation empêche les effets
   d'un calendrier invalide, sous les mêmes crédits.
4. Rejouer les catégories de lissage et de coordination mixte
   directement concernées sur Windows et Linux x64.

### Prochaine action

Suivre les séquences mixtes du planificateur jusqu'au premier
calendrier. Identifier le point d'insertion où la révision lissée
peut remplacer le guide avant toute preuve de séparation.
