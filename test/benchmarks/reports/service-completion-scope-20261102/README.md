# Sélection ciblée du Service

ARCH-001/KIN-001 — 2 novembre 2026 ; parent `8f599735a`.

Le scope `service-completion` compose huit seuls contrats directs du Service,
de ses registres, du mouvement piloté et de son consommateur physique Lab.
Les cibles existent déjà ; aucune dépendance Java, Studio, benchmark ou Python
implicite. Le test explicite conserve leur liste et leur ordre.

`tools/test/development.py --scope tools --python-test test_development_scopes.py`
passe18 tests sur Windows et Linux. Les seules étapes sont diff, révision et
ce fichier Python ; aucun contrat natif lancé pour qualifier ce catalogue.
Les temporaires Windows sont possédés sous le scratch du lot. Cette preuve ne
qualifie pas le futur acquittement natif, traité dans un commit distinct.

Les logs et commandes sont dans `qualification.json`. Vérification :
`python -B -X utf8 verify.py`. Aucun changement d'algorithme ou budget ;
ARCH-001/KIN-001 et le compteur128/222 restent ouverts.
