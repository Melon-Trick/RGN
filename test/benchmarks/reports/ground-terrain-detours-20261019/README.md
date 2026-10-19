# Détours après refus d’une prévision ordinaire

Qualification du 19 octobre 2026, PLAN-001. Référence livrée `9a2de708` ; noyau/profil avant ce lot identique à `6693591a`.

Le mode natif `stopping` certifie un freinage collectif puis essaie les commandes
ordinaires avant les détours. Un refus `noPath` de la continuation ordinaire
n’autorisait pas ces détours, contrairement à un conflit corporel. Le correctif
étend cette seule éligibilité. Un candidat ne remplace le freinage certifié
qu’après réentrée, trajectoire d’arrêt complète, support et toutes les paires.
Freinage explicite, interruptions, plafonds, paramètres et ABI restent conservés.
La classification coûte O(1) par acteur ; les essais supplémentaires gardent les
complexités et quotas du catalogue existant. Aucun gain CPU n’est revendiqué.

## Contrats et architecture

Une seule stratégie de production change : `stopping_forecast.cpp`. Les
proposants, rollouts, enveloppes dynamiques, certificats et transports sont
réutilisés. Aucun nouveau mode, package Java ou type public. Le nouveau test
implémente le contrat commun `TrajectoryConstraint`, dans le propriétaire
natif des intentions physiques, avec un oracle conservateur indépendant pour
un coin : union de deux demi-espaces érodés du rayon du corps.

Le test démontre le refus ordinaire puis exige une commande latérale certifiée,
un arrêt exact et chaque corde autorisée/enveloppe respectée. 54 variantes :
trois axes, deux orientations, trois échelles et trois bordures. GCC13 et
Clang22 : la référence s’arrête au premier cas rouge, les54 variantes du candidat passent. Un compteur privé de
callback confirme que le terrain refuse réellement l’ordinaire sur les 54
variantes ; il ne fait pas partie de la production ni du verdict géométrique.
ASan/UBSan instrumentent la stratégie modifiée et la fixture, le reste de la
bibliothèque demeure Release ; Memcheck observe zéro erreur et zéro bloc restant,
5420 allocations/libérations. Revue stricte propriétaire avant/après et fixture :
passante après correction des includes directs du test.

## Périmètres actuels

- Windows : 107 contrats et Java FFM/publication passent ; après les includes,
  le test physique final est recompilé et passe. Aucun Java standalone redondant.
- Windows : 24 capsules historiques, 20 navigations, 24 audits sûrs, aucune arrivée
  historique perdue. Les quatre refus restent sous leur seuil original.
- Windows : 18 scènes Ground, 27 rapports identiques hors temps, 96 arrivées,
  82296 checks natifs de tubes. Les refus de capacité à 16/64 restent conservés.
- Windows : huit catalogues CBS bornés, 192 arrivées sûres sous les caps originales.
- Linux : 107 contrats et Java FFM/publication passent. Bibliothèque et rapporteur
  complets sont identiques au prototype qualifié par SHA-256. Les 24 capsules et
  18 scènes/27 rapports Ground/96 arrivées/82296 tubes, puis huit catalogues bornés
  et 192 arrivées, sont conservés. Les 21 contrats et comparatifs de benchmarks passent, sur clients protégés dont les
  objets, flags et headers sont inchangés et vérifiés ; 20 liens restent identiques,
  seul `avoidance` change. Toutes les mesures et les deux rôles sont réellement
  rejoués, sans reprise de chronométrage ancien. Quatre profils CPU-clock/DWARF
  499Hz, sans perte/inconnu, conservent les faits hors temps et sont inspectés.

