# Scope de publication terminale Service

Sous ARCH-001, `service-destination` sélectionne seulement navigation-service,
movement-controller, engine-driven, engine-driven-interruption et lab-physics-branch.
Il prépare la qualification de leur propriétaire terminal partagé, sans Java,
Studio, CBS ou benchmarks. Le scope `service-completion` existant reste inchangé.

19 tests du seul `test_development_scopes.py` passent par OS, via le runner avec
`--scope tools --python-test test_development_scopes.py`. Le plan réel Windows
confirme les cinq seules sélections ; aucune suite native exécutée dans ce lot.
Le premier essai Windows refuse deux créations de sous-répertoires dans le TMP
sandbox ; diagnostic conservé. Le même module passe avec TMP/TEMP possédés sous
le scratch workspace, sans changement de test ou relance native.

`qualification.json` contient commandes/stages, empreintes des sources et logs ;
`evidence.zip` conserve tous les fichiers du scratch, vérifiés avant retrait.
Aucun SDK/arbre supplémentaire. Ce scope ne qualifie pas la publication terminale
elle-même ; ARCH-001 reste ouvert et128/222 reste inchangé.

```text
python -B test/benchmarks/reports/service-destination-scope-20261102/verify.py
python -B tools/test/development.py --scope service-destination --plan
```
