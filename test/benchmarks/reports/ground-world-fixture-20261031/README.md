# Fixture Ground physique partagée

31 octobre 2026 — ARCH-001/KIN-001, référence `4e7bedc5`.

La préparation du monde physique Ground appartient maintenant au helper de test
`support/ground_world_fixture.h`. Le test historique réutilise ce propriétaire
synchrone : scénario, terrain, Engine, agent et World vivent pendant son callback ;
le résultat du callback ne doit pas les emprunter. Aucun algorithme, configuration,
mode, autorité physique ou budget de production ne change.

Le bloc de préparation extrait est identique hors espaces/commentaires. Le test
Ground passe sous Windows et Linux ; son stdout et ses12 CSV plats par OS sont
identiques aux preuves vérifiées du parent. Les préparateurs historiques7/8
conservent chacun12/12 allers-retours par OS, avec leurs assertions physiques de
maintien/sommeil. Les unités finales Ground/helper passent strict et cognitif.
Les logs de feedback contiennent également le contrat branche sélectionné dans
ce même build ; ce lot ne qualifie que la fixture Ground historique. Les nouveaux
parcours privés seront livrés séparément. Aucun passage global déduit.

`qualification.json` conserve les hashes actuels, la comparaison et les24 hashes
CSV ; ces données brutes identiques restent dans l’archive parent indiquée.
`evidence.tar.xz` conserve les commandes/logs ciblés et contrôles, relus par hash.
Les builds configurés sont réutilisés ; aucune copie SDK ou worktree ajouté.
ARCH-001/KIN-001 restent ouverts ; compteur128/222 inchangé.
