# Noyau commun du pas de scène

Sous ARCH-001/KIN-001, depuis `6e706c109`, `applyPhysicsSceneStep` sépare
l’orchestration du pas de ses commandes corporelles : invalider la source,
stager les commandes préparées, **un seul Update**, puis observation/résultat.
Le contrat statique `PhysicsSceneStepBackend` impose un intervalle float et un
résultat en valeur ; un backend qui renverrait une référence est refusé à la
compilation. Les exceptions traversent les mêmes frontières, sans retry,
rollback, remboursement ou renouvellement inventé.

Le backend privé `JoltPhysicsContext::SceneStepBackend` ne détient que sa vue
empruntée du Context original. Il conserve MoveKinematic/AddForce dans leur
ordre, le même nombre de collision steps Jolt, les invalidations et les erreurs
publiées après observation. Aucun champ, allocateur, body, lease ou propriétaire
physique supplémentaire ; les quotes des workers ne changent pas. L’ancien
corps concurrent d’`applyStep` est remplacé par cet unique noyau.

Le contrat reste dans `physics/context.h`, déjà propriétaire de la composition
physique ; aucun fichier de production nouveau, façade parallèle ou algorithme.
Le backend conserve la responsabilité des corps, du solveur et du sens de son
résultat. La composition sélectionne l’adaptateur ; le noyau ignore Jolt, les
actuateurs et le nombre de corps. Les commandes restent admises en amont, liées
à cette même scène et à cette opération sérialisée. Staging/complétion ne doivent
jamais avancer une seconde fois le solveur ou conserver un emprunt.

## Validation ciblée

Dix seuls CTests passent avant/après sur Windows et Linux : agent-body,
update-observation, physics-admission, ground-physics, physics-branch et les
cinq physical-cohort. Aucun Java/Studio/CBS/benchmark sans rapport.

Le backend de comptage décline trois tailles de groupe1/2/3 et trois intervalles,
dans cinq catégories : succès, code d’erreur du backend, exception de staging,
d’Update et de complétion. **45 cas par OS,36 appels Update,27 complétions,
27 exceptions originales** ; toutes les commandes sont stagées avant l’unique
avance, les effets d’un staging interrompu ne sont pas silencieusement annulés.
Le code d’erreur et l’intervalle exact restent dans le résultat possédé.
Ce témoin mesure le protocole ; il ne simule pas une réponse physique.

Les vrais consommateurs Jolt conservent les **13 704 lignes historiques** par OS,
hors les deux seuls champs CPU `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds` de19 JSON du test d’admission. Toutes les
autres valeurs, causes, contrôles, routes, nombres de pas, crédits et quotes
restent identiques. Les valeurs CPU brutes sont retenues séparément ; aucun
seuil n’est modifié et aucun gain de performance n’est revendiqué.
Les30 cohortes physiques existantes gardent180 jambes,17 625 pas et108 clôtures
par OS, toujours dans leurs Worlds indépendants.

Huit revues Clang22 strictes/cognitives et quatre formats passent sur les
sources finales. Le contrat générique et son témoin sont revus dans le vrai
consommateur agent/body sans Jolt ; l’adaptateur dans son propriétaire Jolt.
La première revue détecte quatre includes directs manquants hérités du témoin,
et le masquage de méthode de son nouveau contre-exemple de retour emprunté.
Includes corrigés et contre-exemple composé, sans suppression ni hausse de seuil.
Après ces seules corrections de fixture, les quatre sources sont liées aux
empreintes de compilation : production reconstruite au premier passage,
fixture finale réellement reconstruite puis dix contrats rejoués.

## Coût et limites

O(1) séquencement propre et stockage fixe, sans allocation propre, copie de corps
ou état retenu. Staging sur B corps, calculs/jobs de contact, observations,
diagnostics, locks, refcounts, callbacks et réclamation restent les coûts des
backends. Le travail cumulatif est toujours débité par les propriétaires
existants. Aucun budget/default augmenté, mode public ou ABI ajouté.

Cette extraction fournit l’ordre commun, **pas encore un World multi-corps**.
Le Context Jolt garde ses rôles singuliers et sa capture refuse toujours les
corps supplémentaires non pris en charge. Les1/2/3 membres du témoin générique
ne qualifient pas de contacts partagés. La prochaine tranche doit séparer
état/ressources de scène et bindings/observations de corps, puis composer un
pas/contact réellement partagé. Perturbations actives, actions et parités
physiques publiques restent ouvertes.128/222 et11 tickets inchangés.

## Preuves et rejeu

![Séquence mesurée](sequencing.png)

Légende : appels observés du backend de comptage, par catégorie et OS ; fin =
entrée dans la complétion, qui peut elle-même lever. Figure issue des sorties
natives via `tools/visualization`. Les sources, commandes, revues initiales et
finales, logs complets et écarts CPU sont dans `evidence.tar.xz`, indexés par
`archive.json`. Scratch16Mio, archive vérifiée avant retrait, mêmes builds/SDK.

```text
python -B test/benchmarks/reports/physics-scene-step-kernel-20261102/verify.py
```

Les dix seules sélections et les commandes exactes sont retenues dans
`policy-red.json`, `cohort.py` et `final-*/command.json`. Le scope de cohorte
reste `lab-physical-cohort` ; le combiner seulement avec les propriétaires
directs effectivement changés, sans campagne générale.
