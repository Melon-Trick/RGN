# Formations mobiles : preparation et execution commune

`buildMovingFormation` prepare les trajectoires synchronisees d'un groupe sur une
ligne guide. Les identites restent dans l'ordre d'entree. `reserveMovingFormation`
prepare le meme resultat puis publie tous les horaires atomiquement. Un refus ne
remplace aucune reservation existante.

Chaque membre fournit son profil, une observation initiale au repos, une contrainte
de terrain retenue et ses rayons. Le rayon de degagement du terrain est distinct
du rayon de reservation : Ground peut deja avoir integre le gabarit dans son inset.
`reservationOffset` situe le centre d'occupation par rapport a l'ancre de navigation.
Le domaine de la contrainte doit etre autorise par le profil individuel.

```cpp
auto settings = NavigationMovingFormationSettings{}
    .behavior(NavigationMovingFormationMode::adaptive)
    .execution(NavigationMovingFormationExecution::continuous)
    .layout(NavigationFormationSettings{}.layout(NavigationFormationShape::line)
        .separation(2.4F))
    .anticipation(6).probe(6, .01F)
    .retiming(12, .65F)
    .timing(NavigationMotionScheduleSettings{}.step(1.F / 30.F).steps(20000));
auto result = reserveMovingFormation(table, revision, members, guide, settings, control);
```

## Geometrie, adaptation et dynamique

Les sondes laterales certifient des segments sur chaque terrain individuel. La
largeur mesuree est symetrique et bornee par la portee configuree ; elle n'est pas
un maximum global. `rigid` garde la disposition configuree et refuse un passage
insuffisant. `adaptive` reutilise le generateur de dispositions, contracte avant
une restriction et attend que la queue de la colonne soit degagee pour elargir.
Les transitions et les rayons de chaque membre restent soumis aux balayages.
L'anticipation utilise l'enveloppe des dispositions effectivement générées, dans
les deux sens de déplacement, au lieu d'estimer toute formation par une colonne.

À orientation constante, les transitions proposent des déplacements directs,
par axes, par lots ou par voies longitudinales. Une table immuable sélectionne
ces stratégies derrière `DeformationBuilder`. La certification commune vérifie
les identités, les extrémités exactes, la séparation et le support ; les candidats
ne publient rien. Les changements d'orientation conservent l'interpolation rigide
et la certification physique finale. Un refus n'élargit ni le passage ni le corps.

Les sousphases utilisent une interpolation C2 et une longueur cumulée fondée sur
le déplacement maximal des membres. `ProgressTiming` sépare la géométrie de son
calage temporel. Le contrôle commun retarde localement la progression après un
refus dynamique, sous les quotas existants. L'assemblage initial et la restauration
finale peuvent demander des mouvements successifs ; cela n'implique pas une vitesse
constante ni un temps optimal. Ces mécanismes sont privés : les modes et chaînes
de configuration publics C++/C/Java restent identiques.

`continuous`, mode par defaut, construit le centre avec `NavigationTrajectory` et
ses algorithmes de lissage existants. Le repere suit une rotation rigide ; les
transitions de disposition sont interpolees dans ce repere, sans confondre son
orientation avec la direction physique des corps. Un controleur commun pilote la
progression. Les limites individuelles et tous les segments effectivement emis
sont certifies, puis le service ralentit et recommence dans le quota configure si
la dynamique est refusee. Les guides courbes compatibles ne demandent donc pas un
arret a chaque frame. `restAtKnots` reste un mode explicite pour des transitions
avec repos ; un echec continu ne le selectionne pas silencieusement.

Les horaires retiennent les points emis, les temps de passage des frames, les
largeurs mesurees/selectionnees et les diagnostics. Leur execution compare les
observations a l'etat attendu, verifie les supports et reservations, puis propose
le pas de tout le groupe. Une deviation d'un seul membre refuse le groupe entier.

## C, Java et controles d'execution

Le C transporte les modes, le lissage, les quotas, les offsets et les controles
sans algorithme dans les bindings. Les structures utilisent leur taille de prefixe ;
un ancien prefixe conserve son comportement historique. Le resultat est un handle
retenu immuable, alloue avant publication. Les copies et pas refusent les prefixes
ou plages invalides sans sortie partielle.

```c
RgnExecutionControl control = RGN_EXECUTION_CONTROL_INIT;
control.memory_budget = shared_budget; /* emprunte pour l'appel */
control.cancellation = cancellation;
control.maximum_seconds = 2.0;
RgnMovingFormationSettings settings = RGN_MOVING_FORMATION_SETTINGS_INIT;
settings.execution_mode = RGN_MOVING_FORMATION_EXECUTION_CONTINUOUS;
settings.execution = &control;
RgnMovingFormation* result = NULL;
RgnNavigationStatus status = rgn_navigation_moving_formation_build(
    &settings, members, member_count, guide, guide_count, table, revision, &result);
/* Verifier status puis RgnMovingFormationInfo.status avant execution. */
rgn_navigation_moving_formation_destroy(result);
```

`QueryControl` en C++ et `ExecutionControl` en C/Java partagent annulation,
deadline relative et budget de memoire retenue. L'admission precede les copies
volumineuses du transport, les vecteurs de membres/frames/horaires et les travaux
imputes. Les quotas de frames, verifications, pas et tentatives bornent aussi le
travail. Cela ne mesure pas la memoire de l'hote, de ses callbacks, ni toutes les
allocations internes des autres sous-systemes appeles.

