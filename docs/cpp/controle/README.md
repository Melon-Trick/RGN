# Lissage, steering et exécution

## La chaîne de contrôle

| Étape | Entrée | Sortie |
| --- | --- | --- |
| Lissage | Séquence préparée et permissions liées à sa révision | Une nouvelle séquence uniquement si la transaction aboutit |
| Steering | Cible, pose, vitesse et contexte de contrôle frais | Préférence de mouvement et/ou d'orientation |
| Suivi | Guide, progression observée, politique de suivi | Candidat de phase relié au guide |
| Évitement | Préférence, voisins et enveloppe valides | Correction locale admissible sous les hypothèses du solveur |
| Préparation | Modèle, monde courant, corps et contacts | Phase validée et proposition d'exécution |
| Autorité | Observation, commande et reçu | Progression, arrivée ou arrêt réellement confirmés |

Gardez ces étapes dans une seule chaîne de propriétaires. Le lissage modifie un guide préparé. Le steering décide d'une préférence sur l'instant. L'autorité de mouvement est la seule à porter la commande pending.

## Lisser avec permissions

Configurez une clé ou une chaîne dans une section `smoothing`. Par exemple, utilisez `.then(smoothingAlgorithms::groundFunnel)` sur un plan Ground, ou `.mode(SmoothingMode::comfortable)` pour une passe adaptative orientée confort. Les modes et paramètres figurent dans le [catalogue](modes.md).

Appelez `NavigationPlan::smooth` ou `NavigationSession::smooth` lorsque la séquence est prête. Passez le registre, des `SmoothingPermissions` rattachées à la révision exacte de la séquence, la révision de sortie et un grant propre à ce traitement. Les permissions nomment les objets modèles éditables, les indices de jonction protégés et le droit de remodeler. Après une réparation, liez à nouveau les permissions à la séquence publiée. Conservez ports, contacts, transitions et événements explicites.

Un essai passe par le modèle, la validation de la trajectoire, les bornes cinématiques, les quotas et le coût exact. Le résultat conserve la séquence d'entrée si aucun candidat n'est accepté. Distinguez rapport d'essai, commit de la passe et `changed`. Pour un couloir Ground incliné, la passe Funnel couvre seulement les fenêtres planes admissibles. Pour les jonctions de plusieurs domaines, laissez leurs ports au propriétaire de composition.

**Situations.** Utilisez Funnel pour simplifier les points sur un navmesh Ground plan. Utilisez un raccourci sous contrôle physique dans un Volume. Pour un mouvement caméra agréable, essayez une spline et mesurez la marge et la continuité effectivement réalisées sur les trajectoires. Une spline naturelle exige une référence cubique attestée par le modèle.

## Composer les préférences

`SteeringRegistry` possède les primitives et leurs rôles. `SteeringRecipeBuilder` prépare une combinaison de rôles. `SteeringProgramBuilder` prépare un nombre borné de branches ordonnées sur des gardes. Les branches désignent des recettes, et les observations de sélection survivent uniquement à leur évaluation. Sous un profil, donnez la recette ou le programme à `.steering(settings).recipe(...)` ou `.program(...)`.

Un exemple de recette qui suit un point et oriente séparément le regard.

```cpp
rgn::SteeringRecipeBuilder recipeBuilder(recipeLimits, setupWork, memory);
auto built = recipeBuilder
    .linear(rgn::steeringAlgorithms::arrive)
    .facing(rgn::steeringAlgorithms::lookAhead)
    .build(steeringRegistry);
```

Vérifiez `built.status` et `built.recipe`. À l'usage, fournissez une cible de translation, les observations nécessaires au regard et les réglages de vitesse/accélération. La recette peut combiner translation linéaire et normale, déplacement en coordonnées radiale et tangentielle ou commande de drive, selon les rôles compatibles. Regardez la validation du constructeur avant de combiner des axes qui agiraient sur le même degré de liberté.

- Un **mélange pondéré** convient aux préférences compatibles, avec poids et limites explicites.
- Une **recette d'axes** convient lorsqu'on sépare physiquement approche, orbite, plan de déplacement et regard.
- Un **programme conditionnel** convient aux modes exclusifs. Exemple. Quand le guide touche un saut, sélectionner une approche et un regard avant l'action, puis reprendre la conduite normale après l'observation du support.
- Une **extension hôte** s'enregistre avec `SteeringRegistry::add`, sa clé, son rôle et son validateur. Le calcul choisit une préférence bornée. L'admission et l'autorité continuent de travailler dans leur boucle commune.

