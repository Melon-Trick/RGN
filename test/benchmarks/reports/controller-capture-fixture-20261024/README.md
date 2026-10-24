# Contrats-tests de capture du contrôleur — 24 octobre 2026

Sur `e7e2df54`, la fixture produit 17 diagnostics stricts : douze usages sans
déclaration directement incluse, trois extractions d'`optional` signalées comme
non initialisées et deux inspections de source déplacée. Les dépendances
propriétaires sont déclarées ; les trois extractions utilisent `value()`, dont
l'exception est reçue par le gestionnaire d'échec déjà présent dans le test.
Une valeur absente ne devient ni une taille arbitraire ni un succès.

Les deux assertions de source vide restent inchangées. `ControllerCapture`
transfère ses réservations puis vide explicitement le snapshot source ; son
opérateur booléen inspecte cet engagement, sans accéder au payload déplacé.
Deux `NOLINTNEXTLINE(bugprone-use-after-move)` locaux motivent cette vérification
de postcondition. Aucun filtre global ou changement de règle. La revue Clang 22
passe avec cette distinction explicite ; ces annotations ne prétendent pas
valider une lecture générale d'objets déplacés.

Cinq catégories de qualification :

- Reproduction des 17 diagnostics, puis zéro sur la source finale avec les
  mêmes recettes et configuration stricte ; revues intermédiaires conservées.
- Trois sondes privées injectent séparément un `optional` vide : chacune est
  reçue comme un échec défini, code 1 et message d'exception, sans valeur publiée.
- Deux copies privées défectueuses de l'implémentation oublient de vider la source
  à l'affectation ou à la construction : les assertions conservées les rejettent.
  Le témoin non modifié passe. Aucune de ces mutations n'entre en production.
- Quatre contrats existants avant/final par OS, soit 16 exécutions sélectionnées :
  capture, remplacement de prévision, préparation et propriétaire de cohorte.
  Huit exécutions intermédiaires sont aussi conservées. Les deux archives natives
  et les deux bibliothèques C sont identiques avant/final. La mise en forme finale
  trie les imports et raccourcit les commentaires ; les deux objets de test
  restent identiques à ceux de la source utilisée par les sondes et Memcheck.
- Memcheck : 191 allocations/libérations, 97 904 octets alloués cumulativement,
  zéro erreur et zéro octet retenu à la sortie. Ce total n'est pas un pic mémoire.

Seul le contrat-test C++ change. Les propriétaires existants de capture, de
préparation et de publication gardent leurs cinq contrats de composition ;
aucune nouvelle abstraction, autorité ou implémentation de mouvement.
Pas de modification de production, d'ABI 1.139, de configuration ou de baseline
164. Aucun gain CPU ni nouveau parcours Java/Recast/Studio revendiqué ; les
codes natif et C inchangés conservent la
[qualification précédente des ports](../ffi-include-dependencies-20261024/README.md).

LINT-002 reste ouvert ; le relevé global sur `8fea4def` reste daté. Prochaine
action : revoir la conversion de l'`optional` dans le transport piloté puis
les diagnostics de copies C sous leurs préconditions de bornes et d'ABI.
120 cases cochées/102 ouvertes, 11 tickets actifs ; les neuf grands refus Ground
et les obligations ARCH-001/PLAN-001 restent ouverts.

[Qualification](qualification.json) · [Preuves, sources et commandes](evidence.zip) ·
[Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/controller-capture-fixture-20261024/verify.py --check-source
```
