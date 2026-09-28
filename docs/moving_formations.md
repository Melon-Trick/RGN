# Formations mobiles : trajectoires synchronisées

`buildMovingFormation` prépare le déplacement réel d’un groupe sur une ligne
guide. Les identités suivent l’ordre d’entrée pendant tout le déplacement.
`reserveMovingFormation` prépare le même résultat puis publie tous les horaires
avec `NavigationReservations::reserveAll`. Un refus conserve la table entière.

Chaque membre fournit ses capacités, son observation et sa contrainte de terrain
retenue. Le rayon supplémentaire demandé à la contrainte est indépendant du rayon
de réservation : Ground peut déjà avoir intégré le gabarit dans son inset.
Le domaine de la contrainte doit être autorisé par le profil de l’agent.

```cpp
auto settings = NavigationMovingFormationSettings{}
    .behavior(NavigationMovingFormationMode::adaptive)
    .layout(NavigationFormationSettings{}.layout(NavigationFormationShape::line)
        .separation(2.4F))
    .anticipation(6).probe(6, .01F)
    .timing(NavigationMotionScheduleSettings{}.step(1.F / 30.F).steps(20000));
auto result = reserveMovingFormation(table, revision, members, guide, settings);
```

Les sondes latérales certifient des segments entiers sur chaque terrain
individuel. La largeur retenue est la largeur symétrique disponible dans la
portée configurée ; elle ne prétend pas mesurer le maximum global du passage.
Le mode `rigid` conserve la disposition configurée et refuse les restrictions.
Le mode `adaptive` réutilise le générateur de dispositions existant : il réduit
la largeur à l’avance et attend que l’arrière de la colonne soit dégagé avant
de s’élargir. Les balayages des trajectoires restent obligatoires même lorsque
les deux dispositions extrêmes sont accessibles.

Un `MovementController` commun pilote la progression normalisée. Ses limites
sont réduites selon les déplacements et capacités individuelles. La prévision
native conserve l’accélération, le freinage et le jerk ; chaque déplacement
reprojeté est ensuite contrôlé à nouveau sur le terrain et face aux limites
exactes de l’agent. Les points guides colinéaires compatibles sont regroupés
dans une prévision continue. Le résultat expose le nombre de ces prévisions
dans `legs`, les temps de passage des frames et les horaires complets.

Les modes, réglages, diagnostics et trajectoires passent par le C et Java,
sans algorithme Java. Le résultat C est un handle immuable alloué avant la
publication ; les copies refusent les plages invalides sans sortie partielle.
Le résultat Java copie les listes et emprunte ensemble les contraintes et
la table pendant l’appel natif.

```java
var result = reservations.movingFormation(revision, agents, guide,
    setup -> setup.behavior(MovingFormationMode.ADAPTIVE)
        .layout(layout -> layout.shape(FormationShape.LINE).spacing(2.4f))
        .anticipation(6).probe(6, .01f)
        .timing(timing -> timing.step(1f / 30f).steps(20000)));
```

## Portée du premier contrat

Les observations commencent au repos. Les actions, modèles dynamiques et
profils qui interdisent le déplacement latéral ne sont pas exécutés par cette
famille. Les changements de direction ou de forme non colinéaires comportent
encore un arrêt contrôlé ; le suivi fluide de courbe reste à compléter.
Le terrain doit permettre les frames et les places choisies : le service ne
projette pas automatiquement les places sur une surface courbe.

Les réservations vérifient continuellement la séparation et les agents
extérieurs au groupe. Une route occupée est refusée ; cette opération ne
recherche pas une autre ligne guide. L’exécution hôte doit suivre les horaires,
contrôler ses déplacements réels et reconstruire après une modification du
monde. Engine et Studio ne consomment pas encore automatiquement ce nouveau
résultat ; leur fonction historique `navigateFormation` garde son rôle
d’affectation de places finales.

Les limites `maximumFrames`, `maximumChecks` et `maximumSteps` bornent le
travail. Elles ne constituent pas encore une imputation complète des
allocations au budget partagé. La parité de `QueryControl` en C/Java et cette
admission mémoire restent à compléter avant de revendiquer leur couverture.

La régression synthétique `moving-formation` couvre contraction/élargissement
aller-retour, vitesse/accélération/freinage/jerk observés, absence d’arrêt sur
les guides colinéaires, refus rigide, capacités non prises en charge et
publication atomique face à un passage occupé. Ces preuves ne remplacent pas
les trajectoires du corpus externe ni les consommateurs Engine/Studio.
