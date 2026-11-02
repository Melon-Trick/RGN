# Actionnement de scène possédé par le contexte physique

Base `e6bcfcc43`. La fixture collective prépare maintenant des commandes valeurs,
puis appelle le même propriétaire `JoltPhysicsContext` que le parcours individuel.
Elle ne verrouille plus elle-même les corps pour lire leur actionnement et ne
passe plus par `TestAccess::editBackend` pour leur ajouter des forces.

## Contrat, composition et retrait

Les observations possédées passent par `actuationObservation(binding)` et le
lecteur Jolt partagé existant. Le servo pur, ses masses/accélérations explicites,
l’ordre des corps et les calculs restent identiques. `PreparedJoltBodyForce`
contient seulement ID, force et activation ; les bindings et commandes restent
à la charge de l’appelant, valides pour la scène et sa génération courantes.
Les corps supplémentaires sont dynamiques, distincts et exclus des trois rôles
historiques. Ce contrat interne n’admet pas des entrées hôtes arbitraires.

`jolt_scene_step.cpp` possède l’adaptateur du protocole `PhysicsSceneStepBackend`
déjà partagé : invalidation, staging, unique Update, observation/reçu. Le span
supplémentaire est emprunté pour cet appel sérialisé ; aucun registre de corps,
lease, worker, champ retenu ou allocation de contrôle n’est ajouté au contexte.
L’ordre extra/obstacle/primary et les deux invalidations avant Update sont
préservés ; l’observation terminale produit la troisième invalidation historique.
Le chemin individuel garde ses deux invalidations, même en erreur tardive.
Aucune garantie de rollback externe, nouvelle autorisation ou renouvellement.

L’intention et la préparation restent chez leur producteur ; le certificat de
source, l’admission/permission et les crédits restent chez leurs propriétaires.
Le contexte physique demeure l’autorité d’exécution. La primitive ne publie
aucun candidat de navigation et ne rembourse aucun travail. La composition
collective et ses capacités publiques restent à qualifier avant exposition.

Le wrapper privé `BodyBindings::actuation` et les accès de staging concurrents
de la fixture sont retirés. CMake enregistre une seule nouvelle unité cohérente ;
le contexte principal est réduit de 650 à 591 lignes. Le mécanisme reste dans le
sous-package physique Lab : `tests/support` ne devient pas le runtime. Cette
organisation applique le principe observé dans le support C++ de RFUI, déjà
cartographié dans `docs/frameworks.md`, sans dépendance à ce projet.

## Validation ciblée

La qualification finale est contrôlée par `verify.py` et les preuves retenues :
24 272 lignes natives comparées par OS et huit revues propres.
Les scopes sont exclusivement `lab-physics-branch`, `lab-shared-scene`,
`lab-agent-body`, `lab-update-observation`, `lab-physics-admission` et
`lab-ground-physics` : dix CTests directs par OS avant/après, sans campagne
Java, Studio, CBS ou benchmark supplémentaire.

Les lignes natives restent exactes, hors les deux champs CPU ci-dessous dans
les 19 lignes JSON du contrat d’admission. Les trente parcours Ground
collectifs gardent leurs soixante arrivées corporelles et maximum 1 276/2 305 crédits.
Les 161 artefacts de chaque OS sont comparés : 12 CSV octet pour octet,
92 JSON et 57 NDJSON hors les seuls champs CPU racine historiques
`metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Leurs valeurs brutes sont conservées ; aucune autre métrique n’est exclue.
Les cinq catégories de scènes et tous les refus/quota/capture/permission restent
exécutés. Les huit revues stricte/cognitive correspondent aux quatre sources
finales ; les recettes et reconstructions effectives sont conservées.

La première assertion ajoutée au test attendait deux invalidations au lieu des
trois déjà produites, en oubliant l’observation finale. Le candidat rouge est
conservé ; seule l’assertion est corrigée, sans modifier la production pour elle.
Le baseline Linux a démarré avant la fin de la configuration de sortie : ses
161 fichiers ont été récupérés du chemin réellement exécuté, avant toute
modification des sources. `baseline-output-recovery.json` documente cet écart.
Les phases suivantes écrivent sous `/tmp` puis compactent/copient avant sortie.

![Périmètre final vérifié par OS](actuation.png)

Le tableau compte les seuls contrats et artefacts de ce lot ; les arrivées et
crédits viennent des parcours Ground natifs. Les autres domaines restent hors
qualification globale.

## Limites et stockage

Ce lot préserve le comportement ; aucun gain de performance, budget RSS global,
mode/API/ABI nouveau ou qualification de tous les mondes hôtes n’est annoncé.
ARCH-001/KIN-001/PLAN-001 et onze tickets restent ouverts ; 128/222 inchangé.
Source/capture collective possédée en production, admission de capacités et
parités publiques, perturbations/replan et autres formations/actions restent ouverts.

Arbres configurés et outils conservés ; aucune copie SDK/worktree/binaire.
Scratch prévu à 64 Mio avant campagne à partir des 18,6 Mo d’artefacts bruts mesurés,
compression immédiate vérifiée et retrait des seuls fichiers possédés après
archivage. Le chemin de sortie CMake Linux original est rétabli avec les outils
en cache. `storage.json` précise les octets et le retrait ; une absence finale
de `/tmp` ne prouve pas sa rétention historique complète.

Vérification sans build :
`python -X utf8 test/benchmarks/reports/jolt-scene-actuation-20261102/verify.py`.

Les 15 194 320 octets du scratch Windows possédé ont été vérifiés puis retirés ;
l’archive dédupliquée conservée mesure 3 371 924 octets. Les arbres configurés et
leurs derniers rapports directs restent en place, réécrits au prochain passage.
