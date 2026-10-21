# Freinage collectif initial : composition et limites de reprise

Référence `fb320ca449d29bc72d3dd5b59696d101ffbf94be`. Campagne du 21 octobre UTC,
suivi mis à jour le 22 octobre 2026 (Europe/Paris). PLAN-001 / ARCH-001 partiels.

## Résultat réel

Sur le `counterflow64` original, les captures aux images 128 et 256 permettent
de **prévoir, réserver et exécuter un arrêt des 64 acteurs**, dans chacun des trois
ordres historiques. Le groupe atteint le repos en 33 pas natifs, soit 0,55 s.
Les terminaux complets correspondent bit à bit aux prévisions ; les observations
du Runner source restent bit à bit inchangées. La marge demandée de 0,05 m est
conservée. À l'image 272, la publication est refusée dans les trois ordres :
la transition doit être demandée avant cette perte de séparation.

Ce sont des exécutions cinématiques natives sur les vrais états/plans/oracles
capturés dans Studio. Elles ne modifient pas le Runner et ne simulent pas sa
physique hôte pendant l'arrêt. Aucun déclencheur automatique ni nouvelle API
de production n'est intégré par ce lot ; aucune arrivée finale n'est qualifiée.
Les neuf grands refus Ground restent ouverts.

## Pipeline partagé

La régression permanente compose des ports existants :

1. `prepareMovementController(..., brake())` conserve le contrôleur initial et
   sa prévision, sans changer le contrôleur vivant.
2. Une table privée vide reçoit toutes les occupations par `reserveAll`, avec
   les attentes finales communes. Un conflit préserve le groupe déjà accepté.
3. `ReservedMovementContinuation::capture` copie les contrôleurs avant toute
   application ; ses pas autorisés conduisent au repos sans effacer l'élan.

Le Runner actuel ne déclenche sa récupération que pour les acteurs déjà liés
à une réservation. Les ports natifs suffisent donc à construire la première
transition ; l'intégration hôte doit encore capturer/revalider tous ses inputs,
publier atomiquement table/bindings/exécuteur et gérer la phase suivante.

## Cinq catégories retenues

1. **Contrat natif permanent.** Douze variantes combinent trois échelles, deux
   sens et deux lissages. Deux acteurs commencent avec vitesse ET accélération
   non nulles, un troisième reste fixe. Prévision, table initialement vide,
   exécution réelle jusqu'au terminal et refus d'une publication conflictuelle
   sont vérifiés. Les contrôleurs sources conservent leur état de freinage.
2. **Consommateurs Windows/Linux.** Quatre CTests par OS passent : continuation,
   exécution réservée, récupération et frontières de contrôle. Les anciens
   contrats de ces exécutables sont conservés. Aucun changement de SDK natif,
   C ABI ou Java : les deux archives SDK complètes sont identiques au parent ;
   les qualifications FFM et 21 benchmarks du [lot précédent](../cohort-named-inputs-20261021/README.md)
   concernent le même code natif. Ils ne sont pas réexécutés pour un test ajouté.
3. **Corpus de capture réel.** Douze observations : trois ordres × images
   0/128/256/272. Neuf publications acceptées (dont trois groupes déjà au repos),
   six arrêts de groupes en mouvement, trois refus tardifs. Les inputs sont
   inchangés et épinglés ; aucune exception par nom de scène dans la production.
4. **Causes séparées.** Un adaptateur d'observation délègue au même contrat
   `SerialCohortPreparation`, au même producteur et au même noyau d'ordres.
   Ce rejeu de diagnostic indépendant ne publie ni mouvement ni seconde tentative
   dans le pipeline. Ses compteurs reproduisent ceux du port public. Aux captures
   256 initiale/inversée, la prévision épuise 14 272 pas après les 2 112 pas du
   freinage. Dans les sept autres préparations, un membre renvoie `noPath`, puis
   l'unique ordre autorisé est épuisé ; le dernier membre ne consomme aucun pas
   physique supplémentaire. `budgetExceeded` ne désigne donc pas toujours le
   compteur de prévision. Aucune tentative de reclaim n'est observée ; les checkpoints
   de ledger ne sont pas des pics/RSS, et les miroirs hôte/table restent distincts.