## Suivi sur guide

`PathFollowingSettings` limite distance d'anticipation, phases inspectables, candidats, coût par phase, modèles, protections et mémoire. La chaîne `following` peut choisir une clé linéaire ou un programme de steering. Elle peut aussi fixer les axes et activer une anticipation adaptative.

- **Fixe**. La distance d'anticipation provient du profil. Choisissez-la selon la vitesse du corps et la fréquence de l'hôte.
- **Adaptatif**. Fournissez distance minimale, temps d'anticipation et accélération latérale maximale. La distance fixe devient une borne. Une courbe serrée, une fin de trajet ou une limite de phase borne encore le choix. L'option s'active par `.adaptive(...)`.
- **Regard**. `PathFacingTarget::translation` reprend la cible de translation. `independent` attend une cible de regard fournie avec la version de pose. Une caméra ou un avatar peut regarder vers le prochain appui sans modifier l'autorité de translation.
- **Commandes du joueur**. Transformez la préférence monde dans le repère des contrôles. `planar_controls.h` fournit la projection plane. Le moteur hôte applique les axes et la rotation selon son propre contrôleur, puis observe l'effet réel. On peut ralentir ou aligner le regard avant un franchissement difficile avec un programme conditionnel.

## Exécution observée

1. Obtenez une séquence prête et configurez le suivi avant admission, selon vos permissions. Sur un plan, `execution(revision)` transfère une fois la proposition. Une session conserve son autorité et expose ses propres opérations d'admission.
2. Pour chaque tick hôte, fournissez une `MovementObservation` fraîche avec numéro d'observation, temps, corps, révision, état et propriétaire.
3. Appelez `propose(observation, step)`. Examinez le rapport et l'éventuelle `MovementCommand`. Une commande peut commencer, avancer, franchir une jonction, retargeter ou interrompre. L'hôte doit respecter le type, l'identité et la séquence.
4. Appliquez la commande au plus une fois. Échantillonnez la référence par les opérations de la commande et du propriétaire lorsqu'elle est nécessaire. Le modèle et les validations du monde bornent les effets permis.
5. Appelez `acknowledge(receipt)` avec l'effet mesuré. En cas d'effet incertain, utilisez l'issue inconnue prévue par le protocole et résolvez la commande en attente avant d'en émettre une autre.
6. Lisez `arrival()` pour une arrivée confirmée et `stopped()` pour un arrêt confirmé. En cas de transfert d'un plan vers une exécution, conservez monde, budget et ressource mémoire selon les règles de durée de vie de l'ouverture.

Une proposition ne déplace rien par elle-même. Fermer un handle ou annuler une recherche ne confirme aucun arrêt physique. Reliez chaque commande à un reçu corrélé et aux états avant/après de votre moteur.

## Récupération

| Observation | Réponse à préparer |
| --- | --- |
| Faible écart à l'intérieur des seuils explicites | Autoriser un candidat de raccord au guide, puis refaire les contrôles du corps et des jonctions. |
| Écart important, guide invalidé | Demander une interruption. Après reçu d'arrêt appliqué, fournir l'état arrêté au nouvel essai. |
| Monde ou observation périmés | Restreindre les commandes. Selon la politique, terminer l'arrêt et attendre une observation cohérente ou replanifier. |
| Reçu incertain ou propriété inconnue | Résoudre la commande et l'autorité avant nouvelle admission. |
| Phase partielle terminée | Vérifier le maintien et la preuve de reprise, puis reprendre l'objectif original si les données sont prêtes. |

La chaîne `execution().recovery(...)` du profil configure les limites du raccord et la continuation après déviation ou observation périmée. L'option de raccord en phase demande une capacité et une permission explicites. Une attente décrit la suite après un arrêt observé. Un arrêt ne crée aucun nouveau grant.

[Contrats C++ d'exécution](../../../modules/rgn-kernel/tests/execution_tests.cpp) ·
[Lissage et propriétaires](../../../modules/rgn-kernel/tests/navigation_smoothing_tests.cpp).
