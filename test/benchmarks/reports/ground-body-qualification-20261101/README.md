# Matrice corporelle Ground permanente et sélection ciblée

1er novembre 2026, ARCH-001/KIN-001 ; parent `956a4c37b`.

Le consommateur privé `rgn.lab-ground-body-contracts` et son scope
`lab-ground-body` sont intégrés après correction de la continuation d'arrêt.
Les quinze cas terminent sur chaque OS. Ce commit ajoute les régressions et
leur sélection, sans nouvelle modification de comportement ou réglage moteur.

Cinq CTests, trois variantes chacun : sphère, capsule fine, capsule large,
masse/amortissement et gravité oblique constante. La configuration est appliquée
avant création du Terrain, de l'Engine et du World. Les trois entrées utilisent
les modes typés linear, cubicHermite et gradientDescentNaturalSpline, aux
échelles0,5/1/2 ; ce n'est pas un produit cartésien de toutes les combinaisons.
Les observations d'actionnement sont comparées aux paramètres réellement
choisis. Chaque jambe garde2048 pas et l'épisode81 920 000 opérations cumulées,
sans reset entre jambes ou après refus. Deux arrivées au repos sont requises.

La portée ne sélectionne que cette cible et ces cinq tests ; Java/Python sont
désactivés par défaut. Les17 tests exacts de `test_development_scopes.py` passent
sur les deux OS, dont la sélection des cinq catégories et les gardes de
composition des scopes. La première exécution Windows échoue sur deux accès au
temporaire du sandbox ; le négatif reste retenu. Relance avec temporaire propre
au lot, assertions inchangées, sans élargir les permissions ou lancer les autres
tests Python. Les deux revues C++ stricte/cognitive et le format passent.

Les cinq CTests physiques par OS sont rejoués sur le code intégré. Le
[correctif précédent](../ground-tracking-stop-20261101/README.md) conserve ses
96 autres parcours et son test d'arrêt réellement exécuté après refus de quota ;
ils ne sont pas relancés pour ce seul câblage. Aucun autre backend,Native/CBS,
Java,Studio ou benchmark général n'est sélectionné. Les cas restent fixes et
sérialisés ; perturbations,dense,actions et ports publics demeurent ouverts.
ARCH-001/KIN-001 restent partiels ; compteur128/222 inchangé.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-ground-body --path test/lab/tests/ground_body_contract_tests.cpp`.
Ground doit être activé. Les quinze CSV sont écrasés dans la destination de test
explicite ; aucun writer navigation implicite. Les builds Windows/Linux sont
réutilisés, sans SDK/binaire/worktree copié. Scratch8MiB par plateforme,
compression des sorties closes et retrait exact après archive SHA-256 vérifiée.
`storage.json` précise les limites du dernier inventaire `/tmp`.

`python -B verify.py` vérifie l'archive et les résultats conservés sans compiler.
