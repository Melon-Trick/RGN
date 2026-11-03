# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié, des sous-projets Gradle et une première tranche
verticale qualifiée. [Backlog global](remaining.md).

## Tâche courante — T09 : premier parcours natif marche/saut/dash

### Contexte et résultat attendu

La [construction Ground et son adaptateur A*](docs/kernel.md#ground-public-t08)
sont qualifiés, y compris les grands contours, refus et ressources. Le mesh
fournit une topologie ; il ne valide pas encore un déplacement physique. Le
[cahier des charges](cahier_des_charges.md) et les [contrats approuvés](docs/navigation.md)
autorisent les modèles hôtes, marche/saut/dash au sol et vol ensuite, dans un
kernel unifié. Le shell Studio existe ; scène 3D et parcours observés restent
à raccorder. Ne pas confondre sa visualisation de graphe avec une exécution.

Cette tâche doit produire une petite tranche native de mouvements enregistrables,
avec prédiction, validation du corps, génération géométrique bornée et un parcours
mêlant marche/saut/dash réellement appliqué puis observé par un hôte de test.
Un registre seul, trois liens écrits pour une scène ou une animation de points
ne suffisent pas à la clore. Studio, Volume, steering/smoothing complet, Minecraft,
multi-agent, très longue distance et bindings restent dans le backlog global ;
ne pas supprimer ces exigences pour rendre la tâche artificiellement terminée.

### Décisions et frontières de réalisation

- **D01 — Un contrat de mouvement, des implémentations retenues.** Réutiliser
  géométrie double, SourceRevision, WorkBudget, ressources bornées et recherche
  commune. Le registre possède les implémentations/capacités et refuse les clés
  inconnues ou dupliquées. Modèles natifs marche/saut/dash séparés par fichier,
  primitives communes partagées ; une extension hôte n'ajoute pas de branches
  spécifiques dans les consommateurs. Pas de registre global ou de copie Java.
  Alternative écartée : un solveur par mouvement/domaine. S18/S21/S03.
- **D02 — Décrire, prédire, valider, appliquer, observer.** Le modèle déclare
  préconditions, état pertinent, durée, coût/priorité, évolution prévue, commandes
  et règles de terminaison/interruption. La validation couvre le corps pendant
  tout le déplacement. L'hôte garde sa physique, sa géométrie et l'application
  réelle ; les callbacks ne publient pas pendant la préparation des candidats.
  Les premiers exemples physiques peuvent être des boîtes dans l'hôte de test,
  sans imposer cette forme à toutes les intégrations du kernel. Les capacités
  absentes et refus restent typés. Aucun endpoint seul n'est une preuve.
  S01/S02/S03 ; détails des interfaces de référence S37/S38.
- **D03 — Configurations effectives explicites.** Profil/capacités sont distincts
  de l'état mutable de l'agent. Vitesses, accélérations, gravité, durées, portées,
  tolérances et budgets appartiennent à la configuration publique du propriétaire.
  Aucun défaut recopié dans modèle, Studio ou consommateur. Tant que les défauts
  et leur génération ne sont pas choisis, exiger les valeurs au lieu d'en cacher.
  Deux profils doivent produire des capacités/coûts différents sur le même monde
  partagé. Conserver révision et provenance de la configuration effective.
  Séparer contraintes obligatoires et préférences. S18/S07/S06 ; S02/S03/S40.
- **D04 — État et possibilités propres au modèle.** Position seule ne suffit
  pas pour fusionner des états si vitesse, support, engagement ou ressource
  changent les transitions. Définir l'état minimal utile aux trois mouvements et
  un contrat d'extension, sans sac de propriétés ni objet virtuel alloué par nœud.
  Générer les opportunités depuis supports/géométrie et limites physiques ; un
  lien hôte reste une entrée à valider, jamais une réussite. Réutiliser A* via
  SearchSpace, avec borne admissible pour tous les coûts autorisés (zéro explicite
  si nécessaire). Tronquer une énumération rend une limite. S02/S03/S40 ; S07/S36/S40.
- **D05 — Parcours observé et propriétaires simples.** Les commandes de l'hôte
  font avancer le corps ; comparer ensuite les observations à la prédiction sous
  les tolérances configurées. Écart, monde révisé, interruption et manque de
  données sont explicites ; aucun succès prédit présenté comme observé, snap,
  retry ou nouveau grant caché. Les faits/transitions sont typés au propriétaire,
  pas un bus mondial. Ne pas réinstaller l'ancien Engine ou ses cinq wrappers.
  S01/S02/S03 ; propriété et révisions S18/S12/S03.

Les sources et leurs limites sont dans [le catalogue](docs/research/refoundation_sources.md).
Ces décisions réalisent l'accord T05 ; ne pas demander à nouveau l'autorisation
pour les mêmes trois modèles. Tout arbitrage majeur hors de cet accord doit
être proposé avant implémentation. Préserver exactement le document utilisateur
`docs/edgn/steering.txt` ; ses primitives/compositions devront rester compatibles
avec la locomotion, sans mélanger ses 126 entrées au registre des mouvements.

### Prochaine action

Examiner les contrats et primitives existants puis définir le plus petit état,
contrat de modèle et vue hôte permettant les trois mouvements. Qualifier une
unité cohérente de bout en bout avant de multiplier les API. Retenir les causes
physiques de refus, quotas cumulatifs et durées de vie dans ces contrats ;
implémenter ensuite modèles, opportunités Ground et consommation par A*.
Commiter/pousser les unités validées, avec réalisations dans `docs/` et preuves
ciblées. Aucun nouveau graphe de build, SDK ou campagne complète par essai.

### Cinq catégories ciblées

1. **Extensions et profils** : modèles natifs et hôte substituables, clés et
   capacités refusées, deux profils et réglages effectifs, durées de vie.
2. **Faisabilité physique** : marche, saut atteignable/trop loin, arc avec plafond,
   dash intercepté, corps trop large ; variations géométriques sans exception de scène.
3. **Composition/recherche** : opportunités issues de géométrie, états dynamiques
   distincts, enchaînement des trois mouvements, coût et actions copiés sous budget.
4. **Application/observations** : commandes réellement appliquées, continuité,
   arrivée observée, perturbation et monde changé, interruption physique explicite.
5. **Ressources/intégration** : travail cumulé, allocations/pic/libération,
   refus sans publication, SDK et régressions directes, profilage opté lorsque
   le parcours natif représentatif existe.

La tâche n'est pas la fin de l'objectif global. Le premier hôte de test ne
certifie ni la physique Minecraft ni une naturalité humaine universelle ;
les deux démonstrations Studio et leurs autres propriétaires restent à livrer.
