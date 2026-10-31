# Préparation physique sur une source explicite

31 octobre 2026 — ARCH-001/KIN-001, référence `c1792d95`.
Le World consomme désormais un calcul commun de préparation et un adaptateur
d'admission Jolt privé. Ses réglages, refus, diagnostics, observations et
exécution restent conservés. Aucun backend de prévision de contacts livré.

## Responsabilités

Le contrat privé `test/lab/src/physics/step_preparation.h` sépare :

- `PhysicsStepSource` : observation d'actuation, position actuelle, terrain et
  réglages d'obstacle initialisés, empruntés pendant l'opération sérialisée.
- `PhysicsStepRequest` : consigne, temps absolu et intervalle explicites.
- `PhysicsStepAdmission` : admission synchrone de réponse, puis d'obstacle,
  derrière un concept consommateur, avec refus court-circuité et exception propagée.
- `PreparedPhysicsStep` : force, cible d'obstacle, activation et intervalle,
  exclusivement en valeurs de navigation ; refus sans commande applicable.

Un refus porte sa cause typée et un message emprunté au stockage statique ; World
copie ce texte dans son diagnostic. Le texte ne choisit aucune branche métier.
Une exception d'admission sort de l'appel sans application ni retry.

Le calcul réutilise le servo et l'échantillonnage d'obstacle existants. L'ancien
bloc dans `Implementation::prepareStep` et les structs de commande Jolt locaux
sont retirés. `JoltStepAdmission` conserve les lectures de forme paresseuses et
l'admission numérique existante. Les conversions d'axes ont lieu à l'application,
avec les mêmes valeurs et le même ordre force/cible/update/observation.
L'adaptateur n'alloue ni ne retient de borrow au-delà de l'appel ; les coûts
de verrouillage et de backend restent ceux des opérations existantes.

SOLID : la composition World choisit l'adaptateur statique, le calcul consomme
son contrat, et l'application garde l'unique autorité physique. Deux adaptateurs
de fixture, direct et table typée, passent la même suite ; leurs compteurs sont
des diagnostics de test. La vue de source n'est ni un snapshot solveur ni un
certificat de fraîcheur pour un autre tick. Toute mutation/réentrée reste exclue
entre observation, préparation et application dans l'appel World sérialisé.

Intent correspond à la requête ; Candidate à la commande privée. L'admission
numérique de réponse ne certifie aucun contact futur. La porte publique et
l'application World gardent Admission/ExecutionAuthority ; le reçu existant
rapporte les faits après un seul update, y compris en erreur. Aucun événement,
bus, retry, remboursement ou grant physique supplémentaire.

Pour D=3, le calcul propre utilise O(D) temps/stack, plus le lookup terrain et
au plus deux admissions. Pas d'allocation ni d'état retenu propre. Traversées,
verrous, callbacks de backend, allocation/reclamation et exécution physique ont
leurs coûts distincts. Aucune optimisation asymptotique ou CPU revendiquée.

## Qualification ciblée

![Cinq catégories de préparation](outcomes.png)

Chaque OS exécute 72 commandes préparées, six refus de servo, six refus de
réponse, six cibles d'obstacle non finies et douze exceptions propagées. Trois
échelles, trois intervalles, deux temps absolus, zéro/consigne et deux
adaptateurs vérifient les valeurs, l'ordre et l'absence de retry/mutation source.
Les refus ne portent aucune commande ; un servo refusé ne consulte pas le backend.

Les quatre seuls CTests `lab-agent-body`, `lab-update-observation`,
`lab-physics-admission`, `lab-ground-physics` passent avant/après sur Windows et
Linux via les scopes explicites existants du runner de développement. Ils
conservent leurs assertions physiques, refus préflight/erreurs tardives,
repos/réveil et parcours historiques. L'ajout d'un header ne lance aucun autre
scope, Java, Studio, Recast ou benchmark.

Par OS, les sorties historiques conservent leurs 854/142/2/25 lignes, hors la
seule nouvelle ligne de conformité et les deux temps CPU des résumés. Les douze
CSV physiques sont identiques octet pour octet. Les 92 JSON et 57 NDJSON gardent
leurs valeurs, après exclusion des seuls `metrics.initial_query_milliseconds`
et `metrics.wall_clock_milliseconds`. Les seuils de configuration restent
comparés ; aucune autre métrique ou cause d'échec n'est ignorée.

Le World de référence et les deux unités candidates passent les revues stricte
et cognitive, avec leurs headers possédés ; aucune suppression ajoutée.
Les deux nouveaux headers sont formatés intégralement ; seuls les ranges
modifiés du World le sont. Initialisation/réglages corporels, portes publiques,
permission de sommeil et lecteurs d'observation restent inchangés après
normalisation des blancs. Les entrées publiques Native/C/Java/Studio et le
schéma de configuration ne changent pas.

Le premier build Linux passe, puis son catalogue échoue sur une parenthèse
excédentaire du wrapper de collecte. Ce diagnostic est conservé, le wrapper est
corrigé et sa syntaxe vérifiée avant rejeu des mêmes quatre contrats dans le
même build. Ce premier reçu n'est pas présenté comme une campagne passante.
La vue CTest reprend les recettes/propriétés configurées, conserve leur working
directory et redirige les deux répertoires de rapports vers `/tmp`, sans
modifier les métadonnées CTest du build.

## Limites et suite

Cette extraction rend le préparateur réutilisable par un worker isolé, sans
dupliquer le servo ou lire un World vivant caché. Elle ne fournit pas encore
ce worker, sa capture de solveur, ses identités de source/observation, son
horloge possédée ou ses plafonds de workspace/travail. Le driver garde son
adaptateur stateless ; aucun raccord modèle de contact/parking, nouveau mode
SDK ou preuve générale Ground/multi-agent n'en découle.

Suite : posséder ces ressources et leur validité dans le contexte de branche
existant avant intégration physique. Garder les refus Ground et les limites
exactes/bornées acceptées. La simplification cognitive58 du driver reste un lot
distinct sous ARCH-001/LINT-002. **128/222**, 94 ouverts, 11 tickets actifs ;
aucune case composite close.

L'archive contient sources pertinentes, commandes, reçus, sorties physiques et
diagnostics initiaux, avec doublons référencés par identité. Vérification de
chaque fichier avant retrait des seuls scratchs possédés ; builds configurés et
références actives conservés. Aucun SDK ou arbre de build supplémentaire créé.
Le scratch Linux n'existe déjà plus au bilan final ; les cohortes et la revue
terminales avaient été copiées dans le workspace. Leurs copies sont archivées,
sans revendiquer l'archivage intégral du `/tmp` disparu ou un volume Linux libéré.
