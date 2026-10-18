# Prévisions ordinaires compactes — 18/19 octobre 2026

Les catalogues Engine et Studio produisent directement leurs prévisions de
contrôleurs ordinaires en records privés de20octets. Sur le cas périmétrique
à seize, la préparation mesurée passe de2838080à2583488octets (−8,97%). Les
horaires, points logiques, observations et arrivées restent identiques. Les
quatre comparatifs réels et les benchmarks modifiés passent les gardes conservés.
Ce lot livre un gain de préparation mémoire ; aucun gain CPU global ou pic RSS
réduit n'est revendiqué. PLAN-001, ARCH-001 et PUB-001 restent partiels.

## Contrats et architecture

`PackedReservationPoint` garde les trois float et les deux mots du double par
`bit_cast`. Pas d'arithmétique, interpolation, suppression de points, temps
reconstruit ou accès double non aligné. Le format mémoire natif n'est pas un
protocole portable. `ReservationPointReadView` adapte les stockages brut/compact
par valeur, sans allocation ni pointeur contigu promis. Les vues de prévisions
empruntent les métadonnées ; les propriétaires et leurs buffers restent stables.

`MotionForecast` et `PreparedMotionForecast` appartiennent aux réservations.
La fabrique ordinaire partage `forecastMotionInto` et `rolloutMotion` avec le
résultat public brut. Validation, départs, identité physique, capture, recherche
et matérialisation consomment les mêmes contrats de lecture. Aucune copie de
solveur, branche de scène ou nouvelle stratégie de recherche. Les modèles
pilotés et actions gardent leurs résultats bruts existants sans seconde copie ;
leur admission préalable complète reste à traiter sous PUB-001. Les résultats
publics C++/C/Java et les horaires exécutés conservent leur représentation brute.

Les buffers ordinaires et métadonnées des catalogues utilisent le PMR admis
local/partagé. `AdmissionPeakMemoryResource` compose le contrat PMR : après une
allocation réussie, avant retour au conteneur, il observe le ledger avec les
deux générations encore vivantes. Une allocation refusée ne gonfle pas le pic.
Les ressources et leases manuels précèdent leurs payloads dans l'ordre de
déclaration et leur survivent à la destruction, y compris sur retour anticipé.

Codec/lecture/adaptation O(1) en temps et espace ; ajout amorti O(1), croissance
O(N) en travail de records et stockage ancien/nouveau, pour N points retenus.
L'observation ajoute O(1) sans allocation. Coûts de l'allocateur, contention,
réclamation, callbacks et destruction restent distincts. Les commentaires
d'implémentation portent ces contrats. La réduction est une constante mémoire,
sans changement asymptotique des prévisions ni des collisions.

Layouts Clang22 Linux x64 : record brut24/compact20 ; vue16→24 ; index56→64 ;
cache32 inchangé ; ressource générique56 inchangée ; observateur32 sur pile ;
prévision136, propriétaire préparé256, vue préparée72, plage32, catalogue56.
Schéma, défauts, quotas logiques, ABI publique et identités C/Java inchangés.

## Cinq catégories de preuves

1. **Primitives et admission.** Fixture permanente :2054tuples de bits, dont
   NaN, subnormaux et zéros signés ; déplacement sans copie ; cinq plafonds de
   croissance, pics20/60/120 et panne amont injectée ; six comparaisons de vrais
   forecasts bruts/compacts par échelle et freinage ; contacts décalés/maintenus.
   Les24contre-exemples de frontière après délai et contrats de capture/paires
   restent exécutés. ASan+UBSan et Memcheck ciblés passent, quatre arrondis,
   graduel et FTZ/DAZ, flags FP conservés par la copie des primitives. Les headers
   nouveaux sont instrumentés ; les maths/ledger natifs liés sont la référence
   inchangée. Ce n'est pas une instrumentation complète du nouveau forecaster.
2. **Consommateurs et frontières.** Première campagne105contrats Windows et105
   Linux, FFM/publication ; puis29consommateurs après correction de l'ordre des
   leases ; enfin31par plateforme et FFM/publication après réparation de la
   ressource. Identités de sources distinguées dans `qualification.json`.
   Recast/corpus édités et consommateurs historiques sont conservés dans les
   scopes archivés. Cinq implémentations comparées avec leur parent et fixtures
   passent la revue Clang22 ciblée. Gardes de packages/configuration passent.
   Desktop Windows compilé, Linux headless ; aucune qualification GUI globale,
   campagne globale actuelle ou propreté lint transversale annoncée.
3. **Replays natifs.** Par plateforme :18scènes Ground, neuf admises et96arrivées
   sûres ;27rapports comparés hors chronométrage, zéros signés compris ; seuls
   `preparation_bytes` et `search_bytes` changent, chaque différence auditée.
   Auditeur natif historique inchangé :82296contrôles de tubes par plateforme.
   Huit catalogues bornés/192arrivées sûres par plateforme consomment leurs
   plafonds originaux1s/64Mio/facteur1,25 ; recherche dans le plafond.
4. **Ressources et performances.**21entrées de benchmarks :19exécutables
   identiques par SHA-256 réutilisent leurs preuves datées ; navigation-engine
   et avoidance sont remesurés, contrats absolus et comparatifs passants.
   Chaque référence est reliée à l'identique avec les mêmes objets/dépendances
   avant le candidat. Quatre préparations réelles passent durée native et durée
   complète du processus, huit tours et contrôles symétriques de référence.
   Aucun garde ou seuil relâché. Détails ci-dessous.
