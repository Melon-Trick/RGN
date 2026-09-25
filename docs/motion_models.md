# Modèles de mouvement retenus

Les modèles partagent `INavigationMotionModel` : un état, des commandes normalisées,
un environnement, une durée positive et un résultat complet. Véhicule, 6-DoF et
callbacks hôtes utilisent ce contrat en C++, C et Java. L'intégration ne recherche
pas de chemin et ne remplace pas les collisions ou contacts du monde hôte.

## Configuration et utilisation

```cpp
#include <beyond_the_stars/motion/models/motion_model_setup.h>
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>

auto spacecraft = beyond_the_stars::makeSixDofMotionModel([](auto& model) {
    model.mass(1000).maximumThrust(20000).gravityScale(0);
});
beyond_the_stars::NavigationMotionModelRegistry models;
auto id = beyond_the_stars::NavigationMotionModelId::fromName("host.spacecraft");
models.registerModel(id, spacecraft);
auto retained = models.resolve(id);
// retained->step(state, control, environment, seconds);
```

Une configuration C++ invalide renvoie un propriétaire nul. Une exception du
callback de configuration empêche la création. Les constructeurs historiques
acceptant les structures de paramètres restent disponibles.

```java
var dynamics = sdk.motionModels();
try (var spacecraft = dynamics.sixDof(model -> model
        .mass(1000).maximumThrust(20000).gravityScale(0));
     var registry = dynamics.registry()) {
    registry.register(42, spacecraft);
    try (var retained = registry.resolve(42).orElseThrow()) {
        var result = retained.step(state, control, environment, 1f / 60);
        registry.clear(); // retained reste utilisable
    }
}
```

Java expose également les configurations immuables complètes, les fabriques
sans argument utilisant les valeurs natives par défaut et
`dynamics.custom(name, MotionStrategy)`. La stratégie reçoit des valeurs copiées,
sans pointeur natif. Elle peut produire une dynamique hôte différente sans
modifier les contrôleurs ou les algorithmes intégrés. Tous les paramètres des
deux modèles possèdent leurs setters C++/Java et leurs champs C ; le garde-fou
de parité vérifie les sept configurations avoidance/modèles.

L'état utilise position, axes avant/haut, vitesses linéaire et angulaire,
régime moteur et rapport. Les commandes portent throttle, brake, steering,
pitch, yaw, roll et lift dans `[-1, 1]` ; chaque algorithme interprète les
actionneurs pertinents. L'environnement fournit gravité, normale, friction,
densité et état de contact. Les unités sont celles du monde, la seconde et le
radian. Le résultat ajoute accélérations, usage de traction, risque de
retournement et décrochage. Ces indicateurs sont ceux du modèle choisi,
pas une certification physique de navigation.

## ABI et durée de vie

ABI **1.39**, **159 fonctions**, table 64 bits de **1 304 octets**. Les valeurs
`BtsMotionState`, `BtsMotionControl`, `BtsMotionEnvironment` et `BtsMotionStep`
réutilisent les structures historiques `BtsPluginMotion*`, sans changer leur
layout. Les plugins existants et les appels directs utilisent le même adaptateur.

Les 13 fonctions ajoutées couvrent création véhicule/6-DoF/personnalisée,
destruction, intégration, nom et registre (création, destruction, inscription,
retrait, résolution, liste et vidange). Les identifiants sont non nuls,
non réutilisés implicitement, et la liste suit l'ordre unsigned natif.
Un identifiant retiré peut être enregistré à nouveau explicitement.

Le descripteur hôte et son nom sont copiés. Les hooks retain/release sont appairés
et obligatoires pour un `user_data` non nul. Les modèles, inscriptions et handles
résolus retiennent leur propriétaire ; détruire le créateur ou le registre ne
détruit pas un modèle encore résolu. Les hooks ne doivent pas lancer d'exception.
Leur protocole est commun avec les politiques de recherche et de lissage.

Le modèle est stateless et doit permettre des appels concurrents. Ne pas faire
courir la destruction d'un handle contre son utilisation. Java empêche la
fermeture réentrante du modèle emprunté dans son propre callback. Les opérations
composées de registre, notamment taille puis copie des identifiants, doivent être
sérialisées avec les mutations. Les callbacks arbitraires restent coopératifs :
le moteur ne borne pas leurs allocations privées ou leur durée d'exécution.

## Erreurs et compatibilité

L'appel C valide headers, valeurs d'entrée et durée avant le callback, puis
ne publie sa sortie qu'après un résultat complet valide. Un callback refusé,
une exception ou une sortie invalide produit `INTERNAL_ERROR` et laisse la
sortie antérieure intacte. Java conserve la cause d'une exception synchrone,
y compris après résolution du modèle depuis un registre. Un échec ne contamine
pas le prochain appel. L'ancien adaptateur de plugin pouvait retourner un état
vide apparemment valide : il signale désormais l'échec par exception au client
C++, contenue par la frontière C lors d'un appel direct.

Les paramètres infinis des modèles intégrés sont refusés. Une création C avec
paramètres invalides produit `INVALID_ARGUMENT` et un handle nul. Les paramètres
véhicule C empruntent les rapports de boîte uniquement pendant la création,
avec 1 à 1 024 rapports ; le nom hôte contient 1 à 1 024 octets. Les copies de
nom/identifiants trop petites rendent `BUDGET_EXCEEDED` sans copie partielle.
Une résolution ou suppression absente rend `NOT_READY` (Optional vide / false
en Java). Ces limites et retours ne sont pas des modes silencieusement ignorés.

## Consommateurs et périmètre

Le registre de dynamique reste indépendant de `NavigationEngine`, comme dans
l'API C++ existante. L'hôte appelle le modèle puis applique le résultat à son
système physique. Le [runner éditeur](editor_dynamics.md) consomme les modèles
intégrés et le registre retenu : commandes, poses, timeline et rapports partagent
les contrats natifs. Une scène conserve un identifiant et des paramètres, jamais
un callback. Les contacts complets restent non simulés.

Les ports providers/planners et loaders Volume/archives sont livrés. Les runtimes
Surface, résolution et modificateurs sont également exposés : [inventaire](extensibility_audit.md). Contact complet (KIN-001), admission globale (PUB-001), identités
sémantiques (SEM-001) et corps Surface (SURF-001) restent distincts.

Les 38 valeurs physiques par défaut sont définies une fois dans
`config/navigation.schema.json`, puis générées pour C++, C et Java. Les builders
copient ces valeurs ; leur personnalisation ne requiert ni `.build()` ni `.link()`.
Les constantes géométriques d'identité restent des invariants locaux.
Les modèles C++ intégrés refusent aussi les entrées invalides par
`std::invalid_argument` et les sorties non finies par `std::runtime_error`.

La validité des paramètres possédés est calculée à la construction et suit les
copies/affectations. Le déplacement d'un véhicule invalide explicitement sa source.
Cela évite de parcourir la boîte de vitesses à chaque pas, tout en conservant la
validation des entrées et sorties de chaque intégration.

Le [pilotage partagé](motion_driver.md), exposé depuis l’ABI 1.92, transforme une
vitesse cible en actionneurs par recherche bornée. Studio utilise cette même
implémentation ; le host conserve la validation des contacts et réservations.
