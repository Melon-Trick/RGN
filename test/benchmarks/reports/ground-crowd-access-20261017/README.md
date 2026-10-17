# Ground : accès occupés et observations terminales

17 octobre 2026, base `48c165d2484a3915c88df94f0e62b7a37735dd50`.
Ce lot livre une projection de résultats partagée entre campagne et visualisation.
**Aucun changement du solveur natif n'est intégré.** Les trois prototypes essayés
régressent sur une autre famille de courbes et restent exclus. PLAN-001 demeure
ouvert ; aucune campagne ci-dessous ne devient une réussite de navigation.

## Contrat livré

`tools/editor/campaign/outcomes.py` possède le contrat pur de comptage :

- `arrived` reste exactement le nombre historique d'événements `arrival_s` ;
- `observed_terminals` compte les états finaux natifs `terminal_observed` ;
- `terminal_without_arrival` compte les états terminaux sans événement enregistré ;
- `nonterminal` compte les acteurs dont l'état final n'est pas terminal.

Le rapporteur natif conserve volontairement l'échec initial : une arrivée après
alerte peut être observée sans produire d'événement `arrival_s`. La projection
ne change ni les alertes, ni les dates, ni les verdicts, ni le calcul strict
`passed`. Elle ne déduit pas la sécurité du seul état terminal. Les trois champs
d'état valent `null` si une ancienne ligne ne contient pas l'observation ; un
champ présent doit être un booléen. Un événement ancien peut aussi précéder un
nouveau départ : les deux compteurs restent indépendants.

Une passe en **O(n) temps/O(1) espace auxiliaire**, n lignes d'acteurs, sans
copie ni mutation des lignes. C'est une clarification du contrat de rapport,
sans gain de performance revendiqué. Aucun réglage comportemental ajouté.

## Diagnostic conservé

Même scène de flux opposés à64, grille explicite, préparation3Mio, observation
3600pas/60s. Rayon0,3m, hauteur0,6m, vitesse3m/s, accélération8, décélération12,
jerk64 ; seuil de progression1,25s, tolérance finale5m. Les valeurs sérialisées
exactes sont conservées dans chaque scène. Le quota omis2Mio continue de refuser
la préparation64 ;3Mio est un choix diagnostique explicite, pas un nouveau défaut.
Les quatre modes sont des familles publiques existantes, dont Hermite en mode1.

| Famille publique de courbe | Événements | Fins observées au repos | Non terminés |
| --- | ---: | ---: | ---: |
| Hermite (1), profil initial | 36 | 38 | 26 |
| Hermite optimisé (2) | 32 | 34 | 30 |
| Catmull–Rom centripète (3) | 34 | 53 | 11 |
| Spline naturelle (9) | 38 | 58 | 6 |

Les28 alertes du profil initial concernent26 acteurs encore non terminés et
deux terminés après alerte. L'ancienne formulation «28 restants» confondait
absence d'événement et absence de terminaison ; ses données brutes sont
conservées. Les modes2/3/9 échouent aussi au contrôle strict, dès493pas sans
arrivée. L'observation prolongée conserve tous les échecs. Les dix captures
longues du tableau/prototypes passent l'audit indépendant de séparation balayée
des sphères ; `physics=not_simulated` reste explicite. Cela ne certifie ni la
progression universelle ni un moteur physique hôte.

Les six acteurs non terminés du mode9 sont à vitesse et accélération nulles :
quatre ont un voisin garé très proche, deux se bloquent mutuellement. Les sondes
utilisent les prévisions, le moteur et les oracles natifs : aucun des36 détours
à amplitude entière n'est certifié ;62 des144 essais réduits le sont
individuellement contre les autres acteurs supposés immobiles. Cette observation
ne démontre pas une résolution collective ni une arrivée finale.

## Trois prototypes rejetés

Objets privés liés aux références gelées, jamais ajoutés aux sources propriétaires.
Mêmes scènes et réglages, mêmes oracles de corps/terrain/dynamique ; aucun seuil
relâché. La comparaison ci-dessous porte sur les fins observées à60s, avec
verdict d'échec conservé dans tous les cas.

| Essai privé | Mode1 (réf.38) | Mode9 (réf.58) | Décision |
| --- | ---: | ---: | --- |
| Raffinement dyadique de la vitesse au repos | 56 | 39 | Régression mode9, exclu |
| Tangentes et éloignement du voisin proche | 54 | 55 | Régression mode9, exclu |
| Affectation de grille à coût minimal | 60 | 30 | Régression mode9, exclu |

