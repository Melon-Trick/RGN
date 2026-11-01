# Configurer une fixture Ground avant ses propriétaires

1er novembre 2026, ARCH-001/KIN-001 ; base fonctionnelle `62bd52f29`,
diagnostic séparé intégré en `c645be4bf`. **Lot privé de test uniquement.**

La fixture commune accepte maintenant un setup typé synchrone, avant Terrain,
Engine et World. Une seule valeur Scenario fournit forme et propriétés aux
deux propriétaires ; le consommateur ne peut plus devoir changer un corps déjà
créé pour tester une autre configuration initiale. Le wrapper historique
sélectionne un setup identité et conserve ses entrées,ordre et résultat.
Pas de nouvelle API/ABI,forme publique,réglage ou stratégie de navigation.

`GroundFixtureSetup` exige une invocation const renvoyant void. La composition
emprunte le setup pendant l’appel ; il ne conserve pas de vue ni ne modifie
une navigation externe. Les entrées configurées sont validées avant création
du terrain ; les exceptions originales de setup/consommateur remontent sans
retry. Le résultat du consommateur doit posséder ses valeurs, sans emprunter
les propriétaires détruits au retour. Coûts du setup et des propriétaires
inchangés ; aucun gain CPU ou mémoire revendiqué.

## Contrats et validation ciblée

| Catégorie, par OS | Cas |
| --- | ---: |
| Identité : inputs historiques | 3 |
| Adaptateur de forme : sphère | 3 |
| Adaptateur de propriétés : masse/amortissement/gravité | 3 |
| Entrées invalides, consommateur non appelé | 3 |
| Exceptions originales setup / consommateur, sans répétition | 3 +3 |

Trois échelles0,5/1/2 ; deux producteurs concrets et l’identité sous le même
contrat. Les propriétés actuelles capturées par World,la forme Native,
la position initiale et l’offset centre/ancre correspondent aux mêmes entrées.
Ce contrôle de construction ne prétend pas qualifier les parcours des corps.
Le mauvais type de retour est refusé par le concept à la compilation.

- Seulement `lab-physics-branch` et `lab-terminal-profile` via
  `tools/test/development.py` : trois CTests Windows et trois Linux passent.
  Aucun Java,Studio,Python,Recast ou benchmark sans rapport lancé.
- Les48 parcours historiques aux IDs0/7/8 sont rejoués par OS via la même CLI,
  avec leurs8+64 pas et mêmes crédits. **96/96** : métriques,prédictions et
  CSV exactement égaux au rapport `ground-terminal-profile-20261101`.
  Ces IDs sont des polylines, pas une qualification des courbes cubiques.
- Les stdout des trois CTests sont exactement égaux à leur référence par OS,
  après retrait du seul nouveau bloc de contrat :12 lignes de configuration
  et son compteur18 cas/cinq catégories. Aucun ancien résultat normalisé autrement.
- Revue stricte/cognitive des deux en-têtes : quatre passes ; point d’entrée
  original/candidat : quatre passes. Trois fichiers formatés ; point d’entrée
  modifié seulement par un include et un appel. Source et binaire exécuté
  identifiés ; recompilation des entrées restaurées conservée, aucun objet
  de prototype pris comme preuve. Les deux builds configurés sont réutilisés.

Revue d’architecture : responsabilité de construction chez la fixture,setup
injecté par sa composition et dépendant du contrat de valeurs Scenario.
Substitution testée sans changer les autorités ; aucune logique Native/Jolt
recopiée,aucun état retenu ou canal d’événement concurrent. Le helper historique
reste le consommateur de l’identité, sans seconde construction ni arbre de
fixture concurrent. Les algorithmes et le protocole de reçu restent inchangés.

La [matrice corporelle étendue](../ground-body-matrix-20261101/README.md)
conserve ses deux refus et son patch non intégré. Cette extraction ne les
corrige pas :14/15 Windows,13/15 Linux. Suite : contrat de continuation
physique,déclenchement et freinage anticipé sur les captures originales, puis
rejeu historique. Dense,actions et mutations restent ouverts. Compteur128/222,
11 tickets actifs ; aucune case ni ticket clos par ce lot.

Pour reprendre le patch d’investigation sur la fixture désormais intégrée,
exclure uniquement son ancien hunk de fixture :
`git apply --exclude=test/lab/tests/support/ground_world_fixture.h
test/benchmarks/reports/ground-body-matrix-20261101/body-qualification.patch`
(une seule commande). Son application à blanc a été vérifiée ; les assertions
de réussite des deux cas encore en échec restent intactes.

`comparison.json` garde les comparaisons et hashes d’images exécutées ;
`evidence.tar.xz` et `archive.json` conservent sources,commandes,stdout,CSV,
revues et scripts reproductibles. Les doubles CSV identiques sont remplacés
par des références aux membres de l’archive historique vérifiée. Le scratch
est borné à16MiB par OS et retiré seulement après vérification ; voir
`storage.json`. Aucune copie SDK/binaire/worktree ni writer runtime ajouté.
