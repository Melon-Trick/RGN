# Producteur piloté séparé de l'admission réservée

1er novembre 2026, ARCH-001/KIN-001. Référence Native `9e4f4b278` ; base
d'intégration `217cdd8c3`, dont le correctif de runner ne change aucun input C++.

L'admission réservée appelait directement la préparation par modèle. Le contrat
privé `IDrivenMovementPreparation` lui fournit maintenant un candidat complet,
son origine de calcul et son coût. `ModelDrivenMovementPreparation` emprunte
le modèle et appelle le chemin public existant, sans nouvelle intégration.
L'ancienne entrée publique construit cet adaptateur puis délègue : signatures,
types publics et configuration restent inchangés. Aucun code d'admission
concurrent n'est conservé.

Le corps d'admission existant est conservé, hors espaces et deux substitutions
explicites : validité intrinsèque du producteur et invocation de préparation.
`extraction.json` retient cette comparaison. La décision d'attente sous promesse
de parking, la vérification complète de l'enveloppe réservée et la transaction
de suivi gardent leurs propriétaires et leur ordre. Le compte d'un candidat
refusé est conservé ; un refus ou une exception ne déclenche aucun retry.

La frontière emprunte seulement ses entrées pendant un appel sérialisé. Aucun
contrôleur/source/callback ne s'échappe, aucun World n'est accessible ; le
producteur possède ses coûts réels et sa validité de source. Les exceptions
gardent leur type et leurs effets. Son candidat peut avancer provisoirement le
curseur ; le consommateur conserve une transaction extérieure pour l'admission.
L'origine de calcul n'est pas un nouveau certificat de contact ou de physique.

Les cinq contrats restent chez les propriétaires existants : objectif/plan et
configuration du demandeur ; candidat produit sans mouvement hôte ; garanties
de calcul/support portées par son producteur ; admission réservée atomique du
curseur ; application physique unique ultérieure par l'hôte. La fraîcheur d'une
source physique et son acquittement ne sont pas ajoutés implicitement ici.

Un second producteur de test effectue une intégration de translation bornée et
une requête native de support, sans INavigationMotionModel. Trente variantes
croisent trois échelles,deux sens et cinq catégories : admission,source invalide,
refus du producteur,refus de réservation,exception. Le débit réel reste visible
après rollback ; l'origine ne fuit jamais après refus et aucun second appel ne
sert de fallback. Les attentes du chemin modèle restent testées historiquement.
Le premier essai de conflit utilisait une identité non enregistrée : refus
invalidRequest correct. La fixture réserve maintenant une voie explicitement
décalée sous son identité enregistrée ; la même admission signale conflict.
L'échec initial reste conservé, sans modification de règle de production.

Les deux seuls CTests `driven-motion`/`driven-motion-api` passent avant/après sur
chaque OS. Trente-six lignes natives de valeurs historiques restent exactement
égales par OS, hors le seul nouveau marqueur de substitution ; cette comparaison
n'est pas une qualification globale. Les tests C continuent leurs vérifications
de reçus/stockage/appels réels. Huit décisions finales strictes/cognitives et le
format couvrent les quatre sources. Les premiers diagnostics de nom de paramètre
et d'include sont conservés puis corrigés. Aucun benchmark,Studio,Java,Lab ou
autre campagne Native ajouté à cette extraction.

Le build Linux final dure740,84s : son log rapporte424,7s de configuration et
15,4s de génération après les nouveaux headers, puis sept actions Ninja dont
deux compilations. Les deux tests prennent0,64s. Cette latence est conservée,
sans attributer tout le coût au compilateur ni annoncer un gain de build ;
les mêmes outils/arbres sont réutilisés, sans contourner les gardes.

Coût supplémentaire propre : dispatch et emprunt O(1), stockage de pile O(1),
sans allocation ou état par agent. Coûts du producteur,preview,oracle,réservation,
callbacks,allocations et reclamation séparés ; aucune amélioration CPU annoncée.
Aucun défaut numérique,quota,tolérance,algorithme ou règle de collision changé.
Le chantier reste architecture-first, sans nouvelle capacité publique.

Engine utilise encore directement le modèle à son point de composition ; le
contrat ne branche pas encore un rollout physique capturé dans cette façade.
Prochain lot : injecter ce producteur dans son contexte d'exécution, avec durée
de vie empruntée explicite, avant tout port physique public. Actions,dense et
parités de cette future capacité restent ouverts. ARCH-001/KIN-001 partiels,
128/222 inchangé.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope driven-work --path modules/rgn-engine/internal/rgn/motion/control/driven_preparation.h
--path modules/rgn-engine/src/motion/control/navigation_reserved_driven_movement.cpp
--path modules/rgn-engine/tests/include/rgn/test/driven_preparation_contract.h
--path modules/rgn-engine/tests/driven_motion_tests.cpp`.
Mêmes arbres/outils configurés ; aucun SDK,binaire ou worktree copié. Scratch8MiB
par plateforme ; sorties closes compressées,archive vérifiée avant retrait exact.
`storage.json` borne l'inventaire final Linux. La latence Git de la référence et
la réparation du bootstrap CRLF sont conservées ; le runner corrigé a son
[lot distinct](../scoped-git-readonly-20261101/README.md).

`python -B verify.py` vérifie les preuves retenues sans compiler.
