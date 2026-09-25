# Pilotage des modèles physiques

`driveMotionModel` et `MotionModel.drive` choisissent des commandes d'actionneurs
pour suivre une vitesse demandée, puis intègrent un pas avec le modèle fourni.
Studio utilise ce même calcul. Les modèles véhicule, six degrés de liberté et
les modèles personnalisés partagent ce contrat ; aucun type de monde n'est imposé.

Le calcul est sans état interne : fournir l'état physique observé et les commandes
précédentes à chaque appel. Le résultat contient le nouvel état, les actionneurs
choisis et le nombre d'appels au modèle, prévisions comprises. Un échec ne fournit
pas de résultat partiel. Le modèle personnalisé doit être sans état mutable partagé
et sûr pour les appels concurrents ; ses évaluations ne doivent pas déplacer un
objet réel ni déclencher une action de l'application.

```cpp
#include <beyond_the_stars/motion/models/motion_model_setup.h>
using namespace beyond_the_stars;

const auto prediction = driveMotionModel(
    model, observed, previousControls, desiredVelocity, timeStep, environment,
    [](MotionDriverSetup& config) {
        config.horizon(.25F).predictionSteps(4).sweeps(2)
              .orientationWeight(.1).angularVelocityWeight(.02);
    });
// Valider le corps balayé, les contacts et les réservations avant de publier prediction.motion.
```

```java
var prediction = model.drive(observed, previousControls, desiredVelocity,
    timeStep, environment, config -> config
        .horizon(.25f).predictionSteps(4).sweeps(2)
        .orientationWeight(.1).angularVelocityWeight(.02));
```

La recherche effectue des passes par actionneur et traite séparément les deux
signes pour respecter les zones mortes des moteurs et freins. Elle évalue la
vitesse du pas immédiat et l'orientation à l'horizon configuré. Les limites sont
0,01–2 secondes, 1–16 pas de prédiction et 1–4 passes. Les poids doivent être finis
et positifs ou nuls. Le plafond est
`(2 + 63 * sweeps) * (predictionSteps + 1) + 1` appels au modèle par mise à jour.
Les valeurs par défaut viennent du schéma partagé de configuration.

L'ABI 1.92 expose `bts_motion_model_drive`, `BtsMotionDriverSettings` et
`BtsMotionDriverResult`. Les paramètres d'environnement restent explicites ; les
réglages peuvent être nuls côté C pour sélectionner les valeurs par défaut. Les
descripteurs sont vérifiés avant les appels au modèle et la sortie reste intacte
en cas d'erreur.

Dans Studio, les réglages se trouvent dans les propriétés dynamiques de l'agent,
sous **Pilotage**. Les anciennes scènes conservent leurs paramètres ; les deux
poids supplémentaires utilisent leurs valeurs historiques lorsqu'ils sont absents.
Scènes et rapports exportent les réglages effectivement employés.

Ce pilotage ne certifie ni la faisabilité complète d'un trajet, ni les collisions,
ni un horaire réservé à lui seul. Les [prévisions et reprises réservées](driven_motion.md)
consomment désormais ce pilote avec le contrôleur commun (ABI 1.93). Les actionneurs appliquent la physique propre au modèle et
ne constituent pas une conversion universelle vers les touches d'un jeu.
