# Jobs de préparation Studio

`SceneJob` est la façade appelée par le thread propriétaire. Elle capture les
entrées puis soumet une tâche unique au mécanisme `framework/tasks/SingleTask`.
La stratégie `IScenePreparer` reçoit un `ScenePreparation` propriétaire et rend
un `PreparedScene` candidat. `RunnerScenePreparer` compose la construction et la
prévision native. Import lit le fichier avant de composer ce même contrat.

La publication et le refus des révisions périmées restent dans Application.
Une continuation refusée ne remplace jamais le groupe vivant. Un import valide
dont la navigation échoue conserve son document et son rapport éditables.
L'absence de cache fourni est distincte d'un cache vide, notamment en continuation.

L'annulation est coopérative pour les intentions seulement ; import/construction
terminent toujours leur opération native. Le destructeur annule puis joint.
La stratégie capturée survit à sa façade jusqu'à la fin de la tâche. Aucun état
Application, aucune dépendance graphique. Préparateurs alternatifs injectés par
`shared_ptr<const IScenePreparer>`, avec réentrance sur entrées indépendantes.

Cibles : `bts_editor_tasks` sans domaine, `bts_editor_simulation` sans jobs,
`bts_editor_jobs` au-dessus, `bts_editor_model` agrégat de compatibilité CMake.
La primitive de tâche est distincte du drain synchrone de file `consumeWithWorkers` :
elle possède un résultat différé consommé une fois, sans pool supplémentaire.
