# Trois régressions Studio permanentes

PLAN-001 / ARCH-001,7 octobre2026, référence `a6128165`. Le correctif borné livré
est conservé ;ce lot ajoute les trois gardes d'arrivées de ses anciens refus.

## Quatre catégories

1. **Entrées identiques.** Le générateur réutilise formation_routing.scenario
   et crowd_transform.quarter_turn ;24 acteurs, retour standard/ordre inversé/
   repère complet tourné-translaté. Les trois JSON générés ont été comparés aux
   scènes originales retenues et sont égaux. Facteur1,25, route catalog activé,
   1000000 contrôles/4096 nœuds/64MiB ;aucune exception de production ajoutée.
2. **Rouge/vert.** Le nouveau test standard exécuté sur le binaire précédant
   le fix refuse au million sans route publiée ;le même test passe sur le
   binaire livré. Les trois variantes fraîches arrivent et sont certifiées par
   l'oracle de corps balayés existant ;configurations consommées et caps vérifiés.
   Les deux autres anciens refus viennent de la référence physique conservée
   dans le rapport du fix, sans prétendre à un nouveau replay rouge de ces deux.
3. **Intégration.** Trois CTest avec timeout120 du helper, RUN_SERIAL, labels
   editor/navigation/coordination/regression ;scope cbs-arrivals documenté.
   tools/test/development.py l'exécute :trois tests passent avec leurs sorties
   natives, catalogues et JUnit retenus. Le worker Python ne copie aucun CBS.
4. **Identité.** Bibliothèque/headless byte identiques avant/après la seule
   inscription des tests. Les cinq catégories du fix restent des preuves
   datées transférées par identité, pas une nouvelle qualification globale.
   Aucun replay large/timing inchangé répété ;exact et autres tickets ouverts.

![Trois retours gardés](regressions.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Travail natif, même échelle,
facteur et caps ;aucun gain CPU revendiqué. Figure inspectée.

## Reproduction

`python tools/test/development.py --scope cbs-arrivals --build <build> --jobs 2`

`cbs_conflict_arrivals.py <editor-report> <output> standard|order|transform`

Sources, commandes, ancien refus, replays/JUnit/scènes et identité dans
evidence.zip ;manifest CRC/SHA vérifié Windows/Linux/objets Git committés.
Le live Linux/tmp est copié avant arrêt WSL. Portée finie :ces trois retours,
aucune garantie de progrès universel ou d'optimum exact des24 agents.
