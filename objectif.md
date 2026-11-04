# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T12 : mouvements de vol validés et exécution native observée

### Contexte et résultat attendu

Le [provider et graphe Volume](docs/kernel.md#volume-search) fournissent maintenant
une connectivité géométrique sous quotas, avec ancrages exacts et données absentes
explicites. Le [parcours Ground](docs/kernel.md#observed-execution) dispose déjà des
contrats de mouvement, recherche et exécution observée. Une route de points n'est
pas un parcours de vol : un corps, ses forces et sa capacité d'arrêt doivent être
validés avant de déclarer la seconde démonstration utilisateur fonctionnelle.

Réaliser d'abord une tranche native de vol entre obstacles 3D, en composant les
mêmes propriétaires que Ground. Les mouvements autorisés participent à la recherche ;
le suivi s'appuie sur des commandes physiques et des observations réelles. Le port
Studio viendra après cette qualification, sans runner parallèle ni animation de
points présentée comme de la physique. Aucun nouveau solveur, budget, type de
vecteur, propriétaire d'exécution ou génération de bindings pour contourner le besoin.

### Décisions, raisons, alternatives et sources

- **D01 — Réutiliser les contrats approuvés et auditer les primitives.** Examiner
  les modèles de translation et leur noyau cubique avant d'ajouter le modèle de
  vol : partager les calculs qui ont réellement la même sémantique, avec réglages
  publics et capacités explicites. La distinction marche/dash/vol appartient à
  leur mouvement/configuration, pas à trois copies de la physique. Ne pas imposer
  un contact de sol au vol. Alternatives : copier le modèle dash, nommer tout
  déplacement 3D « vol » sans vérifier ses hypothèses, ou nouvelle hiérarchie de
  modèles. Accord T05 D02/D06 ; fondements indépendants S02/S03/S51. Aucun contrat
  majeur hors accord n'est approuvé par ce choix de réutilisation.
- **D02 — Valider le corps pendant le mouvement et la recherche.** Les possibilités
  proviennent de Volume ; leur validité vient du modèle et du monde physique.
  L'identité inclut l'état qui conditionne la prochaine transition. Un chemin
  géométrique trouvé puis rejeté ne devient pas une boucle de retries ou une
  prétendue recherche complète de mouvements. Partager l'énumération des faces
  quand un second consommateur réel la requiert, sans recopier son algorithme.
  Alternatives : collision aux endpoints seulement, snap aux centres, filtre a
  posteriori revendiqué complet. Fondements S03/S02/S36 ; recherche S40/S07/S36.
  Déclarer le modèle discret et ses limites, sans promettre toute trajectoire 3D.
- **D03 — Conserver la disponibilité jusque dans l'adaptation mouvement.** Une
  route connue reste trouvable dans un monde partiel ; une frontière épuisée ne
  prouve pas l'impossibilité à travers des régions absentes. Faire suivre la
  complétude à travers les propriétaires existants, avec révision et quotas,
  sans drapeau de progression mutable par requête dans le monde partagé.
  Alternatives : ignorer l'inconnu, arrêter toute recherche à sa première rencontre,
  second solveur/reconstruction implicite. Fondements indépendants S03/S62/S40.
- **D04 — Hôte de développement réellement physique, arrêt explicite.** L'hôte
  Ground existant ne sait relâcher une interruption qu'après support et vitesse
  nulle ; cela ne constitue pas un arrêt aérien. Examiner forces, masse, gravité,
  freinage et collision de toute la continuation, puis définir la capacité de
  quiescence du modèle de test avant son raccord. Réutiliser l'intégration Newton
  et le protocole de commandes/observations quand approprié ; conserver les
  politiques de contact propres au domaine. Ne jamais écrire la pose prédite à
  la place de l'état appliqué, ni accuser réception d'un arrêt encore en mouvement.
  Alternatives : nouvel hôte copié intégralement, téléportation, succès prédit.
  Dynamique S57/S58/S51 ; observation/annulation S55/S03/S18. Box2D est une référence
  2D et MuJoCo un modèle plus général, pas des dépendances de production ni des
  preuves de la future implémentation. Aucun moteur physique générique revendiqué.
- **D05 — Une unité qualifiée avant Studio.** Réutiliser les arbres/SDK existants,
  sources et contrats natifs. Ajouter les scopes précis à leur apparition ; tester
  le composant changé et les régressions directes Ground seulement si un mécanisme
  partagé est modifié. Garder les cinq catégories ci-dessous et une FlameGraph
  d'un vrai parcours appliqué, hors oracle dense, avec compteurs et mémoire suivis.
  Aucun rapport runtime implicite, capture brute illimitée ou SDK par essai.
  Exigences U09/U10/U12, mécanismes S18/S15/S16. Un profil topologique ne remplace
  pas le profil du vol physique ; ne pas optimiser une fixture à la place du modèle.

- **D06 — Première primitive de vol contrôlé, sans contact.** L'audit confirme
  que la translation cubique utilise déjà les trois axes et des vitesses aux
  jonctions. Réutiliser cette implémentation et `TranslationSettings` dans un
  `FlightSettings` qui ajoute le plafond public d'accélération de contrôle
  (force par masse). Borner `accélération - gravité` sur toute la courbe, pas
  uniquement la vitesse ou l'accélération cinématique. La gravité est uniforme
  sous révision, le contrôle est omnidirectionnel ; pas de modèle d'aérodynamique,
  d'attitude, de carburant ou de décollage/atterrissage dans cette primitive.
  Refuser les endpoints avec support ; ne produire aucune impulsion. Réutiliser
  le contrat `endpointSupport` existant avec endpoints sans support : il valide
  les supports demandés, sans en inventer ni garantir un arrêt aérien de l'hôte.
  L'hôte garde masse, forces réalisables, corps et collision. Alternatives :
  alias de dash sans limite de poussée, supposer gravité nulle, ou recopier une
  physique de vol. Dérivées/enveloppes S51, contrôle/dynamique S58/S57 et validation
  hôte S03 : travaux indépendants. Étendre les cinq catégories mouvements et le
  consommateur public, sans revendiquer exécution observée ou graphe de vol.

- **D07 — Complétude transmise sans second mécanisme.** MovementSource expose le
  même contrôle final constant/sans exception que SearchSpace ; le défaut couvre
  les sources finies connues existantes. MovementSearchSpace le transmet seulement
  à l'épuisement, en gardant ses contrôles de révisions et de non-réentrance avant
  et après callback. Le crédit appartient déjà à A*, pas de double facturation,
  allocation ou progression stockée dans le monde. Alternatives : dupliquer A*,
  oublier la complétude lors de l'adaptation, ou arrêter une route connue dès que
  de l'inconnu existe ailleurs. S03/S62/S40, trois travaux indépendants ; unité
  ciblée sur le graphe de mouvements et ses régressions de recherche, sans prétendre
  que des opportunités Volume existent déjà.

Sources, alternatives et limites : [catalogue](docs/research/refoundation_sources.md).
Ces décisions appliquent T05 ; un nouveau choix public majeur hors cet accord
reste à proposer avant sa réalisation. Préserver le steering utilisateur, licences,
provenance et Foxglove. Pas de dépendance distante, vendor kernel ou réintroduction
d'un runner ancien.

### Prochaine action

La [primitive native](docs/kernel.md#flight-model) est qualifiée en préparation/
validation ; ce résultat ne qualifie pas une recherche ou une exécution de vol.
La [complétude du graphe de mouvements](docs/kernel.md#movement-completeness)
est transmise sans perdre les données absentes. Raccorder maintenant les possibilités
Volume validées pendant A*. Examiner ensuite l'arrêt aérien
de l'hôte de forces : consigner ses hypothèses concrètes et les interfaces affectées
avant réalisation. Livrer par unités cohérentes avec preuves et commit/push.
Ne pas considérer l'hôte Ground comme un hôte de vol par un changement d'étiquette.

### Cinq catégories de validation

1. **Possibilités et profils** : modèle/capacités/configuration autorisés ou refusés,
   déplacements dans les trois axes, ancrages exacts et états de jonction explicites.
2. **Trajets et corps** : détours horizontaux/verticaux, passage trop étroit,
   collision intermédiaire, forces/accélérations et domaine entier du mouvement.
3. **Exécution observée** : application, arrivée, aller/retour, perturbation et
   interruption avec arrêt physique ; absence de snap ou résultat prédit substitué.
4. **Révisions et précision** : obstacle changé, ancien candidat/payload refusé,
   données absentes, repères translatés et refus numériques sans marge cachée.
5. **Ressources et intégration** : travail, scratch/résidence, allocations refusées,
   package, régressions directes, mesures et profil CPU optés avec sorties bornées.

Documenter les résultats dans `docs/` avant de remplacer cette tâche. La tranche
native n'achève ni la scène Studio de vol, ni le multi-agent, ni la refonte globale.
