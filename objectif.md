# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16j : orienter le corps selon son déplacement

### Contexte et exigences

U06 et le [catalogue utilisateur](docs/edgn/steering.txt) distinguent
FACE_VELOCITY, qui suit la vitesse actuelle, et LOOK_AHEAD, qui suit
une prédiction bornée du déplacement futur. FACE_TARGET et
[CIRCLE_STRAFE](docs/kernel.md#oriented-path-following) fournissent
déjà le calcul de cap, la composition et la validation orientée.
[Plan et Session](docs/kernel.md#owner-oriented-following) sélectionnent
la composition depuis le profil et utilisent le monde courant.

Les deux intentions réutilisent le contrat angulaire, les repères
et les limites du profil. Les hôtes restent propriétaires des
mouvements et de la validation physique. Une vitesse nulle ou
dégénérée ne donne aucune direction de visée par elle-même.

### Travail et critères de fin

1. Auditer le calcul du cap de FACE_TARGET, les observations
   cinématiques et les données de trajectoire disponibles dans
   la politique. Distinguer direction de vitesse observée,
   prédiction bornée de direction et point de suivi du guide.
   Comparer les alternatives en s'appuyant sur S01 (orientation
   et locomotion), S124 (rotation) et S130 (prédiction échantillonnée)
   dans le [catalogue de sources](docs/research/refoundation_sources.md).
   Vérifier les références primaires avant de fixer le contrat.
2. Réutiliser les primitives angulaires communes et les limites
   existantes. Définir le traitement de l'arrêt, de la marche
   arrière, d'une projection nulle et des observations périmées.
   Toute prédiction doit annoncer son horizon, son repère et
   son coût. La validation orientée vérifie le corps entier avant
   toute commande. Garder des fichiers séparés pour les stratégies
   qui apportent un calcul propre.
3. Qualifier trois à cinq catégories ciblées pour chaque tranche,
   dont le changement de cap en mouvement, l'arrêt et la reprise,
   un cas sur support et en volume, les refus d'observation et les
   quotas. Préserver FACE_TARGET et CIRCLE_STRAFE. Mettre à jour
   le catalogue pour les seules intentions démontrées.

### Prochaine action

**D72 — LOOK_AHEAD.** [D71](docs/kernel.md#velocity-facing) qualifie
FACE_VELOCITY, l'arrêt et la reprise depuis l'état observé. LOOK_AHEAD
doit sélectionner une direction issue d'une prédiction fraîche et
bornée du déplacement.

Comparer une observation de prévision fournie par l'hôte, l'évaluation
d'une trajectoire physique préparée et une extrapolation cinématique.
Distinguer le point de suivi, la direction prédite et la vitesse
actuelle. Fixer les unités, l'horizon, les révisions, le quota et
le refus en cas de prévision absente ou périmée avant de modifier
le contrat. Vérifier les sources primaires de prévision et de
contrôle échantillonné mentionnées dans les critères ci-dessus.

Réutiliser la géométrie angulaire et le contrôle continu du corps.
Tester au moins une prévision qui annonce un virage différent de la
vitesse actuelle, le freinage sans direction, le changement de
repère et l'horizon hors limites. Vérifier une réalisation par les
propriétaires existants au sol et en volume et préserver les
régressions directes FACE_TARGET, FACE_VELOCITY et CIRCLE_STRAFE.

Décision D72. La stratégie angulaire consomme un déplacement
prévu depuis l'observation courante, en unités de longueur, avec
un horizon strictement positif en unités de temps. Le plafond
`SteeringPredictionSettings::maximumPredictionTime` borne
l'horizon choisi par l'hôte. Une prévision dépassant le plafond
est refusée car changer sa durée ne permet pas de déduire un
nouveau déplacement. Le repère et l'instant de départ sont ceux
du cap observé. En suivi guidé, la prévision appartient au même
instantané que le corps, sa source et sa version physique.

L'hôte produit cet instantané sous le budget existant. Le noyau
peut l'utiliser avec une prévision issue du modèle physique,
sans retenir de trajectoire ni créer de second moteur.
Une extrapolation à vitesse constante ne distinguerait pas
LOOK_AHEAD de FACE_VELOCITY. Évaluer systématiquement le guide
pourrait utiliser une phase nominale qui ne part plus de l'état
réel. Le déplacement prédit reste distinct du point de suivi.
La stratégie partage le freinage de D71 si le déplacement ou sa
projection est nul. Une prévision manquante, périmée, hors
repère ou hors horizon est refusée.

S01 distingue prévision de position et projection sur le trajet.
S129 illustre l'alternative du point d'anticipation géométrique.
S130 borne les conclusions tirées d'un modèle échantillonné.
S126 motive la validation de toute la trajectoire après résolution
des consignes, même si la direction prévisionnelle est cohérente.

Validation D72. Les cinq nouveaux cas et les trente régressions
directes passent sur Windows et Linux. Les cinq nouveaux cas
passent sous ASan/UBSan. Le format, le nommage des cinq unités
ciblées et les consommateurs du SDK installé passent. Les deux
arcs mesurent un écart radial maximal de 0,138187 unité et un
écart maximal de cap à la vitesse instantanée de 0,619204 rad
sur leurs reçus. Le calcul de référence prend trois crédits
sans allocation temporaire, hors prévision hôte.
