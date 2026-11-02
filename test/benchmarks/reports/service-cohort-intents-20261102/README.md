# Intention native puis préparation physique collective

Lot ARCH-001/KIN-001 depuis `46a98f520`. Le Service prépare désormais toutes les
intentions géométriques avant un unique callback de préparation collective.
Il réutilise ensuite ces mêmes intentions pour admettre les réponses physiques,
sans second contrôleur, second follow ni prédiction indépendante par membre.
L'ancien chemin privé par producteur individuel et son input concurrent sont
remplacés ; l'update individuel conserve son adaptateur et son ordre historiques.

## Propriétaires et contrats

`DrivenPreparedIntent` est une valeur privée liée au contrôleur vivant, à son
plan, à l'observation géométrique et à l'intervalle sérialisés. La capture utilise
le follow natif puis restaure le suivi avant de rendre la main. L'admission
réinstalle le suivi capturé sous le checkpoint existant, puis réutilise limites,
intention, support et origine du même `prepareDrivenResponse`/`completeDrivenStep`.
Le token ne certifie ni contacts ni validité d'un monde extérieur ; route,
réglages et ownership doivent rester inchangés pendant cette tentative.

`ServiceUpdate::updateAll` possède les quatre buffers sous son budget Agent :
items/checkpoints, ordre, vues d'intention et réponses possédées. Toutes les
allocations précèdent les callbacks. `IServiceCohortPreparation` reçoit les vues
et écrit les seules valeurs de réponse, dans l'ordre des requêtes. Refus typé
`preparationRefused`, exception originale, source/permission et admission restent
distincts. Le préparateur ne possède aucune autorité physique ou de publication.
Les réponses sont admises en ordre canonique, puis le seul port hôte revalide la
source commune avant publication nonthrowing et unique Update vivant.

Complexité propre : O(N log N) ordre/unicité, O(N) staging/commit et mémoire
admise, pour N au plus égal aux slots. Chaque token est O(1), sans allocation ;
follow, oracles, backend, callbacks, allocations/libérations gardent leurs coûts.
Les nouvelles métadonnées transitoires sont chargées au plafond existant, sans
nouveau champ Agent, réglage, budget, ABI ou gain CPU/RSS annoncé. Une préparation
refusée peut avoir dépensé sa géométrie ; aucune libération ne rembourse ce travail.

## Preuves ciblées

Dix-sept seuls contrats par OS : union de `service-destination`,
`driven-intent-selection`, `lab-shared-scene`, `lab-physical-cohort`.
Référence réellement reconstruite depuis les quatre sources HEAD, puis candidat
restauré avec timestamps frais et véritables rebuilds conservés. Après raccord
final de la fixture, seuls les cinq contrats de scène sont rejoués ; les quatre
archives Native/Lab restent identiques entre ces phases. Aucun test global,
Java, Studio ou benchmark sans rapport ajouté.

Les **13 842 lignes historiques par OS** restent exactes, sans normalisation de
valeurs, layouts ou crédits. Huit revues strictes/cognitives et quatre formats
sont liés aux sources retenues. Les premiers diagnostics const/shadow restent
archivés, sans être requalifiés en passage.

Dans les cinq scènes ×24 variantes, le callback collectif n'exécute maintenant
la prédiction Jolt qu'après réception des trois intentions natives. Il utilise
les mêmes contrôles hôtes historiques pour vérifier la continuité. Un préparateur
refusé puis un préparateur qui lève sont deux probes explicitement appelées avant
la tentative positive : source/état/sorties/reçus préservés, aucune prédiction,
ledger physique encore à3. La tentative suivante est explicite, sans renouveler
la capture ni ses crédits. On compte120 préparations complètes,120 refus et120
exceptions de préparation par OS ;360 réponses natives,24 publications/72 corps
et96 refus sans préfixe, comme avant. Les ordres de requêtes restent inversés sur
12 variantes de chaque catégorie ; rotations, échelles, formes et insertion
conservent leurs cas physiques historiques. Dans un seul rejeu final des cinq
scènes :3840 Updates de chauffe,120 prédictions communes,24 Updates vivants.

L'objet d'intention a120 exécutions de probe (15 combinaisons distinctes de
catégorie/échelle, répétées dans les24 variantes). Cas valide : même réponse,
progression, origine et **3 consultations d'oracle au total**, dont2 à la capture,
que le chemin ordinaire. Un second follow aurait ajouté des consultations.
Propriétaire étranger, observation géométrique modifiée, intervalle changé et
réponse absente refusent sans appliquer le suivi ni publier une origine. Chaque
probe lit sa réponse une fois et conserve son compte de travail ; la référence
ordinaire est exécutée en plus dans les24 cas valides. Ces probes pures ne sont
pas des intégrations Jolt supplémentaires.

![Intention native et refus de liaison](native.png)

La table compte les seules consultations à la capture. Le contrôle ordinaire est
comparé séparément dans les cas valides ; les valeurs Windows/Linux sont égales.

## Limites et suite

Ce lot qualifie l'ordre des étapes et leur raccord au vrai worker commun, pas
un parcours collectif complet. Les contrôles de cette fixture restent ceux du
parent : aucun ajusteur conjoint ou algorithme de coordination nouveau. Suite :
utiliser les intentions dans la préparation des contrôles puis boucler observation,
admission/application et acquittement jusqu'au repos, avec perturbations communes.
Les contextes formation/action/observation avec replan restent explicitement
refusés par ce batch privé. Le support est Volume borné, pas Ground/neighbour
clearance ; la validité du temps externe reste fournie par l'hôte. Aucun nouveau
mode public ou parking. ARCH-001/KIN-001 ouverts ;remaining128/222,11 tickets.

## Rejeu et stockage

`python tools/test/development.py --build build/Windows/editor --scope service-destination --scope driven-intent-selection --scope lab-shared-scene --scope lab-physical-cohort --path modules/rgn-engine/internal/rgn/motion/control/driven_preparation.h --path modules/rgn-engine/src/engine/session/execution/service_cohort.cpp --jobs 1 --output build/cohort-intents-check`

Linux réutilise `build/Linux/editor-headless` ; rapports `/tmp` copiés terminés.
Vérifier sans rebuild : `python test/benchmarks/reports/service-cohort-intents-20261102/verify.py`.
Scratch possédé borné à16 Mio, sans SDK/tree/binaire copié. Les preuves compactées
sont vérifiées avant retrait du seul scratch ; la vérification Linux finale ne
prétend pas reconstituer une rétention historique des scratchs `/tmp` disparus.
