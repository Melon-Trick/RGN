# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T17a : observations voisines pour l'évitement multi-agent

### Contexte et exigences

U02/U03/U05/U07 demandent navigation multi-agent, mouvements hôtes composables
et mémoire bornée. Le [steering relatif](docs/kernel.md#steering-relative-range)
fournit des préférences et une réalisation sur l'hôte déclaré ; il ne constitue
pas un évitement. Passer au socle commun des observations voisines avant de
calculer ORCA ou de publier une option d'évitement sans service réel.

L'audit initial constate : MovementObservation possède déjà body/source/version,
time/state/owner ; MovementState porte position/vitesse/support/hostState.
MovementBody est une identité, pas une géométrie. MovementWorld::validate vérifie
un corps sur une trajectoire complète, sans API de voisinage ou d'enveloppe
multi-corps. SteeringTargetMotion est une observation ciblée empruntée, pas une
population d'acteurs. Ne pas recopier ces propriétaires dans un simulateur parallèle.
Owner d'exécution ne signifie pas coopération à ORCA.

### Autorité et invariants

- Choix techniques délégués : raisons, alternatives, limites et trois sources
  indépendantes avant code, sans approbation répétée. Seul sur main, commits/push
  cohérents, steering utilisateur/Foxglove/licences/FlameGraph préservés.
- Un kernel et les propriétaires/builders existants ; la physique et les modèles
  de mouvement appartiennent à l'hôte. Aucun mode walk/jump/dash/flight natif,
  ancien CBS, moteur par provider ou simulation de navigation dupliquée.
- Configurations communes/profils, unités, horizons, rayons et quotas publics ;
  aucun nombre de voisins, tolérance ou budget caché. État isolé, partages immuables
  bornés, emprunts/durées de vie/concurrence explicites. Pas de snapshots copiés
  pour chaque agent si une vue cohérente commune convient.
- Donnée incomplète, périmée, repère incompatible ou budget épuisé n'est pas un
  voisinage sûr. Ne pas transformer une troncature en absence d'obstacle.
- Une préférence/vitesse admissible dans un modèle cinématique ne certifie pas
  la rampe physique, un saut/dash engagé ou la réaction d'un acteur inconnu.
  L'autorité engagée n'est jamais retargetée silencieusement ; arrêt et refus
  suivent le protocole observé existant.
- Runtime indépendant du Studio/profilage, sans I/O ou dépendance distante ;
  réutiliser arbres/SDK et borner les sorties de développement optées. Tests du
  composant et régressions directes déclarés avant exécution, pas de campagne entière.

### Sources relues et premières conclusions — D48

Trois groupes indépendants, pas plusieurs pages comptées comme travaux nouveaux :

1. S01/[Reynolds](https://www.red3d.com/cwr/steer/gdc99/) : perception locale,
   combinaisons et séparation steering/locomotion ; pas certificat physique.
2. Famille S05/[ORCA](https://gamma-web.iacs.umd.edu/ORCA/),
   S06/[paramètres RVO2](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/params.html)
   et S102/[AVO, papier ICRA 2011](https://gamma-web.iacs.umd.edu/AVO/AVO.pdf) :
   réciprocité, voisinage/horizons et importance des limites d'accélération.
   Conservativement un groupe pour ces travaux liés. Les formules AVO supposent
   une convergence exponentielle de vitesse avec un paramètre partagé ; notre
   rampe constante par phase n'est pas ce modèle. Aucun code importé.
3. S103/[Nav2 Collision Monitor](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/) :
   sources datées, repères, validité et arrêt en cas de données expirées.
   Motive un refus explicite des données absentes/périmées ; n'est pas ORCA,
   une preuve de nos capteurs ou une autorisation de téléporter le corps à l'arrêt.

**D48 — Direction retenue, contrat détaillé à consigner avant réalisation.**
Une population observée cohérente et réutilisable, identités/enveloppes hôtes et
requêtes locales bornées, en réutilisant état/versions/ressources existants.
Commencer par ce service réel commun aux futurs consommateurs 2D/2,5D/3D,
ni flag d'évitement factice ni historique d'agents dans un registre partagé.
La complétude d'une requête sur le jeu d'entrée n'est pas une garantie que tous
les obstacles du monde sont perçus ou qu'un horizon futur est couvert.

Alternatives à comparer : requêtes fournies par l'hôte, parcours borné de snapshot,
index partagé (grille, kd-tree ou BVH). Mesurer construction, mémoire conservée,
requêtes clairsemées/denses et cas dégénérés avant de choisir ; aucun O(log N)
universel supposé. Pas d'index ni liste de voisins recopié par agent sans raison.
Le format des enveloppes, couverture spatiale/temporelle, modifications/révisions,
limites de requête et propriété du stockage restent à décider explicitement.

### Réalisation et critères de fin

1. Compléter l'audit des corps/repères/observations et consommateurs. Définir dans
   ce fichier le contrat minimum : identités stables, géométrie conservative
   fournie par l'hôte, source/temps/validité, couverture et coopération explicites.
   Une vitesse manquante n'est pas implicitement nulle ; un acteur inconnu n'est
   pas réciproque par défaut. Pas de duplication des observations existantes.
2. Choisir, sourcer et réaliser une population/vue et requête de voisinage réelle,
   partageable et bornée. Distinguer mémoire des entrées/index/sorties/scratch,
   setup et coût par agent. Révisions immuables ; pas de cache global caché,
   budget renouvelé ou résultats partiels présentés comme complets.
3. Déclarer le scope ciblé dans tools/test/DEVELOPMENT.md. Cinq catégories :
   données/repères, géométrie/couverture, propriété/mises à jour, composition/
   refus et ressources. Oracles indépendants sur population complète, cas denses,
   corps de tailles différentes, limites, doublons, données absentes et périmées.
4. Consommateur natif commun utilisant les observations hôtes existantes et un
   même snapshot pour plusieurs corps ; mesurer mémoire/travail sur plusieurs
   échelles sans affirmer un évitement non implémenté. Comparer les alternatives
   d'index sur les mêmes entrées ; profils/FlameGraph si boucle dominante pertinente.
5. Compiler/qualifier sur Windows/Linux et instrumentation ciblée. Exposer
   seulement le service réalisé aux builders/consommateurs ; aucune clé ORCA
   disponible avant son algorithme et son raccord physique effectivement qualifiés.
6. Documenter le résultat/contexte dans docs/, mettre remaining à jour sans
   cocher la coordination, commit/push puis remplacer entièrement ce bloc par
   la prochaine tâche (calcul d'évitement et domaine physique). Pas de journal ici.

### Prochaine action

Définir les enveloppes/epochs/couverture en réutilisant MovementObservation et
MovementBody, puis comparer les voies de voisinage avant de fixer l'API et le
stockage. L'objectif complet demeure actif : évitement/ORCA et coordination,
orientation, autres smoothing, dimensions, longue distance et bindings restent
au backlog. Aucun blocage externe identifié.
