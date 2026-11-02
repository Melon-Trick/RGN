# Observations physiques puis admission collective

Sous ARCH-001/KIN-001, depuis `ef52f609c`, le consommateur privé Lab raccorde
les observations appliquées à `ServiceUpdate::acknowledgeAll` : tous les membres
sont lus avant la moindre prise de reçu logique. Une source refuse avec son
index/cause physiques, sans modifier les reçus ou sorties ; les lectures déjà
admises restent débitées. Ensuite Native possède intégralement admission,
consommation des claims, publication et réclamation différée. Aucun retry.

Le host sérialise tous les Worlds, tentatives, sources, Service, sorties et
callbacks jusqu’au retour. Les faits observés ne donnent aucune validité future,
autorité d’application ou promesse de parking. Cette admission logique **ne
constitue pas une transaction de physique externe**.

## Propriétaires réutilisés

Le contexte de parcours emprunte maintenant `SessionView` (Service/handle),
plutôt que le propriétaire d’une session individuelle. `OwnedSessionScope` et
`BorrowedSessionScope` satisfont le même contrat statique : construire la session
configurée puis appeler le consommateur synchroniquement, propriétaires vivants.
Les deux chemins partagent enregistrement, configuration et contrôleur de
référence ; aucune copie d’algorithme. Les anciens consommateurs gardent leur
Service individuel ; la cohorte utilise un Service commun.

Les scopes de Worlds sont tous ouverts avant l’exécution. Chaque tentative
terminale reste vivante jusqu’à l’admission de la cohorte ; elles sont ensuite
toutes détruites avant le retour. Les retours ont de **nouvelles autorisations
explicites**, depuis les poses réellement observées, sans renouveler le grant
initial ou remettre à zéro les crédits.

| Contrat | Propriétaire |
| --- | --- |
| Intent | Requêtes Service, retour explicitement autorisé par le host |
| Candidate | Préparateurs de parcours et séquence terminale existants |
| Certificate | Reçu natif et observation appliquée/version de WorldAttempt |
| Admission | Lectures physiques complètes, puis batch natif existant |
| ExecutionAuthority | Tentative World originale, une application par pas/corps |

Le helper garde O(N) faits/vues dans des tableaux de taille choisie à la
composition, puis réutilise O(N log N) admission/O(N) metadata du budget Service.
Pas d’allocation propre, nouveau backend ou quota de travail. Refcounts/leases,
queries, diagnostics et réclamation gardent leurs contrats/coûts. Les trois
ledgers de parcours restent distincts et cumulatifs ; aucun plafond de travail
global supplémentaire n’est inventé. Aucun gain CPU/RSS annoncé.

## Parcours complets et refus

**30 cohortes/cinq catégories par OS**, trois échelles et deux orientations/sens
d’entrée. Trois agents partagent le même Service. Chacun exécute les préparateurs
et vrais updates Jolt du parcours historique : **180 jambes physiques et17 625
pas de parcours par OS**, hors initialisation des sources. Les budgets, horizons,
dynamique et grants finis sont conservés.

| Catégorie | Cohortes/OS | Clôtures aller | Clôtures retour |
| --- | ---: | ---: | ---: |
| Sources et reçus intacts | 6 | 18 | 18 |
| Dernière génération physique modifiée | 6 | 0 | 18 |
| Dernière lecture sans crédit disponible | 6 | 0 | 18 |
| Dernière requête native remplacée | 6 | 0 | 18 |
| Dernier claim dupliquant le premier | 6 | 0 | 18 |

Soit108 clôtures et24 cohortes non publiées à l’aller. Les12 refus physiques
gardent tous les claims ; les six refus de requête périmée consomment le groupe,
les six doublons refusent avant claim. Toutes les sorties restent intactes sur
refus. Chaque retour est préparé après destruction des anciennes tentatives,
et finit sous une nouvelle admission collective, dans le grant/délai originaux.

Le champ de témoin `reads` compte les **crédits de lecture consommés** :174 par
OS.180 tentatives de lecture sont atteintes ; les six refus de quota ne débitent
aucun crédit, les six sources périmées conservent leur débit. Aucune lecture
ne réapplique un corps ou n’avance l’horloge de parcours. États physiques,
intentions, sorties, consommation des claims et libération des budgets sont
assertés ; les commandes de corps ne sont pas réémises lors de la clôture.

Six seuls CTests passent sur chaque OS : l’ancien `lab-physics-branch`, puis
`lab-physical-cohort-0` à `-4`, chacun sous son timeout120s. **12 364 anciennes
lignes natives restent exactes** par OS hors fins de ligne. Les sources finales
sont réellement reconstruites et correspondent aux12 revues Clang22 strictes/
cognitives et six contrôles de format. L’include direct manquant de la première
revue est réparé, sans suppression ni hausse de seuil. La reconfiguration Linux
initiale493s réutilise le même arbre ; le build final87s confirme l’incrémental.
Ces durées ne constituent pas une comparaison de performance.

## Limites et suite

Les trois corps vivent dans **trois Worlds indépendants**, avec leurs horloges
et tables de réservation propres. Les sources d’origine restent closes et
stables pendant la lecture/admission. Cela qualifie la composition source/cycle
de vie sous un Service, **pas les contacts mutuels, une simulation couplée ou
une coordination de réservations dans un World partagé**. La physique suit
le périmètre translation-only du lecteur existant ; aucune capacité corporelle
supplémentaire n’est déduite.

Les nouvelles entrées CLI sont des fixtures, enregistrées dans CTest, pas des
modes SDK. Aucun API/ABI C++/C/Java public, réglage/default ou algorithme modifié.
Le helper individuel reste utilisé par ses consommateurs historiques ; aucun
chemin remplacé concurrent n’est conservé. Enregistrement et construction de
référence ont un seul noyau partagé, sans second Engine de production.

Suite : qualifier un propriétaire de pas/contact partagé, les perturbations
sur corps actifs, actions et parités physiques publiques. ARCH-001/KIN-001 et
PLAN-001 restent partiels ;128/222 et11 tickets inchangés.

## Preuves

![Clôtures observées](cohorts.png)

Légende : membres logiquement clôturés par phase, après leurs vrais pas physiques.
Le renderer existant de `tools/visualization` consomme les résultats natifs.
Commandes, sources, configurations, premier refus de revue et journaux complets
sont dans `evidence.tar.xz`, indexés/dédupliqués par `archive.json`. Scratch16Mio,
vérifié avant retrait ; aucun SDK/worktree/binaire de référence additionnel.
Le constat final de `/tmp` ne prouve pas sa rétention historique complète.

```text
python -B test/benchmarks/reports/physical-cohort-completion-20261102/verify.py
```

Les commandes de rejeu et la sélection explicite des six seuls CTests sont
retenues dans `cohort.py`, `policy-red.json` et `final-*/command.json` de l’archive.
Réutiliser les arbres configurés via `tools/test/development.py`. Aucun test
Java, Studio, benchmark, CBS ou autre backend sans rapport n’est lancé.
