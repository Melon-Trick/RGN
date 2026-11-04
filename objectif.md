# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T10 : parcours Ground appliqué dans Studio

### Contexte et résultat attendu

Le [shell Studio](docs/studio.md) fournit fenêtre, docking et inspection.
Le [parcours natif Ground](docs/kernel.md#observed-execution) prépare, génère,
recherche et applique marche/saut/dash, avec observations et interruption physique
dans un hôte de test. Ces deux réalisations ne forment pas encore une démonstration
Studio navigable. L'utilisateur demande de reprendre les bases utiles du Studio
ancien et de montrer un agent marchant, sautant entre plateformes et utilisant
un dash, puis un autre parcours de vol avec obstacles.

Cette tranche raccorde le premier parcours en 3D : géométrie, corps réellement
simulé et prédiction distincts, lancement/pas/pause/interruption, état et ressources
inspectables, modification de scène avec révision explicite. Les commandes restent
celles du kernel, appliquées par l'hôte de développement ; aucune animation de
points présentée comme une exécution. Volume/vol reste la démonstration suivante ;
steering/smoothing complet, multi-agent, Minecraft, longue distance et bindings
restent dans le backlog. Ne pas transformer cette tranche en qualification globale.

### Décisions, raisons et alternatives

- **D01 — Reprendre les bases, pas les anciens propriétaires.** Examiner caméra,
  primitives, picking et rendu sous `reference/studio` avant port. Garder fenêtre,
  boucle, configuration et capture du shell actif. Aucun Runner/CBS/ancienne ABI
  reconnecté ; aucun nouveau graphe de build. Porter seulement les calculs utiles,
  avec leurs licences/provenance, dans les propriétaires approuvés du Studio.
  Alternative : recréer le vieux runtime pour alimenter l'affichage.
  S18/S33/S34 ; construction et composition S15/S16/S18.
- **D02 — Composer les mêmes modèles et le même protocole.** Utiliser Ground,
  générateur de mouvements, A*, préparation et `MovementExecution` publics.
  L'hôte Studio garde forces, contacts et observations ; l'affichage n'obtient pas
  l'autorité de déplacer le corps. Examiner le partage cohésif de l'hôte de
  développement validé pour éviter deux physiques divergentes, sans dépendance
  runtime→tests/Studio. Ne pas introduire un module/framework par helper.
  Alternative : animer les positions du sampler ou réimplémenter A* dans Studio.
  S01/S03/S55 ; physique limitée S51/S57/S58.
- **D03 — Repère de rendu explicite.** Positions de navigation en double ;
  conversion float seulement après passage au repère local du rendu. Montrer
  géométrie, corps, supports et trajectoires sans confondre points Ground et
  contacts physiques. Limites et capacités du premier hôte sont affichées.
  Alternative : reconduire les Vec3 absolus float et réglages cachés anciens.
  S41/S42/S43 ; outils graphiques S33/S34/S35.
- **D04 — Paramètres, événements et éditions au propriétaire.** Les réglages de
  navigation/physique et quotas sont explicites, inspectables et validés avant
  lancement ; aucun défaut dupliqué. Une édition invalide ne publie pas de scène
  partielle. Une édition acceptée change la révision ; une exécution engagée
  demande un arrêt physique, pas une disparition du corps. Toute nouvelle
  préparation/recherche est explicite. Pas de bus mondial, retry ou renouvellement
  de budget caché. Alternative : reconstruire et redémarrer à chaque image.
  S18/S12/S03 ; observation et interruption S01/S55/S03.
- **D05 — Qualification et stockage ciblés.** Réutiliser les arbres/SDK existants,
  limiter la validation aux composants changés et leurs consommateurs directs.
  Captures/profilage optés, destination et limites explicites, échec d'écriture
  visible ; pas de fichiers en runtime. Conserver les preuves utiles sans copies
  de SDK/objets. Alternative : campagne globale et archive complète par essai.
  Exigences U09/U10/U12 et règles utilisateur ; mécanismes S18/S33/S34.

Les sources et leurs limites sont dans [le catalogue](docs/research/refoundation_sources.md).
Cette tâche réalise les accords T02/T05 et la reprise Studio demandée ; un choix
majeur extérieur à ces accords doit être proposé avant implémentation. Préserver
le steering utilisateur et Foxglove. Ne pas faire passer les choix encore ouverts
de bindings, multi-agent ou configuration produit pour des décisions déjà prises.

### Précisions pour la première unité

- **D06 — Vue 3D avec profondeur et contrat local.** Reprendre le calcul orbital
  et l'offscreen RGBA/profondeur du Studio, adaptés en Y-up/double/local ; une
  interface privée de renderer cache Sokol et possède ses ressources entre
  initialisation et nettoyage GPU. Dimension, octets des deux attachments,
  sommets et commandes sont configurés/refusés explicitement. Pas de réduction
  cachée de résolution. Alternative : tri CPU approximatif des triangles dans
  le GUI ou buffers millionnaires recopiés de l'ancien renderer. S18/S33/S34 ;
  caméra/projection S59/S60/S41. Trois teintes de faces restent du style graphique,
  pas des paramètres de locomotion.
- **D07 — Preview avant commande.** Une scène de développement possédée fournit
  boîtes et triangles, construits une fois avec le builder Ground public. Le
  catalogue JSON de configuration appartient au Studio, converti au configure
  CMake ; aucune bibliothèque JSON/lecture de fichier ajoutée au runtime. Le
  corps reste explicitement au départ dans cette première unité. Caméra et
  génération de boîtes partagent leurs primitives sans reprendre les types du
  moteur retiré. Alternative : lier les fixtures de test au produit ou dessiner
  une topologie écrite pour la capture. S15/S16/S18 ; géométrie S18/S33/S34.

### Prochaine action

La [preview 3D](docs/studio.md#ground-preview) porte caméra, profondeur, boîtes et
topologie Ground, avec quotas et réglages explicites. Ce rendu ne déplace pas le
corps : il ne termine pas T10. Prochaine unité : composer le même parcours et
protocole natifs avec un hôte physique de développement partagé, puis les actions
de lancement/pas/pause/interruption et les observations inspectées. Examiner
comment sortir proprement les mécanismes utiles du banc T09 vers le propriétaire
de développement, sans dépendance Studio→tests ni duplication de physique.
Préparer aussi le contrat privé des éditions atomiques de scène et leur révision ;
aucune édition ou relance cachée par image. La navigation native ne doit pas être
modifiée pour satisfaire une capture. Documenter les résultats dans `docs/`, sans
remplacer le contexte T10 avant que ses cinq catégories soient qualifiées.

### Cinq catégories de validation

1. **Scène et rendu** : géométrie/corps/prediction identifiables, caméra et repère
   local, dimensions et captures réelles inspectées ; aucune ancienne source liée.
2. **Parcours observé** : recherche et application des trois mouvements depuis
   la géométrie, aller/retour et au moins une variante éditée, arrivée observée.
3. **Cycle et observations** : pas/pause/interruption, freinage/atterrissage,
   écart physique et propriétaire conservé jusqu'à accusé, absence de snap/rejeu.
4. **Éditions et réglages** : candidats invalides refusés, révisions périmées,
   changement de capacités/obstacle/géométrie et relance explicite, valeurs visibles.
5. **Ressources et intégration** : contrats Studio et régressions natives directes
   seulement, allocations/travail, captures bornées et erreurs d'IO, profil réel
   incluant la composition Studio lorsqu'elle fonctionne.

Pas de succès graphique supposé depuis un build ou un test sans affichage.
Annoncer séparément les OS/GPU réellement vérifiés et les capacités restantes.
