# Bornes de coût CBS — 2 octobre 2026

PLAN-001, référence `2e63a786`, Release Windows ARM64.

Les estimations de paires ne calculent plus les combinaisons dont le coût minimal
sans attente dépasse une borne déjà obtenue. Une exploration temporelle s'arrête
également dès que ses départs restants ne peuvent plus améliorer cette borne.
Les résultats partiels sont explicitement distincts des résultats exacts dans le
cache : ils servent uniquement à éliminer une demande plus restrictive. Le calcul
et la gestion du cache sont séparés ; objectif, partitions, certificats et quotas
restent inchangés. Aucun nouveau mode public ni changement C++/C/Java.

## Résultats

- Le contre-test de catalogue passe de **37 à 7** appels géométriques, avec la même
  borne. Les demandes partielles ne polluent pas les résultats exacts ; une fenêtre
  de départ épuisée conserve son refus, sans faux coût infini.
- **14/14** contrats CBS : oracles exhaustifs d'optimalité, partitions, catalogues
  jusqu'à 128 et dix corpus physiques Recast, dont Undulating à 16 acteurs.
- **34/34** contrats coordination et Java FFM/Spotless/Javadoc passent.
- **21/21** contrats des benchmarks historiques passent, sans baseline modifiée.
- Trois suites Studio passent, dont douze replays : **76/76 arrivées** avec audits
  physiques. Le profil court `cbs-bounds` passe ses cinq tests en environ 7 secondes
  compilation incluse ; il ne remplace pas la campagne étendue.
- Clang-tidy propre dans les unités analysées ; six gardes du runner Python passent.
  Aucun nouveau groupe substantiel ou fichier en erreur de parse dans l'audit AST.
  Les 213 limitations de parse préexistantes restent visibles.

Croisement Volume de deux acteurs, quatre routes par acteur, huit alternances
contrôlées : **50 162 → 28 593 expansions** (−43,0 %). Affectations de routes et
positions exécutées strictement identiques. Préparation médiane **1 059,37 →
1 050,55 ms**, contrôle de référence 1 054,19 ms : non-régression validée, sans
revendiquer un gain temporel significatif. La construction des variantes domine
encore cette mesure. L'entrée de protocole initiale classait `expansions` comme
valeur fonctionnelle ; elle est conservée. Le protocole final la contrôle comme
ressource non croissante ; les seuils temporels 10 % / 5 ms restent inchangés.

## Essais rejetés et limites

Une borne uniquement unaire avant fixation des routes fait échouer Undulating-16
à 16 millions d'expansions : **prototype rejeté**, source et échec conservés.
Les traces diagnostiques temporaires ne font pas partie du code livré.

Les deux nouvelles scènes de 12/24 acteurs Volume, catalogue à quatre routes,
atteignent encore leur plafond original de **1 000 000 expansions**. Elles passent
maintenant respectivement de zéro à **26/4 admissions**, mais n'ont pas de solution
publiée. Ce ne sont pas des réussites. Le cas à routes fixes de 12 acteurs arrive ;
les neuf échecs de foule Ground restent également ouverts. Aucun des quatre lots
PLAN-001 n'est clos par cette optimisation.

`validation.zip` conserve sources de sondes, rapports, tests négatifs, contrôles de
référence et prototypes. `manifest.json` donne les SHA-256, `summary.json` les résultats.

```powershell
python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev
python tools/test/development.py --scope cbs-scale --build build/Windows/native-dev
python tools/test/development.py --scope coordination --build build/Windows/native-dev
python tools/test/development.py --scope formation-routing --build build/Windows/native-dev
```