5. **Profils et inspection.** Quatre captures499Hz `cpu-clock:u`, DWARF64K,
   GCC13 Release/FlameGraph figé : préparation périmétrique16, exécution complète,
   refus grille16/64. Aucun symbole inconnu ni perte signalée ; tous les faits
   natifs hors chronométrage restent identiques entre ordinaire et profilé.
   Quatre flammes et figure native inspectées. Traces pliées, SVG et PNG archivés.

## Mesures et refus conservés

| Cas Windows, configuration d'origine | Préparation avant/après (octets) | Recherche avant/après (octets) |
| --- | ---: | ---: |
| Grille8, succès | 1419744 / 1292448 | 4308800 / 4309056 |
| Périmètre16, succès | 2838080 / 2583488 | 8215600 / 8216112 |
| Grille16, refus conservé | 2839104 / 2584512 | 8039292 / 8039804 |
| Grille64, refus de préparation | ancien compteur0 / 3777408 | 0 / 0 |

La recherche ajoute exactement huit octets par index retenu : +256pour32routes,
+512pour64. Les anciens compteurs nuls lors des retours précoces ne mesuraient
pas une consommation nulle ; le nouvel observateur retient le pic partiel.
Ces valeurs ne constituent pas une mesure du RSS global. Les27rapports de
chaque plateforme conservent tous les autres faits hors temps.

| Comparatif Linux, mêmes scènes/plafonds | Catalogue natif avant/après (ms) | Écart |
| --- | ---: | ---: |
| Grille8 | 389,215 / 382,895 | −1,62% |
| Périmètre16 | 807,718 / 821,835 | +1,75% |
| Grille16, refus | 821,853 / 812,805 | −1,10% |
| Grille64, refus | 980,478 / 958,901 | −2,20% |

`catalog_ms` est une durée native écoulée ; le second garde mesure le processus
entier. Tous deux et les contrôles de stabilité passent la politique existante
(10% ou5ms). Chaque exécution mesurée reproduit ses faits complets, compteurs
mémoire inclus, contre son rapport audité et vérifié par SHA-256. Les deux
champs mémoire audités sont ensuite retirés du seul tag comparé entre rôles ;
aucun nouveau changement mémoire n'est admis pendant la mesure.

La première tentative augmentait la ressource générique56→64octets et
`publication_allocated_bytes`454320→454560 : garde refusé, sources/mesures
conservées sous `validation/publication-resource-first`. La ressource est
restaurée à l'identique ; l'observateur est composé uniquement dans les catalogues.
Une exécution réelle de publication confirme454320octets, même si ce benchmark
est redevenu identique au parent. L'échec ultérieur du pilote de mesure absent
est conservé sous `validation/catalogue-controls-driver-first` ; seuls les
contrôles manquants et profils ont été repris après réparation de la recette.

Les flammes attribuent82,99/83,14/87,27% inclusifs à `buildMotionForecast` sur
les trois préparations16périmètre/16grille/64grille. `sampleSpanAtDistance`
représente31,72/37,64/40,40% inclusifs,15,63/16,17/17,78% en feuille. Les
pourcentages inclusifs se recouvrent ; zéro sur un nom inline ne prouve pas un
coût nul. Le premier résumé cherchait l'ancien nom de forecast : la requête est
corrigée depuis les mêmes traces, sans nouvelle mesure ; résumé initial conservé.
Ces profils orientent la suite vers l'échantillonnage partagé du contrôleur,
sans établir à eux seuls une accélération possible.

![Trajets et vitesses natifs](ground16.png)

Bande = horaire initial alloué, ligne = mouvement exécuté, rond = départ,
étoile = arrivée. Largeur illustrative, sans représenter le tube de sécurité.
« Recalage » à t=0 est l'allocation initiale. Prévisions ordinaires compactes,
plafonds d'origine ; axes spatiaux à la même échelle.

## Limites et prochaine action

Les trois grilles16 atteignent encore1Mcontrôles. Les trois périmètres64
échouent au placement ; les trois grilles64 s'arrêtent après80/83/87routes,
avant recherche. Leur compteur partiel reste sous64Mio : ne pas conclure à une
simple saturation mémoire. La limite65536points logiques et son clamp de
prévision sont une hypothèse à confirmer par trace, sans réinterpréter ce quota.
`recipes/remaining-admission-diagnosis.json` conserve les neuf rapports/caps.

Après intégration : mesurer le coût de l'échantillonnage des trajectoires dans
son propriétaire partagé, puis établir précisément le refus de préparation64.
Préserver tous les points, ancres, observations, quotas et refus. Modèles/actions,
mémoire transversale, corps mixtes/inclinés, physique hôte et audit global restent
ouverts. Les huit grands optimums CBS exacts restent non résolus et hors critères
[acceptés](../../../../docs/cbs_delivery_scope.md). `remaining` reste108cochées /
104ouvertes ; aucun point global n'est clos par cette seule optimisation.

`validation.tar.xz` contient1811membres,11816980octets, SHA-256
`434948ab00825cfdebe6ca58c0c051e7113629459f75dff6c35c5963d30bc837`.
Chaque membre est vérifié après réouverture contre `manifest.json`. Sources,
recettes, identités, refus, rapports, contrôles et profils sont conservés ;
binaires et `perf.data` restent locaux. Les rapports WSL sont produits sous
`/tmp`, puis copiés à terminaison. Voir `qualification.json` pour les scopes et
identités exacts ; aucune qualification globale actuelle du dépôt.
