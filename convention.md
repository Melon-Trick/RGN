# Conventions de travail

Décisions détaillées : [cahier des charges](cahier_des_charges.md).
Règles applicables : [AGENTS.md](AGENTS.md) et [CODE_REVIEW.md](CODE_REVIEW.md).

## Commits et suivi

Titres classiques demandés par l’utilisateur : `docs: ...`, `chore: ...`,
`feat: ...`, `fix: ...`, `perf: ...`, `test: ...`, avec scope facultatif.
Un seul type par commit ; pas de préfixe de ticket obligatoire.
Commit et push d’une unité cohérente après sa validation ciblée.
La suppression autorisée suspend les anciens produits : ne pas la décrire
comme une refonte implémentée ou une amélioration de performances.

Le suivi actif décrit exigences, propositions, prochaines actions et limites.
Les états précédents sont dans Git, pas dans une archive de tickets fermés.
Un travail retiré n’est pas corrigé ; une ancienne preuve ne qualifie pas le
nouveau moteur. Ne cocher que les actions effectivement démontrées.

## Code et décisions

SOLID avec contrats courts et cohérents, ownership explicite et composition.
Pas de framework spéculatif ni de duplication d’algorithmes entre bindings.
Trois sources solides par choix technique, avec limites et alternatives.
Paramètres comportementaux publics, configuration commune et par profil,
défauts centralisés ; pas de hard coding dans les consommateurs.
Catalogue propriétaire pour clés de format ; enums pour ensembles fermés.
En Java, les qualifications de packages restent dans les imports ; les types
imbriqués peuvent être nommés via leur propriétaire importé. C++ inchangé.

## Validation

Uniquement le composant modifié et ses régressions directes. Pas de campagne
globale automatique. Conserver résultats négatifs et hypothèses, ne pas adapter
le comportement à une fixture. Les performances exigent même travail, mêmes
résultats/configuration et mesures comparables ; documenter la complexité.
FlameGraph, allocations et pic mémoire se complètent.
