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

### Précisions d'implémentation de cette tranche

- **D06 — Primitive commune, contrat ouvert.** Durée fournie par l'appelant,
  positions/vitesses aux deux extrémités et état hôte opaque sous révision.
  Marche et dash utilisent une cubique d'Hermite représentée en Bézier ; saut
  emploie la même primitive avec composante verticale balistique sous gravité
  uniforme et changements de vitesse de décollage/atterrissage explicités.
  Ce sont des propositions que la physique hôte peut refuser, pas un moteur
  physique universel. Une extension fournit ses propres échantillons et bornes,
  sans devoir employer une cubique. Alternative écartée : endpoints sans
  trajectoire ou une hiérarchie de courbes imposée aux hôtes. S01/S02/S03 ;
  calcul et bornes S50/S51/S52. Ces primitives ne remplacent pas le smoothing.
- **D07 — Couvrir l'intervalle, refuser l'incertitude.** L'enveloppe de position
  utilise une évaluation par intervalles à arrondis extérieurs, sous doubles
  IEC 559 sans fast-math. Les enveloppes des dérivées sont conservatives ; elles
  peuvent refuser une courbe pourtant réalisable. Le monde vérifie corps,
  supports et capacités sur tout le mouvement, avec subdivision sous son quota
  si besoin. Dépassement numérique ou preuve limitée aux endpoints ne deviennent
  pas une validation. Alternatives : échantillonnage seul (peut rater un obstacle),
  solveur physique imposé (incompatible avec l'hôte). S50/S51/S52 ; S01/S02/S03.
- **D08 — Un contexte de travail pour deux consommateurs.** Déplacer le contexte
  emprunté de recherche vers `support/WorkContext` : mouvements et recherche
  partagent crédits cumulatifs et ressource PMR sans dépendance mouvement→A*.
  Une arène standard locale à la préparation récupère tout le scratch, même
  après exception. Le quota mesure ses blocs amont (surcoût compris), pas le
  RSS ni les modèles conservés par profil. Registre standard local, instances
  configurées retenues, aucune allocation virtuelle par candidat. Alternative
  écartée : copier les quotas/contexte ou créer un framework d'allocation.
  S18/S45/S03. Révisions, erreurs de callbacks et épuisements restent latents
  jusqu'au retour ; un callback ne peut les effacer en renvoyant `ready`.
- **D09 — Graphe implicite, actions reproductibles.** Une source de mouvements
  fournit états canoniques et propositions sous quotas ; un adaptateur de
  `SearchSpace` valide les propositions avant de transmettre coût/action à A*.
  Les identités d'actions redonnent la proposition sous la même révision : ne pas
  conserver une copie de chaque candidat pour chaque arête explorée. L'heuristique
  nulle est explicite, valable aussi pour des coûts nuls et des extensions hôtes.
  Les refus physiques éliminent une arête ; absence de capacité/preuve, données
  manquantes ou quota interrompent avec leur statut, jamais `noPath`. Alternative :
  précalculer tout le graphe par agent ou ignorer les arêtes non vérifiées.
  S02/S03/S40 ; propriété et ressources S18/S45/S03.
- **D10 — Échantillonner les supports, pas écrire les passages d'une scène.**
  Générer centres et points d'arêtes des polygones Ground, avec espacement public.
  Un sampler hôte convertit la surface discrétisée en états physiques/supports
  canoniques et peut proposer plusieurs vitesses/postures. Tester les modèles et
  durées autorisés vers les états du voisinage configuré ; aucune branche walk/
  jump/dash dans le générateur. Les données de support sont partagées, les arêtes
  restent implicites. Espacement, voisinage et durées définissent un modèle fini :
  son épuisement ne prouve pas l'impossibilité dans l'espace continu. Les points
  Ground seuls ne prouvent ni hauteur physique ni corps libre ; le sampler et la
  validation gardent cette responsabilité. Alternative : centres seuls (ratent
  des départs aux bords), liens manuels seuls (perdent les éditions). S02/S03/S53,
  comparaison pratique S54. Pas de dépendance Epic/Mercuna.
- **D11 — Courbes en repère relatif commun.** Les variantes translatées du
  parcours ont révélé une inflation des enveloppes par dépendance aux coordonnées
  absolues répétées dans l'arithmétique d'intervalles. Calculer contrôles,
  échantillons et bornes dans le repère initial du mouvement, puis ajouter
  l'origine une seule fois avec arrondis extérieurs pour les bornes. Préserver
  les endpoints déclarés et leurs tolérances ; la définition numérique peut
  changer de derniers bits. Alternative rejetée : recentrer seulement les bornes
  en conservant un sampler absolu sans borne de son erreur. S50/S51/S52.
  Garder rouge de translation, mesures Debug comparables et flammes avant/après ;
  aucune augmentation des budgets ou coarsening des contrôles physiques.
- **D12 — Commande puis accusé, un seul propriétaire physique.** Un petit
  protocole natif conserve au plus une commande en attente : début, intervalle
  d'avancement ou interruption. L'hôte vérifie identité/version d'observation,
  source, séquence et exclusivité du contrôle avant application. L'accusé distingue
  appliqué, refusé sans nouvel effet et résultat inconnu ; aucun rejeu automatique
  après un résultat inconnu. La dernière tranche inclut les effets physiques de
  terminaison et la libération du contrôle. Seule son observation valide établit
  l'arrivée. Alternative : supposer que publier une commande fait avancer le corps.
  S01/S03/S55 ; contrôle des ressources hôtes S56 (même écosystème que S55).
- **D13 — Observations et gardes partagées.** Réutiliser le contrôle borné des
  callbacks modèles pour l'échantillonnage en suivi. Au début, le candidat part de
  l'état réellement observé ; un réajustement doit être préparé explicitement et
  revalidé par composition, pas caché dans le suivi. Après application, comparer
  temps, position, vitesse et état hôte selon les tolérances publiques. Un quota
  épuisé peut bloquer la navigation sans empêcher une demande d'interruption O(1),
  sans callback/allocation comme `cancel` ; sa réalisation physique reste sous le
  budget explicite de l'hôte. L'interruption ne libère aucun contrôle avant accusé
  d'arrêt réalisé. Alternative : copier les gardes ou arrêter instantanément.
  S18/S45/S03 ; cycle d'observation/action S01/S55/S03.
- **D14 — Hôte physique de test, forces et contacts.** Le banc applique forces
  d'accélération et impulsions, puis intègre indépendamment les équations de Newton
  sous gravité uniforme. Les positions prédites ne sont jamais copiées dans le
  corps. Il vérifie aussi le déplacement réel contre les boîtes et les supports ;
  l'atterrissage relève de sa résolution de contact. Configuration physique,
  pas/durées et tolérances sont explicites. Le noyau n'impose pas cette physique
  à Minecraft ou aux modèles hôtes. Alternative : animer les échantillons du
  modèle et appeler cela une exécution. S51/S57/S58 ; séparation S01/S03/S55.

Les sources et leurs limites sont dans [le catalogue](docs/research/refoundation_sources.md).
Ces décisions réalisent l'accord T05 ; ne pas demander à nouveau l'autorisation
pour les mêmes trois modèles. Tout arbitrage majeur hors de cet accord doit
être proposé avant implémentation. Préserver exactement le document utilisateur
`docs/edgn/steering.txt` ; ses primitives/compositions devront rester compatibles
avec la locomotion, sans mélanger ses 126 entrées au registre des mouvements.

### Prochaine action

La [première unité de modèles](docs/kernel.md#movement-models)
est qualifiée : prédiction/validation physique substituables, trois modèles natifs,
registre, profils et ressources communes ; onze CTests par OS, consommateurs
installés et cinq catégories ASan/UBSan. Elle ne livre pas une exécution observée.
Les [bornes relatives](docs/kernel.md#movement-local-curves)
sont corrigées et mesurées sur le banc natif de préintégration, avec rouge,
entrées et flammes conservés ; ce résultat ne clôt pas le parcours observé.
La [génération Ground et la recherche mixte](docs/kernel.md#ground-movement-search)
sont qualifiées dans le modèle discret retenu : seize CTests par OS et dix
catégories ASan/UBSan, sans liens écrits pour une scène. Prochaine unité : commandes
réellement appliquées par un hôte de test, observations, continuité, perturbations
et interruption physique. Réutiliser les mêmes modèles/candidats, sans appliquer
leurs positions comme une animation ni créer un autre contrôleur de navigation.
Le profil représentatif devra alors inclure cette exécution.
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

La catégorie 3 est qualifiée pour ce modèle discret, pas toute géométrie ou
physique ; la catégorie 4 du parcours appliqué reste à réaliser. Les catégories
des unités précédentes ne remplacent pas les observations du parcours complet.
La tâche n'est pas la fin de l'objectif global. Le premier hôte de test ne
certifie ni la physique Minecraft ni une naturalité humaine universelle ;
les deux démonstrations Studio et leurs autres propriétaires restent à livrer.
