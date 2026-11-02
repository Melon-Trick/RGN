# Scope ciblé des cohortes physiques

Sous ARCH-001, `lab-physical-cohort` sélectionne seulement les cinq CTests
`lab-physical-cohort-0` à `-4`, sur la cible existante `rgn.lab-physics-branch`.
Le composer avec `lab-physics-branch` ajoute le contrat historique sans dupliquer
la cible. Aucun Native, Java, Studio, CBS ou benchmark n’est exécuté dans ce lot.
Les parcours physiques gardent leur [qualification précédente](../physical-cohort-completion-20261102/README.md).

20 tests du seul `test_development_scopes.py` passent sur Windows et Linux via
`tools/test/development.py --scope tools --python-test test_development_scopes.py`.
Les autres scopes restent strictement identiques au parent. Le registre demeure
la seule source de sélection ; aucun branchement ajouté dans le runner.

Le premier contrôle de plan utilisait l’inventaire global, trop large pour ce
lot. Ses résultats sont conservés ; les deux plans finaux sont bornés par
`--path` aux seuls fichiers du composant. Ils confirment cinq catégories, puis
six contrats avec l’ancien Lab, sans Java/Python implicites. Les TMP Windows
sont possédés dans le workspace ; les sorties Linux terminées sont copiées
avant retrait de leur propriétaire `/tmp`. Aucun SDK ou arbre ajouté.

Commandes, snapshots, logs, plans et empreintes sont dans `evidence.zip` et
`qualification.json`. Scratch borné2Mio et archive intégralement vérifiée
avant retrait.128/222 et11 tickets restent inchangés ; cette preuve concerne
la sélection et ne constitue pas un nouveau passage physique.

```text
python -B test/benchmarks/reports/physical-cohort-scope-20261102/verify.py
python -B tools/test/development.py --scope lab-physical-cohort --scope lab-physics-branch --plan --path test/lab/tests/support/ground_service_completion.h
```
