# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T15 : contrat de réparation et composition multi-agent

### Contexte et résultat attendu

U05 demande encore LPA*, D* Lite et D*, après les
[recherches statiques A*/Dijkstra qualifiées](docs/kernel.md#dijkstra).
SearchQuery.advance fractionne une recherche mais ne répare pas un monde modifié.
Le service courant invalide la requête sur changement de révision. Les providers
Ground/Volume, mouvements et séquences ont leurs propres identités et durées de
vie ; ils ne deviennent pas un graphe dynamique stable par une simple interface.

L'utilisateur réaffirme la priorité à un terrain rendant le multi-agent facile.
U02/U07/U18/U19 demandent que cette réparation reste un service de planning
composable : données communes partagées, état de session isolé, résultats et
ressources observables. Une coordination supérieure doit pouvoir demander,
comparer, annuler et faire admettre des propositions sans entrer dans le solveur,
ni transférer arbitrairement l'autorité physique. Aucun multi-agent déjà qualifié
n'est déduit des tests de deux requêtes intercalées de T14.

Préparer une proposition concrète des contrats de réparation et de leurs
raccords aux propriétaires existants, avec exemples C++, coûts, limites et
sources ; la soumettre à revue avant tout nouveau contrat public. L'objectif
reste la réalisation des familles demandées, pas la seule écriture d'un plan.
LPA*, D* Lite et D* ne sont pas trois noms d'un même algorithme. La proposition
doit identifier une première implémentation et ce qu'elle laisse aux suivantes.

### Autorité et décisions de travail

- **D01 — Besoins acquis, contrat à revoir.** Ne pas redemander si le produit
  doit être multi-agent ou offrir ces trois algorithmes : c'est demandé.
  En revanche, ne pas imposer une nouvelle API de session/update par simple
  recommandation. Respecter le cadre d'organisation déjà approuvé ; aucun nouveau
  module ou moteur, ancienne ABI/session/CBS ou faux réglage de builder.
- **D02 — Audit avant API.** Examiner SearchSpace/SearchQuery/SearchRegistry,
  les sources Ground/Volume et MovementSource, identités/actions, révisions,
  construction/destruction et préparation de séquences. Relever précisément ce
  qui est stable entre deux versions et ce qui ne l'est pas. Ne pas prétendre
  réparer des IDs régénérés sans correspondance explicite. Localiser les coûts
  de prédécesseurs/successeurs, filtres et revalidation physique. Sources à
  confronter : S66/S08 (famille LPA*), S67 (D*), S03 (validité hôte) et S18
  (ownership), sans compter deux travaux liés comme deux preuves indépendantes.
- **D03 — Mise à jour explicite, sans reconstruire en cachette.** Comparer
  deltas complets révisionnés, source fournissant les changements et remise à
  zéro explicite. Définir suppressions/ajouts/coûts, déplacement départ/but,
  changement de profil/mouvement et données absentes. Échec/refus conserve une
  signification observable ; ni plan périmé publié, ni rebuild/retry implicite
  sous un nouveau grant. Les sources algorithmiques établissent des hypothèses
  différentes : documenter les alternatives, ne pas les fusionner par slogan.
- **D04 — Préparer réellement le multi-agent.** Données monde/profils partagées,
  état de recherche/réparation possédé par demande/session, quotas individuels et
  amont partagé explicitement. Résultat exploitable indépendamment du solveur,
  avec provenance, actions/états complets et sens temporel explicite. La future
  coordination consomme ces faits, pas un accès mutable aux tables internes.
  L'exécution engagée garde une seule autorité par corps ; changer une session
  ne remplace pas une interruption physique observée. S18/S03/S01 ; S05 précise
  que l'évitement local réciproque a ses propres hypothèses et ne remplace pas
  la validité physique ou l'admission de mouvements arbitraires.
- **D05 — Sobriété et preuves.** Pas d'interface par helper, dispatcher global,
  copie du monde par agent ou choix présenté comme performant sans mesure.
  Chiffrer mémoire retenue/scratch, coûts de mise à jour/parents/file et vie des
  versions. Comparer à des recherches statiques depuis zéro sur les mêmes
  changements/résultats seulement lorsque pertinent. Garder FlameGraph pour un
  vrai workload, avec capture optée/bornée. Sources ressources S18/S72/S73 ;
  algorithmes S66/S67/S75, avec limites à expliciter par décision concrète.

### Sources et alternatives à confronter

S66 LPA* et S08 D* Lite relus : réutilisation d'informations et réparations,
mais même famille de travaux, sans les compter deux fois pour fabriquer une
validation indépendante. S67 Stentz décrit un autre algorithme D*, S75 une
référence de recherche statique, S03 la validité spécifique à l'intégration,
S18 les ressources et interfaces, S01 la séparation choix/steering/locomotion,
S05 ORCA les hypothèses d'évitement réciproque. Références dans
[le catalogue](docs/research/refoundation_sources.md). Chaque choix proposé
recevra au moins trois sources pertinentes indépendantes avec ses limites.

Alternatives à comparer avant sélection : session dédiée par famille contre
mécanismes communs limités, prédécesseurs calculés contre index conservé,
deltas complets contre remplacement explicite de source, invalidation totale
contre réparation effectivement possible. La réutilisation d'anciens résultats
et le partage de mémoire n'autorisent aucune révision ou validation inventée.

### Cinq catégories de qualification à définir avec la proposition

1. **Réparation et coût** : hausses/baisses, ajout/suppression, obstacle découvert,
   séries de changements comparées à un oracle statique indépendant.
2. **Identités et mises à jour** : états/actions conservés ou retirés, départ/but,
   révisions/deltas incomplets, profils et capacités ; refus explicites.
3. **Ressources et vies** : état retenu borné, scratch/allocation/refus, chaque
   étape sous grant explicite, nettoyage sans chaîne de versions illimitée.
4. **Composition future multi-agent** : deux sessions intercalées sur données
   communes, profils différents, arrêt/replan sans contaminer l'autre demande.
   Déclarer si l'essai ne porte que sur le planning ; pas de fausse coordination.
5. **Raccord réel** : builders/package et providers effectivement supportés,
   résultat complet revalidé avant exécution ; statique conservé comme alternative
   explicite, pas un fallback caché présenté comme réparation.

La revue documentaire ne qualifie aucun algorithme. Avant implementation,
fixer les scopes ciblés dans tools/test/DEVELOPMENT.md ; conserver les arbres,
SDK, licences et preuves bornées. Aucun test complet du produit par défaut.
Ne pas modifier le steering utilisateur ou Foxglove.

### Prochaine action

Auditer les propriétaires et établir une matrice des invariants disponibles /
manquants pour réparation et consommation multi-agent. Comparer les mécanismes
avec trois sources indépendantes par choix, écrire dans ce fichier la proposition
C++ concrète et la question de revue nécessaire. Poursuivre les travaux de
conception autorisés sans coder le contrat encore non approuvé. Après accord,
implémenter une tranche réelle, qualifier, documenter dans docs/, commit/push,
puis remplacer entièrement cette tâche. Pas de journal de tâches terminées ici.
