# Scope direct des contacts physiques partagés

Sous ARCH-001, depuis `eda616f2d`, `lab-shared-scene` construit uniquement
`rgn.lab-shared-scene` et sélectionne ses cinq CTests. Le composer avec
`lab-physics-branch` conserve les deux targets et les six contrats sans doublon.
Le catalogue reste la source unique ; aucun branchement du runner, Java, Studio
ou benchmark ajouté.

Un témoin rouge Windows reproduit `Unknown scopes: lab-shared-scene`, avec les
20 autres tests du fichier passant. Après ajout : **21 tests du seul fichier
`test_development_scopes.py` passent sur Windows et Linux** via le runner de
développement. Le nouveau contrat vérifie sélection isolée, répétition idempotente
et composition avec le propriétaire de branche. Tous les autres scopes sont
strictement identiques au parent.

Les deux vrais plans CLI par OS utilisent un `--path` explicite et confirment
cinq/six contrats, sans Java/Python implicites. La sélection directe est identique
au profil des [cinq catégories physiques déjà qualifiées](../jolt-shared-scene-20261102/README.md).
**Aucun test natif n’est relancé pour ce lot de sélection** ; contacts, refus et
limites de capture conservent leur preuve précédente. Compteurs128/222 et11
tickets inchangés.

```text
python -B tools/test/development.py --scope lab-shared-scene --plan --path test/lab/tests/shared_scene_tests.cpp
python -B tools/test/development.py --scope tools --python-test test_development_scopes.py --path tools/test/development.json --path tools/test/test_development_scopes.py
```

Commandes, sources, échec initial et résultats sont dans `evidence.zip`, vérifié
fichier par fichier et indexé dans `qualification.json`. Scratch borné à2 MiB,
sorties Linux terminées copiées avant vérification/retrait ; builds et SDK
existants conservés. Les champs de stockage distinguent constat final et
rétention historique. Vérifier sans rebuild : `python verify.py`.
