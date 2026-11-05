# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Lot actif — T16d.3 : profils et admission haut niveau du suivi

U02/U04–U07/U16/U18–U22 demandent des services configurables et composables par
builders. Le [suivi natif](docs/kernel.md#path-following-native) choisit maintenant
une cible bornée et une vitesse physiquement réalisable avec continuation, sous
permissions, quotas et l'unique autorité existante. Ses décisions, tests et
mesures sont dans docs/. Les [plans/sessions](docs/kernel.md#owner-smoothing)
possèdent déjà la proposition et son éventuelle transformation par smoothing.

Il manque leur consommation naturelle du suivi : l'usage habituel ne doit pas
extraire puis reconstruire manuellement un guide et une autorité. Raccorder la
configuration commune/profil/requête et ces owners, après la dernière proposition
transformée. La consommation Studio suit ce raccord natif, sans nouveau pipeline.
Le [classement des 126 intentions](docs/navigation.md#steering-composition) reste
la cible globale ; ni cette primitive ni les deux démonstrations ne la ferment.

### Autorité et invariants

- Choix techniques délégués dans le produit convenu : avant code, contexte,
  décision, trois sources primaires indépendantes pertinentes, alternatives,
  limites et qualification. Aucune validation étape par étape ; demander
  seulement une intention produit manquante ou un changement de périmètre.
- Travail seul sur main. Préserver steering utilisateur/Foxglove/licences/
  fixtures/FlameGraph. Commits/push cohérents et ciblés ; runtime indépendant
  de Studio/Minecraft/profilage, aucune dépendance GitHub de production.
- États complets, unités/frame/corps, modèles et réglages explicites. Aucun
  comportement métier walk/jump/dash/flight dans le kernel ; vitesses, poids,
  tolérances, plafonds et budgets publics. Ni défaut caché ni retry/faux succès.
- Une MovementExecution et un propriétaire physique. Pas d'écrasement d'autorité
  présente, renouvellement implicite de grant ou mutation d'une commande engagée.
  Reçus inconnus/arrêt observé demeurent indépendants du planning.
- La préférence et sa continuation physique prédite ne sont pas des observations.
  L'admission prépare encore la phase depuis l'état réel. Pas de projection
  implicite d'un endpoint réalisé sur un ID canonique pour réparer la recherche.
- Permissions par identité d'objet et fences liées au guide FINAL exact, après
  smoothing. Une nouvelle proposition exige une nouvelle liaison ; ni ancien
  ordinal réutilisé ni policy supprimée silencieusement après transformation.
- Une configuration reste immuable pour l'autorité admise ; une nouvelle version
  ne réécrit pas son programme. Les modèles/permissions ne sont pas un property bag.
- Monde/géométrie partagés, état par agent isolé, pas de matrice de paires copiée.
  Vies PMR/modèles/registre/monde explicites ; callbacks sérialisés, coopératifs,
  non réentrants/non préemptibles. Scratch/résidence/contrôles mesurés séparément.
- Disque : réutiliser arbres/SDK. Captures possédées/bornées et limites d'écriture
  APRÈS build ; aucune reconstruction, IO, cache ou rapport runtime implicite.
  Retrait des dérivés uniquement par chemins/empreintes vérifiés.

### Décisions initiales avant code

**D27 — Résolution dans le propriétaire existant.** Ajouter la section typée
nécessaire au résolveur commun, avec provenance, autorisation de surcharge et
validation de CHAQUE couche, même ensuite remplacée. Poids/clés copiés et bornés,
zéro explicite conservé, nullopt = héritage selon la convention existante.
Les mêmes SteeringSettings résolus alimentent préférences et suivi : adapter
la surface native si nécessaire plutôt que créer deux réglages concurrents
pour la même préférence. Une configuration disponible n'active pas le suivi
sans sa sélection/permission explicite à l'admission. Un suivi demandé sans
ressources/registre/réglages compatibles est refusé, jamais remplacé par un
parcours sans suivi. S69/Spring (ordre et objets structurés), S70/ROS Parameter
API (propriétaire/validation atomique) et S79/Protobuf Field Presence (présence
versus valeur nulle) sont trois projets indépendants, relus pour cette étape.
Aucun framework ou format repris. Alternatives : propriétés libres, fusion
récursive implicite, copie concurrente de SteeringSettings ou mutation live.
Les limites de collections/travail/résidence doivent être précisées dans les
surcharges de resolve existantes avant code ; ne pas prétendre borner la
configuration entière avec une seule longueur de clé.

**D28 — Lier au dernier guide lors de l'admission.** Construire le service natif
sur la proposition effectivement transférée/admissible, sous le grant explicite
et les guards de l'owner. Préférer cette liaison transactionnelle à une policy
cachée attachée avant smoothing puis invalidée/supprimée. Une destination déjà
occupée ou une autorité non résolue doit être refusée AVANT ce travail. Échec de
construction avant publication : conserver le guide, pas de commande ou nouveau
contrôleur ; annulation/réentrance/stale suivent les règles existantes.
S18/ownership, S03/validité du mouvement et S55/autorité/effets sont trois groupes
indépendants. Le partage des inputs ne vaut pas leur validité physique actuelle.
La session peut préparer un nouveau planning sans remplacer son exécution ;
sa policy engagée conserve ses données et l'observation reste l'unique progrès.
Pas de reanchor par ancien ordinal ou par proximité d'une vitesse réalisée.

Sources/versions/limites : [catalogue primaire](docs/research/refoundation_sources.md).
L'API exacte d'admission, les collections possédées et les erreurs de résolution
seront inscrites ici avant implémentation, après lecture des owners/résolveurs.
Ce lot n'attend aucune nouvelle approbation utilisateur.

**D29 — Contrat de données retenu avant code.** Retirer SteeringSettings de
PathFollowingSettings ; le builder natif reçoit explicitement registre et
SteeringSettings. NavigationSettings/Overrides ajoutent une section following
(sélection native, span de poids, maximumPolicyBytes). Le résolveur copie les
poids choisis dans un bloc PMR immuable partagé par les copies de configuration ;
la vue publiée reste possédée par NavigationConfiguration. Pas de vecteur de
poids recopié par agent. Le resolve avec ressources reçoit maximumFollowingCandidates
et maximumFollowingBytes ; l'ancien resolve sans grant refuse ces inputs avec
resourcesRequired. Valider toutes les couches sous crédits, bornes de clé et
collection ; partager le bloc d'une base non modifiée, sans ancestry retenue.
Refus distincts collection/work/memory/allocation, zéro et provenance préservés.
Les allocations du bloc sont plafonnées ; les clés/valeurs natives standard et
contrôles externes gardent leur comptabilité séparée, pas de promesse RSS.
S69/S70/S79 fondent les couches/présence, S18/S74/S73 les propriétaires et PMR
(trois travaux distincts pour chaque frontière). Alternative : vecteurs copiés
par config, spans empruntés échappant au resolve ou deuxième schéma parallèle.

**D30 — Contrat d'admission retenu avant code.** Plan.follow(destination VIDE,
execution, input, preparationWork) et Session.follow(execution,input,work)
composent le même builder natif. input contient registre possédé, permissions
de l'exact dernier guide et révision de policy ; paramètres/poids/checks viennent
de la configuration résolue. Les méthodes execution/admit existantes sélectionnent
explicitement le mode sans suivi. Le refus d'un follow ne s'y replie jamais.
Plan garde son grant d'exécution initial ; preparationWork ne le renouvelle pas.
Session reçoit explicitement le grant de préparation/exécution. Vérifier les
slots/autorités AVANT allocation ; garder le guide si la préparation échoue.
Une ancienne autorité Session terminale peut être retirée sur cet appel explicite,
avant publication et avec vérification des callbacks de retrait. Résultat
committed distingue transfert du guide et effets physiques : ceux-ci restent
soumis à observation/préparation/reçus. Réentrance, annulation et epochs restent
gardés pendant préparation ET retrait. S18/ownership, S03/validité et S55/autorité
sont trois groupes indépendants. Alternative : policy attachée avant smoothing,
nouvelle autorité/wrapper ou remplacement caché d'une commande engagée.

### Travail et qualification attendus

1. Inspecter configuration/navigation/session et leurs consommateurs ; fixer la
   surface minimale de sélection et d'admission, l'ownership des registres,
   provenance, grants, quotas, refus et capacités de surcharge. Unifier les
   paramètres de steering avant d'ajouter une seconde source de vérité.
2. Inscrire la décision précise et le scope dans tools/test/DEVELOPMENT.md AVANT
   code. Étendre seulement résolveur/owners/services réellement consommés ;
   retirer les chemins/API remplacés avec leurs enregistrements et exemples.
3. Cinq catégories significatives : résolution/permissions de couches,
   composition physique sol/Volume, transaction/admission, autorité/epochs,
   ressources/vies et consommation SDK dans ces catégories. Tester le guide
   effectivement lissé puis suivi jusqu'à l'arrivée, les refus sans repli,
   reçus inconnus et autorité déjà présente ; pas des assertions de menu.
4. Compiler/rejouer le composant et ses seules régressions directes sur
   Windows/Linux ; instrumenter les catégories touchées et réutiliser les deux
   SDK/consommateurs. Aucun solveur/provider/desktop inchangé en campagne générale.
5. Mesurer mémoire/CPU sur le pipeline raccordé et conserver un profil borné
   lorsque pertinent. Source actuelle, commandes, configuration et charge
   comparables ; aucun gain global depuis une autre charge.

### Prochaine action et sortie

Confronter D27/D28 aux méthodes execution/admit et resolve existantes, inscrire
le contrat détaillé puis réaliser le raccord commun. Documenter preuves/limites
dans docs/, commit/push, remplacer le bloc courant par la consommation Studio.
T16 reste ouverte sur les autres primitives/compositions, orientation,
évitement/ORCA et coordination ; longue distance, dimensions et bindings restent
au backlog global. Aucun blocage externe identifié.
