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
- **D08 — Un hôte de développement partagé, pas une physique du kernel.**
  Extraire le vérificateur de corps, les supports finis et l'actionneur du banc
  T09 vers `rgn-studio/src/simulation`, sans GUI ni dépendance aux tests. Les
  fixtures de régression dépendent de ce propriétaire de développement ; la
  cible kernel livrée ne dépend jamais de Studio. Corps, gravité, plan de contact,
  subdivision et quotas sont des entrées explicites. Les hooks fautifs restent
  dans les fixtures. Le petit calcul scalaire d'intervalles commun est déplacé
  vers les headers support installés, sans changement de ses opérations : Studio
  ne consomme pas de headers privés du kernel. Alternative : dupliquer la physique
  ou exposer le simulateur comme un composant de production. Ownership S18/S03/S55 ;
  physique limitée S51/S57/S58 ; inclusion numérique S50/S51/S52.
- **D09 — États d'ancrage exacts.** Le parcours de l'hôte doit partir de son
  observation, pas du point Ground le plus proche. La génération accepte des
  états hôtes exacts explicites avant ses échantillons, sous les mêmes quotas
  et révision, sans les fusionner ni inventer de liens. Leur insertion n'est pas
  une preuve de faisabilité : chaque transition conserve la validation complète.
  Alternative : téléporter le corps au nœud le plus proche ou un second générateur
  de graphe dans Studio. Cette capacité sert les positions hôtes arbitraires,
  pas une correction de capture. S02/S03/S40 et limites de ressources S18/S45/S03.
- **D10 — Composition et horloge explicites.** La vue dispose seulement d'un
  contrat de lecture/intents ; une case de commande bornée refuse l'occupation,
  puis la composition traite l'intent avant l'image suivante. La fenêtre ne
  connaît pas la navigation et appelle un callback standard fourni par `main`.
  Préparation/recherche, prédiction diagnostique et actionnement restent séparés.
  La pause gèle le monde de développement ; l'interruption demande un arrêt
  physique. Pas demandé, vitesse de lecture et nombre maximal de pas par image
  sont configurés ; le retard reste visible et seul le temps effectivement
  intégré est débité. Alternatives : application par le renderer, delta masqué,
  perte de retard ou simulation non bornée dans une image. S18/S33/S34 ; protocole
  observé S01/S03/S55, actionnement S51/S57/S58.
- **D11 — Scénarios desktop optés.** Rejouer des séquences de commandes réelles
  avant capture, avec nombre d'images fini et delta de test fourni explicitement
  si demandé. Aller, aller-retour et interruption au premier état aérien sont
  des scripts de qualification, jamais des branches du solveur. Aucun retry ou
  force de position ; les phases/coordonnées/autorité physiques sont écrites sur
  stdout seulement en mode scénario. Alternative : dessiner une animation de
  chemin et tester son dernier point. Exigences U09/U10/U17 ; séparation
  commande/observation S01/S03/S55 et cycle graphique S18/S33/S34.
- **D12 — Même graphe pour qualification sans GPU.** Une option CMake de
  développement désactive seulement les cibles desktop ; le modèle et ses tests
  utilisent les mêmes sources. Cela permet mesures/sanitizers Linux sans headers
  graphiques, dans l'arbre canonique Studio Linux. Gradle force le desktop pour
  les lanceurs produit : un cache passé en headless ne peut pas contourner un
  échec graphique ni lancer silencieusement un ancien binaire. Pas de nouveau
  produit/SDK ou graphe de compilation dupliqué. Alternative : compiler un petit
  programme de benchmark hors CMake ou qualifier Windows depuis un skip Linux.
  S15/S16/S18 et artifact producteur S35 (même projet que S16, non compté deux fois).
- **D13 — Une publication de scène, après arrêt observé.** Le propriétaire du
  parcours garde la scène publiée à adresse stable et une seule demande/candidate
  d'édition. La vue transmet un brouillon ; construction Ground, monde et modèles
  candidats sont préparés avant de toucher l'état publié. Un candidat valide
  demande l'interruption sur l'ancien monde ; sa publication attend l'autorité
  libre et une vitesse nulle. Vérifier alors le corps entier et son support dans
  le nouveau monde, sans changer position, vitesse ni horloge. Le support, dont
  l'identité dépend de la révision, est recalculé au même point physique. Détruire
  les anciens emprunteurs puis publier par déplacements sans exception, invalider
  chemin/prédiction et attendre une nouvelle commande explicite. Le corps conserve
  sa forme ; modifier ce corps ou introduire des supports non coplanaires reste
  hors capacités. Alternative : reconstruire le simulateur, déplacer le corps au
  nouveau départ ou continuer des commandes sous une géométrie périmée. Garantie
  d'exception/ownership S18, validité S03 et annulation observée S55, trois travaux
  indépendants ; aucune de ces sources ne rend une interruption physique atomique.
  Le pic contient la scène publiée et au plus un candidat, chacun sous ses quotas,
  plus un brouillon borné par son quota géométrique. L'admission linéaire des
  boîtes/supports est bornée par cette taille ; le quota de travail Ground couvre
  la construction, pas les destructions/allocateurs ni l'interface graphique.
- **D14 — Brouillon dans l'inspecteur et scénario d'édition explicite.** La vue
  édite ses valeurs locales (départ/destination, boîtes et portées), puis soumet
  le même intent borné ; elle ne construit ni n'applique. Les bornes non finies
  ou inversées sont refusées visiblement, pas corrigées silencieusement. Montrer
  révision, attente d'arrêt et refus. Un scénario desktop opté retire l'obstacle,
  réordonne les supports et déplace la destination au centre du dernier support
  depuis les données de scène, pendant un saut observé ; après publication il
  demande explicitement un nouveau plan. C'est un script de qualification, pas
  un choix du solveur ni un comportement automatique de production. Alternatives :
  mutation directe depuis le GUI, rebuild par image, ou capture d'une scène figée.
  Séparation S18/S33/S34 ; validité et résultat observé S03/S55/S18.

### Prochaine action

Les cinq catégories de T10 sont couvertes dans leur périmètre : [parcours observé](docs/studio.md#ground-journey),
[édition admise et qualification graphique](docs/studio.md#scene-edits).
Le modèle d'édition et ses parcours directs passent sur Windows/Linux, cinq
catégories d'édition sous sanitizers ; fenêtres D3D11 qualifiées séparément.
Pendant l'arrêt le monde reste en révision 1, puis la nouvelle arrivée est
observée en révision 2, sans remise à zéro du corps ou du temps. Les captures
compactes corrigées sont inspectées. L'essai de contrôle manuel du GUI a expiré
dans l'outil ; ne pas annoncer de clic manuel vérifié ni de rendu Linux.
Conserver les limites de l'hôte coplanaire et les profils CPU/mémoire retenus.

Prochaine action : terminer l'archive légère des preuves, commiter/pousser l'unité
graphique, puis remplacer entièrement cette tâche par le premier propriétaire
Volume du socle déjà approuvé. Aucun vol, steering, multi-agent ou binding n'est
déclaré livré par la clôture du parcours Ground. Ne pas rétablir d'ancien runtime.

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
