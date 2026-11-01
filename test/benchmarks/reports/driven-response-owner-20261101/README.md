# Finalisation Motion partagée

1er novembre 2026, ARCH-001/KIN-001 ; parent `5aa0df9d7`.

`motion_detail::completeDrivenStep` possède maintenant la fin du pas piloté :
validité de la réponse, dernier contrôle de support, enregistrement du suivi,
commande physique et provenance. `prepareDrivenStep` réutilise cette fonction
sous sa transaction existante. Le corps extrait est identique après les seules
substitutions de paramètres/valeur de retour ; préparation du corps et façades
publiques restent identiques. Aucun chemin de finalisation concurrent conservé.

Ce contrat interne reçoit un corps complet déjà certifié et l’intention du même
contrôleur/source, sous transaction active et plan continu admis. Son appelant
possède les certificats de dynamique/capacité/source, l’admission suivante et le
rollback ; ce noyau vérifie encore la validité intrinsèque et le segment de
support avant tout enregistrement. Un refus ne publie ni mouvement ni origine,
mais conserve le travail mesuré. Les exceptions d’oracle gardent leur effet et
leur type. Aucun fit, modèle, intégration World ou permission hôte ajouté.

Les cinq contrats gardent leurs propriétaires : intention ordonnée du contrôleur,
corps candidat préparé par sa stratégie, certificat dynamique chez le producteur
et support final chez Motion, admission réservée/transaction chez le consommateur,
application/acquittement chez l’hôte. La fonction est un contrat statique du
propriétaire Motion, sans nouvelle hiérarchie ni rétention par agent. Elle expose
uniquement la capacité nécessaire au prochain producteur terminal ; aucune
dépendance native vers Lab, Engine ou un modèle concret. Une capture hostParking
avec accélération reste advanced ; seul le cas historique sans accélération est
parked. Ce fait ne crée aucune promesse physique d’immobilité.

Le travail propre est O(1) en temps/valeurs et sans allocation ni évaluation de
backend. Coûts de l’oracle, de l’enregistrement, callbacks, allocations et
libérations restent distincts. Aucun gain CPU n’est revendiqué.

Trente variantes par OS, trois échelles/deux sens, cinq catégories : modèle,
stationnement explicite, capture avec accélération, corps invalide, support
refusé. Dix-huit réponses et douze refus, avec provenance, débit transmis,
réponse physique et rollback vérifiés. Ces fixtures testent la finalisation ;
elles ne prétendent pas mesurer sept intégrations physiques réelles.

Six seuls CTests passent avant/après sur Windows et Linux : driven-motion,
driven-motion-api, engine-driven, engine-driven-interruption,
engine-composite-traffic et lab-physics-branch. Les 10129 lignes historiques Windows
et 10129 Linux restent exactement identiques après retrait du seul nouveau bloc.
La revue stricte/cognitive du noyau et du contrat passe : six décisions sur trois
sources ; le point d’entrée de test change seulement un include/un appel.
Un include cstddef inutilisé dans la nouvelle fixture a été retiré après la
première cohorte. Les deux seuls contrats driven-work passent ensuite par OS,
avec recompilation réelle de driven-motion, mêmes sorties et entrées finales
concordantes. Le diagnostic initial est conservé ; aucun seuil de revue modifié.

Rejeu : `python -B -X utf8 tools/test/development.py --build <arbre-existant>
--scope driven-body --scope lab-physics-branch`, avec les quatre chemins du lot
explicités dans `plan.json` archivé. Aucun Java, Studio ou benchmark ajouté.
`python -B verify.py` vérifie l’archive et les preuves sans reconstruire.

Les arbres/outils existants sont réutilisés. Scratch borné à16MiB, sorties closes
compressées sans perte, archivage vérifié avant retrait exact du scratch Windows.
Le scratch Linux final est absent ; `storage.json` précise la portée de cette
observation, sans prétendre restituer toute son histoire temporaire.

Cette extraction prépare le raccord des candidats terminaux au Service ; elle
ne livre pas ce raccord ni un parcours physique Service complet. Dense, actions,
enveloppe physique continue et parités restent ouverts. API/ABI/défauts/budgets
publics inchangés ; ARCH-001/KIN-001 partiels, remaining128/222 inchangé.
