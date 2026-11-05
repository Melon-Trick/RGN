# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16d.4 : consommation Studio du suivi commun

**Priorité de lisibilité avant extension Studio.** L'utilisateur propose un
`.cpp` par mode/algorithme. L'[organisation des stratégies](docs/architecture.md)
retient un fichier par implémentation cohésive, avec mécanismes partagés et sans
fichiers alias. Le [rangement motion qualifié](docs/architecture.md#rangement-des-implémentations-motion--d33)
sépare les stratégies de steering/smoothing et leurs services communs. Constat
restant : récurrences incrémentales dans incremental.cpp ; le moteur best-first
statique est déjà partagé intentionnellement. Avant déplacement,
délimiter les algorithmes et leurs helpers, mettre à jour CMake/consommateurs,
retirer les anciens chemins, appliquer le formateur et tester seulement les
familles déplacées et leurs régressions directes. S18/S91/S92, alternatives et
limites dans docs/architecture.md ; le rangement recherche reste à réaliser. Il ne change
ni les contrats publics, ni les budgets, ni le périmètre de ce lot Studio.

U04/U06/U07/U09/U16/U18–U22 demandent un produit unifié et inspectable. Le
[suivi natif](docs/kernel.md#path-following-native) et son
[raccord aux profils/Plan/Session](docs/kernel.md#owner-following) sont qualifiés
dans leurs périmètres. Les paramètres de steering ont une seule source résolue,
les poids sont possédés/partagés et l'admission lie le dernier guide après smoothing.
Leurs décisions, preuves et mesures sont dans docs/, pas un journal ici.

Studio consomme déjà [le smoothing commun](docs/studio.md#studio-smoothing),
mais ne sélectionne pas encore ce suivi. Raccorder son hôte de développement
au même Plan.follow ; l'usage habituel ne reconstruit ni guide ni contrôleur.
Montrer ce qui est réellement préparé, commandé et observé, en conservant les
mouvements hôtes mixtes, les éditions et l'arrêt physique existants.
Le [classement des 126 intentions](docs/navigation.md#steering-composition) reste
la cible globale ; ni cette primitive ni les deux démos ne la ferment.

### Autorité et invariants

- Choix techniques délégués dans le produit convenu : avant code, contexte,
  décision, trois sources primaires indépendantes pertinentes, alternatives,
  limites et qualification. Aucune validation étape par étape ; demander
  seulement une intention produit manquante ou un changement de périmètre.
- Travail seul sur main. Préserver steering utilisateur/Foxglove/licences/
  fixtures/FlameGraph. Commits/push cohérents et ciblés ; kernel indépendant
  de Studio/Minecraft/profilage, aucune dépendance GitHub de production.
- Studio fournit ses déclarations walk/jump/dash/vol et ses permissions : jamais
  une fabrique métier ajoutée au kernel. Paramètres/vitesses/distances/poids/
  tolérances/horizons/budgets publics. Defaults de démo dans leur propriétaire
  existant uniquement ; aucune nouvelle constante comportementale cachée.
- Une MovementExecution/un propriétaire physique. Commandes, reçus inconnus et
  arrêt observé restent indépendants du planning. Ni mode de repli après refus
  de follow, écrasement d'autorité présente ou renouvellement implicite de grant.
- Le guide avant steering reste une proposition de référence. Une préférence
  n'est pas une commande, une commande préparée n'est pas une observation.
  Ne pas réévaluer une policy pour fabriquer une preview qui prétendrait montrer
  la commande déjà choisie. Positions réelles uniquement depuis l'hôte observé.
- Modèles permis par identité via le catalogue résolu hôte ; fences de suivi
  liées au dernier guide. Préserver les événements/impulsions et la destination
  finale ; aucune vélocité réalisée convertie en ID canonique par proximité.
- Une édition/configuration publiée vise les prochaines demandes après le
  protocole existant d'arrêt/retrait. Ne pas muter une policy engagée. Snapshots
  d'inspection réinitialisés pour une nouvelle tentative/édition publiée.
- Vies PMR/modèles/registre/monde explicites ; callbacks sérialisés, coopératifs,
  non réentrants/non préemptibles. Pas d'historique d'agent dans un registre partagé.
- Disque : réutiliser arbres/SDK ; captures possédées/bornées, limites APRÈS build.
  Pas de reconstruction/IO/cache/report runtime implicite. Retrait des dérivés
  inspectés uniquement par chemins/empreintes vérifiés.

### Décisions initiales avant code

**D31 — Consommer le propriétaire commun.** Étendre JourneySettings/profile et
l'appel de transfert existant de SceneJourney : sélection explicite du suivi,
réglages typés/résolus et permissions hôtes. Utiliser Plan.follow après le stage
smoothing final ; conserver le chemin execution explicitement sans suivi.
La construction native ne devient pas une implémentation de suivi dans Studio.
S01/Reynolds (steering/locomotion), S03/OMPL (validité du mouvement) et S55/autorité
sont trois groupes indépendants. Alternatives : nouveau runner/controller,
mutation d'un mouvement actif ou branche de navigation par domaine.

**D32 — Configuration et faits d'inspection.** Réutiliser le résolveur et les
réglages communs de steering, avec poids et quotas de résolution/policy/scratch
explicites. Les modèles permis sont sélectionnés dans le catalogue du profil,
pas automatiquement depuis un nouveau mouvement commun. S69/Spring, S70/ROS
Parameter API et S79/Protobuf Presence sont trois projets pour présence,
validation et couches. S01/S03/S55 fondent la séparation guide/commande/corps.
Aucune nouvelle garantie de steering continu/ORCA/naturalité issue d'un panneau.
Avant code, préciser les champs, vies, ressources, états d'erreur et le rendu
minimal utile à l'utilisateur ; une courbe de référence n'est pas la réalisation
courante. Pas de sampler/preview qui consomme silencieusement les crédits de
l'autorité ou masque une commande en attente de reçu.

Sources/versions/limites : [catalogue primaire](docs/research/refoundation_sources.md).
L'API hôte Studio, les valeurs de démonstration et le scope seront inscrits ici
avant implémentation après lecture des consommateurs existants. Ce lot n'attend
aucune nouvelle approbation utilisateur.

### Travail et qualification attendus

1. Lire SceneJourney.profile/found/synchronize/édition, défauts, formulaire,
   inspection, catalogue de clés persistées éventuel, CLI et tests Studio. Définir
   la sélection explicite, les ressources/vies et les faits réellement montrés.
2. Inscrire contrat détaillé/alternatives/limites et scope dans
   tools/test/DEVELOPMENT.md avant code. Porter par les owners/services existants,
   enlever les chemins remplacés sans restaurer ancien runner/ABI/navigation.
3. Cinq catégories pertinentes : parcours physiques, permissions/événements,
   autorité/reçus/arrêt, éditions/provenance, ressources/isolation. Au sol mixte,
   ne pas inventer un changement de vitesse quand les événements sont fixes ;
   ajouter un parcours autorisé de marche continue pour prouver le steering.
   Vol avec obstacles et arrivée réelle, marche/saut/dash conservés, refus sans
   repli, zéro, quotas, allocations, profils intercalés et nouvelles éditions.
4. Tester composant/directes régressions uniquement sur modèles CPU Windows/Linux.
   Construire et inspecter les scénarios desktop Windows/D3D11 existants adaptés
   au suivi : vrais corps/arrivée/interruption/édition, captures optées bornées.
   Distinguer validation de liaison GUI, scénarios automatiques et clic manuel ;
   aucun desktop Linux ou Minecraft qualifié sans son propre raccord.
5. Profilage CPU/PMR et FlameGraph opté sur le pipeline réellement raccordé,
   sources/commandes/configuration/limites conservées. Comparaisons seulement à
   charge identique, aucun gain global depuis la capture native différente.

### Prochaine action et sortie

Confronter D31/D32 au profil et au transfert SceneJourney, puis fixer contrat
et scope avant le portage. Après qualification : contexte/résultats/preuves dans
Studio/docs, remaining sur preuves, commit/push, remplacement du bloc courant
par l'audit T16 et sa prochaine famille réellement nécessaire.
Les autres primitives/compositions, orientation, évitement/ORCA et coordination,
longue distance, dimensions et bindings restent au backlog global. Aucun blocage
externe identifié ; l'objectif complet demeure actif.
