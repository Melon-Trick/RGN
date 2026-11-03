# Initialiseur ABI du reçu piloté : classification numérique

3 novembre 2026, ARCH-001/PUB-001. Le garde numérique signalait l'initialiseur
`RGN_DRIVEN_STEP_RECEIPT_INIT`, ajouté avec le reçu ABI1.141 mais absent de sa
référence revue. Cette qualification ajoute uniquement cette déclaration complète
à la référence :164→165 entrées. Aucun réglage comportemental manuscrit admis.

Les valeurs décrivent `sizeof(RgnDrivenStepReceipt)`, la version de structure,
les faits absents (`present`, `origin`, `has_constraint`, `reserved`) et l'identité
de contrainte vide. Les zéros sont des invariants d'initialisation ABI, autorisés
par AGENTS.md ; ils ne sont ni vitesse, tolérance, horizon, poids ou budget.
Le header C/C++, les valeurs, l'ABI et le schéma ne changent pas.

Le garde continue de comparer les déclarations intégrales, sans nouvelle exception
de scanner ni réduction de couverture. L'ensemble avant est conservé, une seule
entrée ajoutée, aucune retirée. Le rouge d'origine est retenu ; il contient aussi
un refus de norme dans un autre CTest, qui n'est pas clos par cette classification.

Sur Windows et Linux : le garde courant passe avec165 entrées et les16 tests du
seul `test_numeric_default_audit.py` passent via `development.py --scope tools
--python-test test_numeric_default_audit.py --path config/numeric-defaults-baseline.json`.
Aucun build, Java, Studio ou benchmark lancé pour ce lot. Le garde conserve la
détection des changements de nombres, types, suffixes et opérateurs ainsi que
l'invariance à la mise en forme/commentaires.

`python verify.py --current` vérifie l'archive et la seule addition structurelle.
Les preuves de ce lot sont compactes ; le scratch partagé du diagnostic reste
possédé par son lot jusqu'à son archivage final. Aucun ticket global ou case
composite de remaining n'est clos ;128/222 conservé.
