# Cause de refus de préparation d'arrivée conservée

1er novembre 2026, ARCH-001/KIN-001 ; parent `cf4bf3614`.

Le consommateur privé d'arrivée convertissait toute absence de candidat en
`workLimit`. Après l'ajout du garde de source, un arrêt invalidé était ainsi
présenté comme un budget épuisé. Le témoin rouge Windows reproduit cette perte
de cause, sans nouvelle application physique. Les deux autres contrats directs
passent déjà sur cette référence.

La préparation renvoie maintenant une variante fermée : candidat complet ou
`PhysicsBranchFailure`. Le consommateur conserve cette cause dans son diagnostic,
sans la déduire du compteur ni transformer une erreur fatale en refus de quota.
La stratégie, les certificats, l'application et le contrôle vivant restent chez
leurs propriétaires ; aucune nouvelle autorité, méthode virtuelle, ABI ou option.
La sélection de la continuation précédemment certifiée reste explicite et ne
renouvelle pas une source invalidée.

Trente cas vérifient le chemin complet jusqu'au consommateur d'arrivée après
les cinq catégories de mutation : trois échelles et arrêt retenu/actif. Le refus
reste `staleSource`, sans candidat publié, replay ni crédit supplémentaire.
Six autres cas retiennent tout le travail disponible sous le ledger existant :
le vrai refus de préparation reste `workLimit`, sans application ni remboursement.
Ils partagent désormais le ledger de la fixture et de sa capture. Les six refus
de source de l'exécuteur d'arrivée restent actifs.

Trois seuls CTests par OS passent : physics-branch et terminal-linear/natural.
Les deux parcours CLI terminaux conservent exactement résultats, nombre d'updates,
crédits et octets déclarés ; les deux CSV finaux écrasés par le CLI sont exacts
face au [lot précédent](../ground-continuation-source-20261101/README.md).
Deux allers-retours internes restent aussi actifs dans le contrat de branche.
Le premier collecteur attendait six résultats CLI ; il est corrigé contre la
sélection réelle de deux cas, sans changement de source/test/seuil. Les432 applications d'arrêt après
refus de quota passent toujours. Six décisions strictes/cognitives et le format
couvrent les trois sources. Aucun autre composant, Java, Studio, corps étendu ou
benchmark général lancé ; les qualifications antérieures gardent leurs dates.

La variante possède seulement son candidat ou son refus ; pas de nouvelle
allocation ou état de cycle de vie. Aucune optimisation ou mesure CPU annoncée,
aucun défaut/plafond augmenté. Le refus ne prouve ni arrêt immédiat ni progrès
universel. La recomposition explicitement autorisée après nouvelle observation,
dense, actions et parités physiques publiques restent ouverts. ARCH-001/KIN-001
restent partiels ;128/222 inchangé.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-physics-branch --scope lab-terminal-profile --path
test/lab/tests/support/ground_attempt_journey.h`. Ground activé ; arbres et outils
existants réutilisés. Scratch8MiB par plateforme ; archive SHA-256 vérifiée avant
retrait exact. Aucun SDK/binaire/worktree copié. `storage.json` borne l'inventaire
final Linux ; navigation sans nouveau writer implicite.

`python -B verify.py` vérifie les preuves retenues sans compiler.