Les métriques des capsules changent : aucun pic ne dépasse 55440 octets sous
2Mio, avec +0/+96 octets suivant le cas. Les prévisions refusées augmentent dans
cinq configurations : par exemple 183 issues contre zéro sur hauteur0,8 lente,
dont 180 reprises temporisées et seulement trois refus effectivement calculés.
Une trace générique retrouve ces trois refus à la préparation du freinage initial
(`noPath`), pas dans l’éligibilité ajoutée ; quatre replays instrumentés restent
identiques hors temps. La seconde sonde retrouve `noPath` dans le rollout du
contrôleur de freinage après2–34 pas, sans rejet des checks extérieurs de dynamique,
d’intégration ou de support du forecaster ; l’origine interne du refus de commande
reste à attribuer. Le mode choisi `certified_recovery` autorise déjà la reprise
réactive certifiée ; ni ses retries de60 pas ni ses garanties ne sont modifiés.
Les vingt succès sont conservés, mais aucune équivalence des ressources ou des
trajectoires de ces capsules n’est revendiquée. Attribuer plus finement ces refus
initiaux et l’invalidation des queues retenues avant de traiter le raffinement.
Le desktop Windows est compilé ; aucune session GUI interactive n’est qualifiée.

## Diagnostic des capsules : distinguer progression et sécurité

Les scènes lentes n’activent pas les réservations et n’appellent pas CBS. Les
24 inputs historiques ont été repris byte-identiques. L’inversion d’ordre seule
ne supprime pas les refus ; translation pure et rotation pure ont été testées
séparément. Les routes initiales se conservent sous translation à quelques ULP
près ; une rotation change aussi les affectations et les routes et n’isole donc
pas seulement le tracking. Le même trajet discret d’Agent28 fonctionne seul :
quatre contrôles avec route initiale identique, allégés des autres participants,
ne qualifient pas les scènes collectives originales.

Après ce premier correctif, quatre observations Windows prolongées à 1800 pas
conservent bit à bit le premier diagnostic et le préfixe de l’acteur en échec.
Elles terminent à 1535/1641 pas (hauteur0,8) et 1538/1632 (hauteur1,2) :
32 états terminaux, tous dans les sous-régions courantes et régions utilisateur,
28 événements d’arrivée. Sans permission de remplacement, les affectations initiales restent identiques. Les quatre verdicts restent `failed`, quatre alertes
`stalled` sont conservées, aucune tolérance/horloge/crédit modifié. Ces constats
excluent un interblocage permanent sur cette observation finie ; ils ne satisfont
pas le contrat de progression demandé.

Les sondes ordinaires sur le dernier état certifié testent tous les sous-ensembles
finis de préférences. Elles ne trouvent pas de combinaison qui admette les deux
participants du contact bloquant ; aucun solveur global n’a été ajouté en secret.
La trace de branches reproduit tous les faits hors CPU des quatre replays témoins.

## Prototypes séparés et limites

- Incidence binaire exacte pour éviter une distance de courbe artificiellement
  positive : 192 fits sondés et davantage de courbes, mais perte de 16 arrivées
  sur le profil rapide historique. Exclu, aucun helper mathématique intégré.
- Raffinement vers le premier freinage certifié en mouvement, seul : 20/24.
- Ce raffinement composé avec l’éligibilité `noPath` : 22/24, sans perte
  historique ; les variantes hauteur1,2 passent. **Prototype non intégré**,
  contrat et validation dédiés encore nécessaires.
- Directions arrière : 20/24, ne corrigent pas les deux cas. Composées avec
  le raffinement, elles suppriment ses deux gains hauteur1,2 ; exclues.
- Préférence ordinaire dans le catalogue raffiné : 22/24, sans gain supplémentaire
  sur les cas lents ; variante non retenue pour intégration.