5. **Revue, mémoire et vue.** Six étapes Clang/tidy/cognition par paire passent ;
   nouvelles fonctions cognitives 19/6. Le premier contrôle a signalé l'include
   direct `<algorithm>` manquant : corrigé, puis compilation/contrats/revue rejoués.
   Memcheck : zéro erreur/fuite, 4 489 allocations toutes libérées. Périmètre natif,
   sans qualification mémoire globale Studio/Jolt. Le renderer commun reçoit des
   libellés de repos/ordres et peut masquer les légendes par agent ; son rendu
   historique par défaut est identique octet par octet sur le CSV conservé.

## Plafonds et modèle

L'essai choisit explicitement un **plafond total privé de 16 384 pas**, partagé
entre freinage et préparation suivante. Ce choix expérimental est distinct de
`reservationRecovery.maximumSteps`, horizon **par acteur** de la récupération
existante ; il ne devient ni défaut, ni grant implicite du Studio. Aucun plafond
n'est augmenté pour obtenir un passage. Le grant d'ordres reste 1, les contrôles
géométriques/certificats 100 000 et le ledger de préparation 2 Mio.

À la capture initiale 256, le seul trajet rectiligne à vitesse maximale donne
une estimation optimiste d'environ 30 552 pas cumulés, avant accélération,
obstacles et essais. C'est une estimation de travail, pas une borne flottante
formelle ou une preuve d'impossibilité MAPF. Le domaine sériel reste incomplet :
les acteurs non préparés occupent leur départ, les précédents leur terminal.
Un refus dans ce modèle n'est pas une preuve d'impossibilité d'un mouvement joint.

## Vue des sorties natives

![Arrêt natif des trois groupes](braking-pipeline.png)

Rond : premier échantillon ; étoile : repos ; ligne : trajectoire exécutée ;
pointillés : vitesse maximale. Temps relatif à la capture 256, échelles XY et
temps communs. Les vitesses intermédiaires affichées dérivent des déplacements
natifs par intervalle ; la vitesse initiale vient de l'état capturé. Les couleurs
distinguent les traces, sans identité physique commune entre ordres. Image inspectée.

## Reproduire et suite

```sh
python test/benchmarks/reports/braking-cohort-pipeline-20261021/verify.py --current
python tools/test/development.py --scope movement-continuation --build build/Windows/editor
```

La seconde commande est le parcours développeur plus large, avec Java. La recette
retenue utilise un scope natif ciblé de quatre contrats. Les sources, scènes,
recettes, états, journaux et empreintes sont dans `evidence.zip` ; les chemins des
commandes décrivent la machine mesurée. Le binaire de sonde se reconstruit avec
les bibliothèques complètes du commit de référence, jamais par remplacement d'objet.

Prochaine intégration : propriétaire transactionnel du freinage initial d'un
groupe non réservé, avec invocation explicite, contrôle/ledger persistants et
publication atomique. Puis traiter séparément reprise et modèle de coordination,
sans retry implicite, marge réduite, hausse de quotas ou promesse de progression générale.

Les garanties d'évitement local d'[ORCA](https://gamma-web.iacs.umd.edu/ORCA/)
et le traitement explicite de l'accélération dans [AVO](https://gamma-web.iacs.umd.edu/AVO/AVO.pdf)
ne prouvent pas notre progression globale avec jerk/support. [RHCR](https://ojs.aaai.org/index.php/AAAI/article/view/17344)
décompose le MAPF en fenêtres temporelles ; c'est une piste pour borner la reprise,
pas un algorithme intégré ni une garantie transférée à nos corps continus.