Un budget explicite fourni à un appel de préparation ou de mise à jour prend
priorité sur le budget retenu du programme ou de l'Engine. Sans budget explicite,
le budget retenu sert de repli. Le programme conserve ses allocations sur le
ledger de préparation ; les copies temporaires et les résultats du nouveau pas
sont imputés au ledger de cet appel. Les allocateurs partagés conservent ce
ledger jusqu'à la destruction des buffers, même après fermeture de son handle.
Un quota refusé ne fait pas avancer le curseur et ne publie aucun état de groupe.

```java
var config = MovingFormationConfig.configure(s -> s
    .behavior(MovingFormationMode.ADAPTIVE)
    .execution(MovingFormationExecution.CONTINUOUS)
    .layout(l -> l.shape(FormationShape.LINE).spacing(2.4f))
    .anticipation(6).probe(6, .01f).retiming(12, .65f));
var control = ExecutionControl.defaults().memory(budget).cancellation(token).timeout(2);
try (var program = sdk.prepareMovingFormation(members, guide, config, control)) {
    var timeline = program.snapshot();
    // Apres verification du succes, fournir les observations reelles du groupe.
    var step = program.stepAt(0, states, null, 0, control);
}
```

## Engine et Studio

`NavigationEngine::prepareMovingFormation` / `updateMovingFormation` retiennent un
curseur commun aux routes cinematiques existantes, sans actions. Les mises a jour
individuelles sont bloquees tant que le groupe partage ce programme. Java expose
les memes operations natives avec `NavigationEngine.prepareMovingFormation` et
`updateMovingFormation`. Il faut appliquer ensemble les etats proposes, puis les
fournir comme observations au prochain pas ; un refus conserve le curseur.

Studio possede les controles de mode, courbe, adaptation et quotas, leur
persistance, le rapport et le runner commun. Son execution de groupe consomme le
meme pas natif : elle ne lance pas des profils independants apres reservation.
`navigateFormation` historique conserve sa fonction d'affectation de places
finales et ne remplace pas ce programme de groupe.

## Limites et preuves

Le résultat contient un diagnostic secondaire `restoration` : `attempted`,
`status` et `failure`. Il est partagé par C++, C, Java et le rapport JSON Studio.
Il permet à une implémentation adaptative de distinguer une arrivée contractée
certifiée d'une tentative optionnelle de rétablissement de la disposition finale.
L'absence de tentative vaut `false / success / none` ; il faut lire `attempted`
avant d'interpréter ces statuts. Le résultat principal conserve son propre statut.
La restauration physique utilise le même assemblage certifié que le départ. Un
refus ordinaire de terrain, séparation ou dynamique conserve l'arrivée contractée
et son diagnostic secondaire. Annulation, terrain périmé ou quota dépassé refusent
le programme entier. Le rollback ne restitue jamais les vérifications ou pas déjà
consommés et ne publie aucune réservation partielle.

Les actions discontinues, modeles pilotes et profils imposant leur direction de
face ne sont pas executes par cette famille. Les places ne sont pas projetees
arbitrairement sur une surface courbe. Une route occupee est refusee ; ce service
ne recherche pas une autre ligne guide. Le changement de generation du terrain
ou une deviation exige une nouvelle preparation, pas une correction silencieuse.
La certification d'horaires est conservatrice, notamment lorsque la quantification
des points mondiaux empeche leur retiming ; elle ne remplace pas un controleur de
tracking avec enveloppe d'erreur.

Les tests natifs couvrent courbes continues, rotations, contraction/elargissement,
aller-retour, capacites individuelles, separation et refus atomiques. Les tests
Engine et Studio couvrent l'execution commune, les observations et les reservations.
Le transport C couvre prefixes, annulation, budgets et independance des snapshots ;
Java execute le meme noyau. Le test permanent
`moving_formation_corpus_tests.cpp` ajoute huit replays Recast Dungeon : Ground et
Volume, original et edite, aller et retour. Les etats executes correspondent au
programme commun, avec capacites individuelles, separation, contraction puis
reexpansion ; la courbe libre conserve une vitesse interieure positive. Les
[traces et images retenues](../test/benchmarks/reports/moving-formation-continuous-20260929/)
precisent les configurations et les mesures. Le cas edite utilise une ligne guide
centree explicite ; un ancien guide courbe refuse reste conserve comme
contre-exemple. Les retimings de 31.95 et 49.08 secondes dans le passage edite
restent conservateurs et ne prouvent aucune performance optimale. Les grands
groupes et tiers ont depuis une couverture supplémentaire : huit replays de
8/16 membres sur un passage compatible et deux croisements avec un tiers mobile
réservé passent. Les [mesures et traces](../test/benchmarks/reports/moving-formation-capacity-20260929/README.md)
conservent les corps, les limites individuelles et les échecs de déformation.
Le test `editor-moving-deformation-corpus` couvre désormais huit passages réels
de 1,60 m à 8/16 membres, Ground/Volume, aller/retour, avec la grille finale
restaurée. La capture Volume fine est de 0,15 m ; le refus à 0,30 m reste explicite.
Les [preuves de déformation](../test/benchmarks/reports/moving-deformation-20260929/README.md)
conservent les refus antérieurs, les traces natives et les limites. Les grandes
foules, les combinaisons simultanées avec tiers et les coûts de préparation restent
à élargir avant clôture de PLAN-001.
