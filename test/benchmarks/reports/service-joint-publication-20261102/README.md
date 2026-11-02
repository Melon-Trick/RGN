# Publication collective Service sur une scène physique commune

Lot ARCH-001/KIN-001 depuis `28b2e3c69` ; l'ajout documentaire `e0da62267`
conserve cette base de comportement. La publication du mouvement est extraite du
propriétaire `MovementStep` en préparation privée puis publication. L'update
individuel compose ces mêmes étapes ; aucun algorithme de navigation n'est copié.
Le batch privé `ServiceUpdate::updateAll` possède uniquement le staging et
l'admission collective des réponses modèle continues déjà préparées.

## Contrats et responsabilités

Intent reste la requête/route du Service existant. Candidate est le mouvement
préparé, avec son checkpoint de suivi. Certificate conserve l'origine modèle,
le stamp natif et les faits de completion liés à l'agent, requête, génération,
segment, observation et intervalle. L'hôte possède source, permission et effets
physiques ; il reçoit un port synchrone de publication après toutes les
préparations. Admission revalide cette source entière avant d'invoquer le port
unique, puis le seul exécuteur Jolt effectue un Update vivant. Aucun second
Engine, bus global ou solveur indépendant par agent n'est introduit.

Toutes les sorties, preuves et diagnostics sont préparés avant publication.
Le commit n'interroge ni fournisseur ni hôte : affectations de valeurs et swaps
nothrow seulement. Les anciens outputs/reçus restent retenus jusqu'à la sortie
de l'admission hôte. Sur refus ou exception avant commit, les checkpoints
restaurent le suivi ; une exception après commit ne rollback ni publication
native ni effet physique. Les agents, providers, reçus et sources sont exclusifs
et sérialisés, sans réentrée/remplacement de contrôleur pendant l'appel.

Le batch réutilise le budget mémoire Agent pour ses Item/index, N borné par la
cardinalité structurelle des slots. Ordre/alias : O(N log N), métadonnées O(N),
commit O(N), hors queries/callbacks, allocations et libérations. Les crédits
physiques restent cumulatifs, aucun retry/remboursement. Le résultat réservé est
une valeur, y compris en succès : la même projection remplace son ancien
résultat. Aucun changement de défaut, budget, ABI ou champ retenu par agent.

## Validation ciblée

Quinze seuls CTests par OS passent, puis les cinq scènes sont rejouées seules
après ajout des ordres de requêtes inversés. Les quatre archives de production
Native/Lab sont identiques entre ces deux phases ; le seul exécutable de fixture
est reconstruit. Les résultats retenus combinent les dix contrats inchangés et
les cinq scènes finales, sans compter deux fois les mêmes contrats.

Les quinze contrats sont l'union sans doublon de `service-destination`,
`lab-shared-scene` et `lab-physical-cohort`. Les cinq références Service ont été
exécutées avant extraction ; les onze références physiques viennent de l'archive
précédente et leur branche commune est exacte. Les quinze anciens stdout sont
comparés sans normalisation, layouts et crédits historiques compris.

120 nouveaux groupes par OS, cinq catégories ×24 variantes (échelle, rotation,
insertion, sphère/capsule et ordre des requêtes Service :12 entrées directes/12
inversées par catégorie, sorties réassociées aux bons agents). Chaque groupe
utilise trois vrais agents Service,
leurs routes du provider Volume et la même prédiction Jolt de leurs contacts.
360 préparations natives ;24 groupes publient72 reçus et sorties liés aux
requêtes avant24 Updates vivants.96 groupes refusent : dernier membre dynamique,
publication refusée, source changée après préparation, permission refusée.
Aucun préfixe de sortie/reçu/état de Service n'échappe sur ces refus.

120 préflights supplémentaires par OS refusent avant tout producteur/hôte :
entrée vide, agent dupliqué, reçu partagé, intervalle nul, sortie trop courte.
Après chaque refus, les mêmes requêtes/contrôleurs restent utilisables.
Les24 groupes appliqués sont relus après Update sous source fraîche, puis leurs
72 claims sont consommés ensemble. Ce pas est non terminal : `unsettled` ou
`incompleteRoute` est conservé, aucun succès de destination/parking fabriqué.

Coûts par groupe capture/prédiction/application/lecture finale :8 crédits en
succès,5/7/7/6 sur les quatre refus. Dans le seul rejeu final des cinq scènes, les Updates sont3840 de chauffe,
120 de prédiction commune et24 vivants, soit3984 par OS. Les runs intermédiaires sont conservés séparément. La préparation native
par corps ne constitue pas un Update Jolt supplémentaire. La fixture applique
les mêmes contrôles originaux, sans ajusteur conjoint ou nouveau CBS.

Dix inputs de build sont conservés ; neuf unités ont dix-huit revues
strictes/cognitives qualifiées et neuf formats. Les premières erreurs de
compilation (enregistrement CMake) et diagnostics de revue restent archivés.
Les véritables rebuilds sont retenus : Windows compile l'owner au smoke puis la
fixture finale, Linux compile les deux. Aucun no-work ne remplace cette preuve.

![Publication Service et refus](native.png)

Groupes, préflights refusés, corps publiés et Updates vivants sont séparés.
Les valeurs par catégorie doivent être identiques sur Windows/Linux.

## Limites et prochaine action

Contrat privé de suivi continu modèle seulement. Les contextes formation,
action, observation sans locomotion/replan sur déviation et les origines autres
que modèle refusent explicitement ; les entrées individuelles restent intactes.
L'hôte fournit l'instant absolu et la sérialisation ; le SDK ne vérifie pas un
monde physique externe. Le support de fixture est un Volume vide borné et le
contrôle de géométrie natif, pas une qualification Ground/neighbour clearance.
Le profil conservateur couvre la capsule et garde les caps choisis du lot
précédent. Pas de mode public, promesse de parking, fallback ou gain CPU annoncé.

Suite : parcours Service collectifs complets avec observation/admission répétées,
fin réellement au repos et perturbations communes ; qualifier les autres
contextes avant exposition et les parités publiques requises. ARCH-001/KIN-001
restent ouverts ;128/222 cases,11 tickets, aucun critère global fermé par ce pas.

## Rejeu et stockage

`python tools/test/development.py --build build/Windows/editor --scope service-destination --scope lab-shared-scene --scope lab-physical-cohort --path modules/rgn-engine/src/engine/session/execution/service_cohort.cpp --path test/lab/tests/shared_scene_tests.cpp --jobs 1 --output build/service-joint-check`

Linux utilise l'arbre existant `build/Linux/editor-headless`, rapports vivants
sous `/tmp` puis copie terminée. Vérification de l'archive sans rebuild :
`python test/benchmarks/reports/service-joint-publication-20261102/verify.py`.
Le scratch unique est plafonné à16 Mio, sans SDK/tree/binaire copié, puis retiré
après vérification des octets archivés. Le contrôle Linux final ne prouve pas
une rétention historique des scratchs disparus entre invocations WSL.
