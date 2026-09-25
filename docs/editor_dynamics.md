# Modèles dynamiques dans Navigation Studio

L'éditeur et son runner headless consomment les mêmes modèles natifs
`INavigationMotionModel` et le registre `NavigationMotionModelRegistry`.
Les modèles intégrés et leurs paramètres restent ceux de l'[API C++/C/Java](motion_models.md).
Le [pilotage des actionneurs](motion_driver.md) est désormais natif et partagé avec
C++/C/Java (ABI 1.92). Studio compose sa configuration dans ActorDynamics.driver ;
les anciennes clés JSON sont conservées.

Dans la popup d'un agent, **Modèle dynamique** sélectionne cinématique, véhicule,
six degrés de liberté ou identifiant enregistré. Les scènes anciennes gardent
leur exécuteur cinématique. Tous les paramètres du modèle, du milieu, les axes
initiaux et les limites du pilotage sont enregistrés. Les callbacks ne le sont jamais.
Un identifiant personnalisé se résout dans le registre fourni au `Runner` ; une
référence retenue accompagne le run, même après désinscription. Le même registre
est transmis aux jobs GUI. Le binaire autonome refuse les identifiants pour lesquels
aucun hôte n'a enregistré de modèle.

```cpp
auto models = std::make_shared<NavigationMotionModelRegistry>();
models->registerModel(NavigationMotionModelId::fromName("host.hovercraft"), myModel);
bts_editor::Runner runner(models);
document.actors[0].dynamics.kind = bts_editor::DynamicsKind::registered;
document.actors[0].dynamics.modelName = "host.hovercraft";
runner.rebuild(document);
```

## Exécution

Le contrôleur produit sa commande depuis la pose, la vitesse, l'accélération et
les axes observés. ORCA fournit une vitesse cible. Le pilote ajuste les sept
commandes normalisées (gaz, frein, direction, tangage, lacet, roulis, portance)
en évaluant le modèle natif stateless. Il cherche la vitesse de ce pas, avec
une prédiction d'orientation et un amortissement angulaire. Les deux signes d'une
commande sont explorés séparément pour respecter les zones mortes des actuateurs.
Des sondes locales et saturées traitent aussi les petites commandes de freinage.

Le nombre maximal d'appels au modèle par agent/pas est
`(2 + 63 * sweeps) * (predictionSteps + 1) + 1`, soit 641 avec les réglages initiaux.
Les paramètres sont bornés (1–4 itérations, 1–16 pas, horizon de 0,01–2 s).
Le rapport et la chronologie donnent le nombre réellement évalué. Cette recherche
locale bornée ne garantit ni l'optimum ni la faisabilité dynamique d'un trajet.

La pose publiée vient d'un véritable `model.step` à 1/60 s. Avant publication de
**toutes** les poses, le runner vérifie le support retenu et les balayages des
corps contre le terrain et les autres acteurs. Une exception, un résultat invalide,
une sortie du support ou une collision arrête le run avec son code d'échec.
Les rails et arcs d'action ne sont pas imposés à un véhicule ou aéronef : ce cas
renvoie `dynamics_action_unsupported`. Donner une capacité de saut/escalade à un
agent n'interdit pas les trajets ordinaires qui ne l'emploient pas.

L'arrivée attend une vitesse linéaire ≤ 0,001 m/s et angulaire ≤ 0,001 rad/s.
Le parking applique alors le maintien immobile de l'hôte. Il ne représente pas
une impulsion de contact calculée par un solveur physique.

## Inspection et limites

L'onglet **Dynamique** de **Chronologie** affiche les commandes, la vitesse,
les évaluations, l'adhérence, le risque de basculement et le décrochage de l'image
sélectionnée. Le calque **Axes dynamiques** montre l'avant en cyan et le haut en
orange, à l'échelle du corps. Les captures historiques possèdent leurs valeurs.
Les corps visibles et balayés restent verticaux ; les axes montrent l'orientation
du modèle sans prétendre que le gabarit de collision a tourné.

Les exports contiennent les paramètres, le nom du modèle, son état complet,
les commandes et les propositions rejetées. `physics=motion_models_only`
distingue l'intégration des forces d'une simulation des contacts. Le verdict global
reste non certifié physiquement. Le Jolt du runner effectue des balayages ; il ne
résout pas encore les réactions de contact ou l'adhérence au relief. Le milieu est
une configuration par agent, pas une mesure du contact sous ses roues.

ORCA utilise encore sa propre vitesse calculée comme prédiction du voisin ; la
pose corrigée par le modèle lui est retransmise. La latence d'actionnement peut
donc rendre sa vitesse cible irréalisable. Les balayages refusent alors un pas
bloqué ; ils ne garantissent pas une conduite fluide ni un évitement dynamique
complet. Cette limite et les contacts restent **KIN-001**, indépendamment de
l'unification des contrats et du transport C++/C/Java.

## Validation

`beyond-the-stars.editor-dynamics` couvre véhicules aller/retour, déplacement
vertical 6-DoF aller/retour, commandes faibles, égalité de la pose publiée avec
le modèle natif, modèle personnalisé, rétention après désinscription, build GUI,
persistance, scène historique, modèle absent/invalide, collision multi-acteurs
et refus d'un saut de la carte existante `jump-ravine`.
Les routes de vol vertical utilisent une configuration de portance sans couple,
gravité ni fluide ; elles ne représentent pas un avion complet.
La campagne historique Recast/cartes reste indépendante de ces nouveaux cas.