La distinction entre évitement local et arrivée est cohérente avec les
[conditions d’évitement ORCA](https://gamma-web.iacs.umd.edu/ORCA/). Des travaux
proposent une coordination MAPF locale contre les blocages confinés
([Dergachev/Yakovlev,2021](https://arxiv.org/abs/2107.00246)) ; leurs hypothèses
ne prouvent pas notre exécution continue avec jerk et support hôte. Aucun fallback,
quota ou objectif de livraison CBS n’est changé sur cette base.

Les quatre chantiers PLAN-001 restent partiels. Le coin est testé en C++ ; les
consommateurs C/Java existants passent sous Windows, sans prétendre rejouer les
54 coins par chaque transport ni qualifier globalement toutes les physiques.
Prochaine action : attribuer les commandes de freinage refusées dans le contrôleur
et vérifier la réutilisation des queues certifiées, puis qualifier séparément le
raffinement en mouvement. Ne pas modifier seuils, retry, tolérances ou crédits.


## Lecture des profils et recettes

Les pourcentages inclusifs des prévisions d’intentions représentent51,52–59,03% ;
le contrôleur39,39–51,32%, les détours0–6,27%. Ils se chevauchent et ne s’ajoutent
pas. Ce sont des attributions sur quatre entrées, sans comparaison CPU globale.
Les cinq catégories du lot sont : rouge/vert natif et sanitaires/revue, contrats
Windows/Linux et bindings, scènes/corpus historiques, anciens benchmarks, profils.

Les inputs, rapports complets, commandes, identités, premiers refus d’outillage,
prototypes exclus et diagnostics sont dans l’archive de preuves ; extraire sous
`build/capsule-recheck-20261019` pour relire les recettes. Les copies binaires
natives restent des références de validation locales identifiées par SHA-256,
aucun exécutable ou dépendance vendue n’est ajouté au dépôt.

- `run_linux_integration.py` et les deux policies : scopes du runner de développement.
- `check_terrain_contract.py` : rouge/vert GCC/Clang et sanitaires ciblés.
- `replay_platform.py` : producteur complet,24capsules,18Ground et8bornés.
  Sous Windows, lancer l’auditeur de tubes Linux viaWSL ; son premier mauvais
  lancement direct est conservé, puis corrigé sans répéter les scènes.
- `link_benchmarks.py`, `benchmark_gate.py` : identités des clients,21contrats/comparatifs.
- `profile_views.py`, `render_profiles.py`, `verify_unit.py` : faits,flammes et scope.
- `observe_slow_capsules.py`, `refusal_trace.py`, `baseline_detail.py` : diagnostics
  conservant les verdicts ; aucun passage tardif n’est promu en navigation réussie.

Les erreurs initiales d’includes du test, d’includes de la sonde de sous-ensembles,
de lecture d’un binaire Linux depuis Windows et du premier shell de rendu sont
conservées dans leurs sorties distinctes ; les qualifications finales sont isolées.


Benchmark `avoidance` : médianes68,487ms→66,989ms, contrôle67,584ms ;
seuil historique75,335ms ; huit mesures par rôle et huit mesures de contrôle
de la référence sont conservées. Ce résultat est une non-régression dans le garde existant, pas une
preuve de gain global. Les quatre flammes conservent leurs piles complètes et
indiquent les pas exécutés, distincts du plafond1800.

![Prévisions natives avant/après](terrain-detour.png)

Le trait vert est la trajectoire des centres jusqu’au repos ; la zone rouge
est exclue par le rayon du corps. Même échelle et mêmes réglages des deux côtés.
Les pas affichés sont le travail prévisionnel cumulé, pas le nombre de points.

Flammes inspectées : [lent0,8](slower-0.8-identity-candidate.png),
[lent1,2](slower-1.2-identity-candidate.png),
[lent0,8 transformé](slower-0.8-quarter-turn-candidate.png),
[rapide1,2](faster-1.2-identity-candidate.png).

[Qualification du lot](qualification.json), [archive complète](evidence.tar.xz),
[identité et rétention](manifest.json). Aucun point global de `remaining.md`
n’est coché par ce seul lot ; les deux configurations lentes restent ouvertes.

Le rapport courant est ce README ; `WORK_STATE.txt` et `REPORT_DRAFT.md` dans
l’archive sont des notes préparatoires. Les résultats détaillés sont dans les
rapports natifs et `unit-qualification.json`.

Les empreintes `source_sha256` décrivent les octets du producteur ;
`normalized_source_sha256` normalise les fins de ligne LF pour comparaison Git.

Les recettes archivées ciblent l’état producteur : parent `9a2de708` plus les
modifications de ce lot identifiées par empreinte ; leurs gardes de révision
appartiennent à cette qualification datée.
