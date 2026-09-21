# Lissage hôte — ABI 1.38

`SmoothingStrategy` propose les points privés de fitting. Le même orchestrateur
vérifie la proposition, ajuste la courbe, contrôle les collisions et publie le
résultat. Les adaptations Ground/Volume et les contraintes hôtes conservent leur
oracle. Ajouter un optimiseur ne recopie pas cette certification.

Le contrat public est dans
`motion/trajectory/smoothing_strategy.h`. Le header interne `smoothing.h` contient
l'optimiseur comfort intégré ; il ne fait pas partie du SDK public.

## C++ et Java

Une stratégie reçoit tous les points initiaux et peut déplacer les points
intérieurs. Exemple volontairement simple : rapprocher chaque point intérieur
du milieu de ses voisins, en bornant son déplacement.

```cpp
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>
#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>

using namespace beyond_the_stars;
SmoothingSettings smoothing;
smoothing.strategy = std::make_shared<const SmoothingStrategy>(
    [](const SmoothingContext& context, std::span<Vec3> output) {
        for (std::size_t i = 1; i + 1 < output.size(); ++i) {
            auto delta = (context.source[i - 1] + context.source[i + 1]) * .5F
                         - context.source[i];
            const float limit = context.settings.maximumKnotOffset;
            if (delta.length() > limit)
                delta = delta.normalized() * limit;
            output[i] = context.source[i] + delta;
        }
        return true;
    });
```

Le builder C++ `SmoothingSetup::strategy` accepte directement cette fonction.
`NavigationTrajectory::build` et les plans d'agents utilisent la même configuration.

En Java, une stratégie retourne une liste de même taille. Le contexte contient
une copie immutable des points, leur repère implicite de contrainte, le rayon et
les préférences. Cette stratégie d'identité montre le branchement minimal :

```java
try (var agent = engine.agent(a -> a.flight().smoothing(s -> s
        .mode(SmoothingMode.ROUNDED)
        .strategy(context -> context.source())))) {
    agent.navigate(start, goal);
}
```

Importer `fr.vriege.beyondthestar.navigation.trajectory.SmoothingMode`.
Pour les appels directs, `SmoothingConfig.defaults().withStrategy(callback)`
fonctionne avec `NavigationVolume.createTrajectory` et
`MovementController.setTrajectory`. `withStrategy(null)` restaure l'optimiseur
intégré. Les constructeurs et appels historiques sont conservés.

## Contrat et limites

- Une invocation par construction ou retarget ; nombre et ordre des points
  conservés. Départ et arrivée restent exactement ceux du trajet source.
- Chaque déplacement intérieur est fini et borné par `maximumKnotOffset`.
  La proposition doit rester dans la contrainte et ses segments doivent être
  autorisés. Le fitter certifie ensuite la courbe entière avec son oracle.
- Le chemin source, ses liens et ses actions sont conservés. Les actions sont
  scindées avant fitting ; le callback ne peut pas inventer un saut ou un TP.
- Une stratégie personnalisée remplace l'optimisation des points, pas le fitter
  ni l'oracle. `linear` conserve des spans linéaires ; `rounded` et `comfort`
  utilisent le fitter Hermite. Le comparatif comfort intégré et ses réparations
  de points ne remplacent pas silencieusement la proposition hôte. Les tangentes
  peuvent encore être réduites pour satisfaire la certification.
- Un refus, une exception ou une proposition invalide donne
  `customSmoothingFailed` / `CUSTOM_SMOOTHING_FAILED`. Aucun morceau de courbe
  n'est publié. Un retarget échoué conserve atomiquement la trajectoire précédente.
  Un plan d'agent garde sa politique historique de repli discret et expose ce
  diagnostic ; le diagnostic ne doit pas être assimilé à une courbe certifiée.
- Le nombre de points est borné par `maximumSamples` avant l'appel. Les buffers
  d'adaptation restent proportionnels à ce nombre. `iterations` décrit le budget
  de l'optimiseur intégré et est transmis au callback ; le moteur ne peut pas
  interrompre un callback hôte bloqué ou limiter ses allocations privées.
- Le callback est partagé et doit supporter les appels concurrents. Il ne doit
  pas modifier le monde ni réentrer la navigation. La révision de contrainte est
  revérifiée avant publication. La configuration et les captures sont conservées
  par la trajectoire pour ses retargets et par l'agent pour ses futurs plans.

Le point d'extension déplace les points existants ; il ne fournit pas une ABI
pour remplacer l'interpolation, ajouter des points ou substituer un certificat
de collision hôte. Les contraintes corporelles Surface encore ouvertes dans
SURF-001 ne deviennent pas disponibles grâce à cette stratégie.

## ABI et ownership

La table C compte **146 fonctions**, 1 200 octets sur 64 bits. Les quatre ajouts :
`bts_smoothing_strategy_create`, `bts_smoothing_strategy_destroy`,
`bts_navigation_trajectory_create_custom` et
`bts_movement_controller_set_trajectory_custom`.

`BtsSmoothingStrategySettings` fait 40 octets ; son contexte emprunté fait 80.
Le callback écrit dans un tableau de `knot_count` positions initialisées depuis
le chemin. Il ne conserve aucun pointeur emprunté après son retour. `retain` et
`release` sont appariés et requis pour un `user_data` non nul ; aucune exception
ne traverse le C. Détruire le handle initial laisse vivants les propriétaires
natifs qui l'ont retenu.

`BtsMovementControllerSettings.custom_smoothing` est un appendice optionnel à
l'offset 144 : taille totale 152 octets. Le préfixe historique de 144 octets
ignore cet appendice ; un appendice tronqué est refusé. Les structures embarquées
`BtsMotionPlanSettings` et `BtsSmoothingSettings` gardent leurs tailles et offsets.
Les appels directs configurés antérieurs délèguent au même chemin avec un handle nul.

Java partage désormais le registre de rétention avec les politiques de recherche.
Les stubs FFM vivent jusqu'à la fin du processus ; seules les captures actives
restent dans le registre. Les exceptions synchrones conservent leur cause Java.
Les échecs d'un callback d'agent apparaissent dans les diagnostics de son plan.

## Éditeur, scènes et suivi

Les trois modes intégrés restent dans les contrôles et les scènes. L'éditeur
n'est pas un chargeur de fonctions C++/Java : enregistrer une scène contenant une
stratégie hôte est explicitement refusé avant écriture ; charger un champ
`strategy` non nul est refusé. Le runner utilise les plans et courbes natifs,
sans seconde implémentation du lissage dans le rendu.

[Preuves et image native](../test/benchmarks/reports/smoothing-strategy-20260917/README.md).
Les ports providers/planners, modèles, loaders et archives sont maintenant
livrés : [inventaire courant](extensibility_audit.md). Cette extension de points
ne certifie pas une physique complète.


## Marge aux bords du mode comfort

La marge préférée reste une préférence, pas un rayon corporel supplémentaire.
Ground mesure l'espace latéral dans le corridor déjà érodé ; Volume mesure la
clearance 3D après soustraction du rayon. Un endpoint Ground sur la frontière
peut être quitté par un court segment droit certifié avant l'arrondi intérieur.
Le fitter natif ajoute au plus deux points privés sous budget, sans changer le
chemin source ni les endpoints. Cette adaptation concerne l'optimiseur intégré ;
les propositions des stratégies hôtes conservent leur contrat existant.
[Avant/après et validation](../test/benchmarks/reports/edge-comfort-20260921/README.md).
