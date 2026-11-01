# Composition privée de mise à jour Service

1er novembre 2026, ARCH-001/KIN-001 ; parent `c1e1a213b`.

Les étapes Service consommaient déjà `IDrivenMovementPreparation`, mais leur
point de composition restait lié à `NavigationDrivenForecast.model`. L'entrée
privée `ServiceUpdate::update` reçoit maintenant le producteur sous son contrat,
ses réglages et son observation. Le chemin public construit son adaptateur
modèle historique puis emprunte cette même entrée. Aucun nouveau mode, méthode
publique ou modèle chargé d'un World n'est ajouté.

La requête `ServiceDrivenPreparation` n'est pas encore admise : un producteur
nul est une entrée driven invalide, distincte de l'absence de requête driven
(mouvement ordinaire). Les mêmes gardes d'agent, formation, entrée et action
s'exécutent dans le même ordre. Après ces gardes seulement, le propriétaire
construit la vue nonnull `StepContext::DrivenInput`. Action, mouvement, admission
réservée, finition et publication des reçus gardent leurs implémentations.
`extraction.json` vérifie les gardes et la fin d'orchestration inchangées ainsi
que les déclarations publiques et le seul ajout de chemin privé du test.

La composition publique construit des objets de pile avant les gardes, sans
appel de modèle, validation, allocation ou retenue supplémentaire de modèle.
Les requêtes conservent uniquement des références ; le fournisseur reste vivant
au-delà de sa vue, jusqu'au retour de l'entrée. Aucune référence ne passe dans
un agent ou une opération différée. Un tuple de demande supplémentaire sur la
pile ne modifie pas les états retenus par agent ni les budgets de recherche.
La validité intrinsèque conserve l'ordre producteur/réglages/observation du
forecast public. Elle ne vérifie ni fraîcheur d'un World, permission d'hôte,
enveloppe physique continue ou acquittement externe.

Les propositions d'action restent fournies par leur propriétaire existant.
Un producteur ordinaire ne devient pas un prédicteur d'action en empruntant cette
entrée ; le garde d'action existant reste obligatoire. La publication logique
du Service n'est pas une transaction physique avec rollback d'un monde hôte.
Un futur adaptateur capturé doit lier observation, horloge, source, sérialisation
et quotas de son propriétaire ; application/revalidation/acquittement restent
distincts avant toute nouvelle exposition publique.

Le test réutilise le producteur indépendant du contrat Motion précédent, sans
copier son algorithme ni créer un shim `INavigationMotionModel`. Trente variantes
(trois échelles, deux sens, cinq catégories) passent par les vrais propriétaires
Service : succès, validité refusée, préparation refusée, conflit réservé et
exception originale. Un handle absent refuse avant validation/préparation. Les
préparations refusées ou levées gardent leur débit réel ; aucun retry/refund.
Le conflit est un tube déplacé réellement enregistré, sa cause brute reste
accessible et aucun reçu applicable n'est publié.

Six comparaisons supplémentaires confrontent le vrai adaptateur modèle à
l'entrée publique sur des playbacks indépendants : commandes, état corporel,
contrôles, travail, cycle de vie et provenance exacts. Six entrées avec producteur
nul refusent explicitement sans revenir au mouvement ordinaire. Ce lot qualifie
le point de composition natif, pas encore une application physique via ce point.

Cinq seuls CTests passent avant/après sur Windows et Linux, scope
`driven-engine-origin` : engine-driven, engine-driven-interruption,
engine-composite-traffic, engine-async-publication et driven-motion-api.
Les111 lignes historiques restent exactes par OS après retrait des deux nouveaux
marqueurs du contrat ; aucune comparaison entre OS n'est déduite. Dix décisions
finales strictes/cognitives et le format couvrent les cinq sources : neuf passent.
La seule décision cognitive en échec reste `composedReplay`55 sous seuil25,
héritée et déjà suivie sous LINT-002/ARCH-001. Son corps est exactement identique
à la référence, empreinte conservée dans `review-inherited.json`. Le nouveau
helper et les propriétaires modifiés passent ; aucune suppression ou hausse
de seuil ne transforme ce constat hérité en réussite globale. Le test
Engine reçoit seul l'include privé nécessaire ; aucun export SDK ajouté.

Les premiers diagnostics sont conservés : include privé absent du contexte de
test et25 dépendances d'include transitives/inutilisées dans l'en-tête Service.
Les includes directs sont réparés, sans changement de déclarations ou seuil.
Une revue des tests faite avant la fin de reconfiguration Linux a encore vu
l'ancien contexte sans include privé ; elle n'est pas présentée comme qualifiée.
La revue finale des tests utilise le contexte effectivement reconfiguré.
Les arbres/outils configurés sont réutilisés ; pas de nouvelle copie SDK ou de
campagne Java/Studio/Lab non concernée.

Coût propre O(1) de liaison/dispatch et pile, aucune allocation, nouvelle
évaluation de modèle ou rétention par agent. Les validations, fitting, requêtes,
callbacks, allocations et libérations gardent leurs coûts propres. Aucun gain
CPU, défaut numérique, budget ou ABI publique changé. Le certificat reste celui
des propriétaires appelés ; l'entrée n'ajoute aucune garantie physique.

Suite : qualifier la capture Lab sur cette entrée Service avec les mêmes
source/application/acquittement séparés, avant un port public. Les segments
sphériques du [parcours réservé privé](../reserved-physical-journey-20261101/README.md)
ne prouvent pas une enveloppe physique continue. Dense, actions, autres corps
et parités physiques restent ouverts ; ARCH-001/KIN-001 partiels,128/222 inchangé.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope driven-engine-origin` avec les cinq chemins de `plan.json` et le seul
`modules/rgn-engine/tests/CMakeLists.txt` déclarés dans l'archive.
Scratch8MiB par plateforme, logs clos compressés/vérifiés, archive vérifiée avant
retrait exact du scratch. Les builds sont conservés ; `storage.json` borne le
contrôle final Linux sans prétendre restituer toute la rétention passée de `/tmp`.
`python -B verify.py` vérifie les preuves sans compiler.
