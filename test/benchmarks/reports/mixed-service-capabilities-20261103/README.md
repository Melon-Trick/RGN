# Refus des cohortes mixtes

Qualification du 3 novembre 2026, parent `47f477297`. ARCH-001/KIN-001 restent
ouverts. Production, API/ABI, défauts et budgets inchangés ; aucune nouvelle
stratégie ou allowlist de consommateurs.

## Contrat exercé

Un membre incompatible doit refuser le groupe entier avant d'appeler le
préparateur physique. `MixedServiceCapabilityFixture` utilise trois vrais corps
dans un même contexte Jolt, trois agents Service enregistrés, un vrai provider
Volume et des routes complètes. Elle appelle `ServiceUpdate::updateAll` avec
`JoltServiceCohortAttempt<3,3>` ; aucun flag d'Agent privé n'est fabriqué.

Trente cohortes/90 membres par OS, cinq catégories et six variantes :

| Membre incompatible | Précondition obtenue par l'API réelle | Refus |
| --- | --- | --- |
| Observation seule | Politique de registration `noLocomotion` | unsupportedContext |
| Déviation | Politique `replanOnDeviation` | unsupportedContext |
| Action | Transition vers un second provider et action externe réellement active | unsupportedContext |
| Formation | Formation rigide de deux membres réellement admise sous réservation | unsupportedContext |
| Réglage invalide | Driver à nombre de pas nul sur un membre | invalidInput / invalidRequest |

Le résultat supérieur reste `memberRefused`, avec l'index de la requête
originale. Six permutations de requêtes, inscription directe/inverse, trois
échelles, rotations et variantes de corps/contacts sont exercées. Pour les
catégories à un membre incompatible, celui-ci occupe successivement les trois
positions et les trois corps physiques. Pour la formation, le premier des deux
membres formés dans l'ordre des requêtes est refusé. La paire est choisie par
sa séparation observée, sans identité de scène dans la production.

Tous les voisins gardent statut/requête/progrès, sortie sentinelle et absence de
reçu. Les six actions gardent leur ID et état actif ; les six formations de deux
membres gardent leur curseur. **Zéro préparation, prédiction, publication, crédit
physique et Update du batch**. La préparation logique des routes/actions/formations
possède ses autres coûts ; ces zéros ne représentent pas tout le travail hôte.
Le contexte seul peut avancer la physique ; aucun transfert implicite d'autorité
depuis l'action ou la formation vers le producteur de cohorte n'est permis.

## Limite initiale de formation conservée sous KIN-001

Le premier montage plaçait le guide exactement sur le centre observé. Après
reconstruction des slots, la correction initiale mesurée vaut2,98023224e-8.
La formation refuse `noPath/dynamics`, avant d'installer son owner ; le test
ne pouvait donc pas prétendre vérifier un membre déjà formé.

Le changement de timestep et la variation isolée du jerk n'ont pas supprimé
ce refus. Une sonde du **noyau natif commun** `Work::progress`, sans copie de
l'algorithme, donne `success`, un pas et déplacement terminal nul pour cette
petite longueur ;2 unités et leurs voisins binary32 avancent correctement.
`Work::leg` refuse un progrès terminal nul. Ce constat est une limite de la
préparation initiale sous la résolution du suivi, pas une preuve d'infaisabilité
physique ni une correction livrée. Il reste à qualifier/traiter sous KIN-001.

Le test d'autorité choisit désormais un **assemblage explicitement non nul** dans
son intention de guide, puis le déplacement de la formation. Aucun seuil,
oracle, profil ou budget de production n'est relâché ; le jerk et le timestep
expérimentaux sont revenus à leurs valeurs de montage initiales. Le constructeur
exige une vraie admission à deux tracks avant de tester le refus de cohorte.
Aucun retry/fallback n'est ajouté à la navigation. Sources et refus initiaux
Windows/Linux, variations et sondes Windows sont conservés ; leur instrumentation
est retirée du code actif. Un seul contrat historique `engine-moving-formation`
Windows passe aussi dans sa recette diagnostique ciblée ; aucune qualification
globale des formations n'est déduite de ce contrôle.

## Validation ciblée et provenance

Référence précédente authentifiée, phases `final-windows`/`final-linux` du
[lot des portes individuelles](../service-cohort-capabilities-20261102/README.md).
Ses inputs correspondent aux blobs du parent ; commandes/logs/sources importés
sont conservés octet pour octet. Aucun rebuild de référence ou SDK copié.

Cinq seuls CTests `rgn.lab-shared-scene-{0..4}` finaux par OS, via
`tools/test/development.py --scope lab-shared-scene` et les deux chemins du plan.
Arbres/outils configurés et racine de sorties Linux réutilisés. **10 980 anciennes
lignes par OS restent exactement identiques**, après retrait des seules trente
nouvelles lignes. Les parcours positifs historiques restent ainsi exercés :
le refus des groupes mixtes n'est pas un refus général des cohortes.

Windows final n'a pas de nouveau travail : les deux hashes correspondent
exactement à la phase `assembly-windows` qui a réellement recompilé et lié le
consommateur. Linux final recompile son consommateur. Le vérificateur contrôle
ces deux provenances, le format et les quatre revues strictes/cognitives finales.
La première revue demandait l'initialisation de `badBody_` dans l'initializer ;
diagnostic conservé puis corrigé, sans suppression.

Les contextes de fixtures Ground, fit et mixte ont des scopes successifs ; leurs
ressources sont libérées avant la scène suivante. Aucun gain CPU/RSS annoncé.
Les sondes temporaires ne restent pas dans la bibliothèque ou les tests actifs.
Pas de campagne Java/Studio, benchmark, profil ou suite native générale.

![Résultats du batch mixte](capture.png)

Chaque ligne vaut pour six groupes sur chaque OS. Les coûts logiques de mise
en place ne sont pas inclus dans la colonne des crédits physiques du batch.

## Preuves et suite

`evidence.tar.xz` conserve les références, commandes/logs compactés, sources de
chaque phase, refus et sondes, revues, métriques et scripts. `archive.json`
authentifie/déduplique chaque fichier logique ; `storage.json` décrit le retrait
vérifié du seul scratch possédé (budget16 MiB). Builds et références conservés.
Le vérificateur relit l'archive précédente déjà versionnée.

```powershell
python -X utf8 test/benchmarks/reports/mixed-service-capabilities-20261103/verify.py
```

Qualifier ensuite le contrat partagé de progression initiale et les frontières
publiques C++/C/Java/Studio. Les ports Service restent privés ; ni exécution
physique des actions/formations ni composition universelle n'est revendiquée.