Le dernier essai réutilise **uniquement dans son exécutable privé** l'identité
de grille pour sonder une autre affectation. Il n'autorise pas à changer la
sémantique publique `tangent_grid`. Ses sources, commandes et identités restent
dans l'archive, sans bibliothèque ou mode livré. Aucun de ces essais n'est une
optimisation qualifiée ; aucune mesure CPU comparative n'est revendiquée.

## Quatre catégories de validation

1. **Projection/oracle** :14 tests du contrat de foule passent dans le CTest
   `editor-crowd-audit`, dont trois nouveaux groupes : indépendance et immutabilité,
   observations historiques absentes, booléens invalides/champ événement absent.
2. **Consommateurs réels** : scope `crowd-outcomes`,4/4 Windows et4/4 Linux :
   audit, continuation après alerte, refus du producteur de lissage absent,
   rapports historiques. Le garde de continuation confirme0événement/1fin au
   repos tout en gardant l'échec et la première alerte identiques. Rejeu positif
   supplémentaire via `crowd_matrix.run` :4événements/4fins, verdict réussi.
3. **Relecture des diagnostics** : dix rapports natifs, SHA256 avant/après
   identiques, événements historiques inchangés, audits balayés positifs ;
   trois prototypes exclus sur régression. Les six exécutions strictes/longues
   des modes2/3/9 et les premiers refus restent conservés.
4. **Visualisation/frontières** : deux images générées depuis les traces natives,
   inspectées, axes identiques ; un ancien rapport s'affiche en événements mais
   refuse explicitement le rendu terminal. Rapporteur Linux bit-identique
   (`f683c24f…`), DLL C Windows bit-identique (`96ddf273…`). SDK, ABI1.128,
   schéma et défauts inchangés ; les anciens benchmarks/FFM restent des preuves
   héritées par identité, **pas une nouvelle exécution**. Aucun nouveau profil
   CPU, campagne Recast, GUI ou scan global revendiqué pour ce lot Python.

Rendu de gauche : mode1 ; droite : mode9, pas un avant/après de correctif.
Vert : événement sans alerte ; rouge : alerte conservée, même si l'acteur finit
ensuite au repos ; orange : non terminé sans alerte ; tirets : région finale.
Le titre «au repos» compte les observations, indépendamment de ces couleurs.

![États terminaux observés](terminals.png)

[Même capture comptée en événements enregistrés](events.png).

## Suite et recherche

Examiner la guidance des routes d'accès occupées avec les services communs de
requête et d'occupation. La pression d'occupation actuelle est un coût souple,
pas une exclusion corporelle. Les détours locaux certifient un mouvement sûr,
sans mémoire d'un contournement complet ou garantie d'ordre d'accès. Les
observations ci-dessus motivent cette investigation ; elles ne prouvent pas
qu'un remplacement précis résoudra toutes les situations.

Les approches primaires consultées combinent évitement local et coordination
spatiale : [MAPF local pour les blocages ORCA](https://arxiv.org/abs/2107.00246),
[C-ORCA*, texte primaire](https://arxiv.org/html/2606.22757v1). Ce dernier couple
guidage MAPF et dépendances de corridors, avec attente et dégagement d'agents
immobiles ; il reconnaît encore des minima locaux en congestion extrême. Son
modèle de disques plans ne remplace pas nos contrats d'accélération, jerk,
corps et terrain. Aucun code de ces travaux n'a été importé.

## Rejeu et pièces

```powershell
python tools/test/development.py --scope crowd-outcomes --build build/Windows/editor --configuration Release --jobs 2
python tools/visualization/render_crowd_arrival_region.py <mode1> <mode9> <image.png> --terminal-observations --side-by-side
```

[Qualification](qualification.json), [index SHA256](evidence-index.json),
[preuves, prototypes exclus et commandes](evidence.tar.xz). Les scripts de
diagnostic sont conservés comme preuves d'essais rejetés ; les exécutables et
objets privés restent dans les références locales. Les campagnes Linux ont écrit
leurs rapports vivants sous `/tmp`, puis copié les résultats achevés. IDE : une
seule racine VCS, dépôt principal ; aucun fichier Foxglove modifié.
Archive :129 fichiers vérifiés individuellement,10 159 212octets, SHA256
`b8b6ef8d92f8cabf857b569f831a469afa970c3c36c749ad295da167d91cb59d`.
