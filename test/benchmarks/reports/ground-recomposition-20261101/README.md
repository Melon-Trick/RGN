# Cinq recompositions Ground explicitement autorisées

1er novembre 2026, ARCH-001/KIN-001 ; parent `5b68e4bf5`.

Le nouveau contrat privé compose les propriétaires déjà qualifiés, sans modifier
la navigation. Une première commande réellement appliquée retient un arrêt ;
l'hôte modifie ensuite sa source. L'ancien propriétaire refuse sans avancer
le corps, puis reste terminal sans nouveau crédit dépensé. Après libération de
l'attempt et observation du corps actuel, le test donne explicitement une
nouvelle autorisation. `AttemptJourney::travel` construit son nouveau plan,
curseur et continuation ; le même World reste seul exécuteur et le même objet
ledger conserve le travail déjà consommé ; l’horloge garde les pas acquittés.

Cinq cas, un par catégorie : permission de sommeil, déplacement aller-retour du
World, remplacement à position égale, pas physique hôte supplémentaire, et
permission modifiée après capture. Les échelles0,5/1/2, orientations et sens de
route varient, avec linear/cubicHermite/gradientDescentNaturalSpline. Ce sont
cinq combinaisons explicites, pas leur produit cartésien. Le terrain est plat,
la capsule historique, les acteurs environnants statiques.

Le remplacement initialise explicitement un autre corps : sa nouvelle
observation stationnaire remplace l'historique de dérivée/contrôle de l'ancien.
Ce n'est pas un arrêt instantané de navigation. Le pas hôte supplémentaire
utilise WorldAttempt et son reçu réel : cinq opérations supplémentaires, un
update/intervalle acquitté, aucune double intégration. Le changement tardif
conserve le coût du rejeu avant le refus vivant ; aucun remboursement.

Chaque nouvelle composition arrive au repos au but puis revient par la même
pipeline physique. Les assertions vérifient les observations/dérivées réelles,
l'achèvement ordonné et les limites historiques :2048 pas par jambe,81 920 000
opérations par épisode, interrompu inclus. La durée observée de la première
jambe inclut son préfixe interrompu. Ce contrôle de ces cinq parcours ne promet
pas un nouveau contrat public de deadline pour toute recomposition.

Résultats par OS : cinq allers-retours complets,765/1797/917/1232/804 updates
(setup compris),359190/1835715/556146/354257/388268 opérations cumulées.
Les cinq lignes sont identiques entre Windows et Linux. Les trois seuls CTests
directs passent : physics-branch et terminal-linear/natural. Les deux anciens
parcours CLI conservent exactement résultats,updates,travail,octets déclarés et
CSV face au [lot précédent](../ground-arrival-refusal-20261101/README.md).
Les anciennes régressions de refus/quota/receipt restent actives dans le contrat
de branche. Aucun autre composant,Studio,Java,CBS ou benchmark général lancé.

Deux fichiers de tests seulement : contrat cohésif de recomposition et deux
lignes de raccord dans le contrat de parcours existant. Aucun nouveau framework,
mode,API/ABI,algorithme ou réglage de production. Quatre décisions finales
strictes/cognitives et format propres ; premiers diagnostics de deux includes
conservés. Le candidat Windows passait déjà avant ces réparations ; les deux
OS sont ensuite validés sur les sources finales.

Ces autorisations viennent explicitement du test hôte, jamais d'une réaction
automatique à un refus. Cela ne qualifie ni mutation concurrente,obstacle
inconnu,multi-agent dense,action ou port physique public. ARCH-001/KIN-001 restent
partiels,128/222 inchangé. Suite : raccorder la préparation Engine au contrat
de rollout capturé existant avant toute exposition physique publique.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build
<build-existant> --scope lab-physics-branch --scope lab-terminal-profile --path
test/lab/tests/support/ground_recomposition_contract.h`. Ground activé ; mêmes
arbres/outils/limites. Scratch8MiB par plateforme, compression des sorties closes
et archive vérifiée avant retrait exact ; aucun SDK/binaire/worktree copié.
La trace de chaque nouveau parcours reste temporairement dans un stream de
fixture bornée, non exportée ; les observations sont vérifiées à chaque update
et les résultats retenus dans stdout. Aucun writer runtime ajouté.

`python -B verify.py` vérifie les preuves retenues sans compiler.
