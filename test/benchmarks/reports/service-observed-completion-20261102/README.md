# Service : acquittement de l’arrivée physique observée

ARCH-001/KIN-001 — 2 novembre 2026 ; référence native `8f599735a`.
Le scope indépendant est intégré dans `b01eb9f27`.

Le Service possède maintenant un reçu privé non copiable de la dernière
publication pilotée par modèle. Il conserve propriétaire, agent/requête,
génération, segment, source, réponse attendue et intervalle réservé. Chaque
mise à jour et changement de requête/route ou de liaison invalide l’identité.
La génération utilise le contrat commun sans retour à une ancienne identité :
zéro est une retraite définitive du reçu, sans arrêter l’exécution ordinaire.
Un champ uint64 est admis par le sizeof existant de l’agent ; mesure Clang dans
le contexte ABI Linux :1776→1784 octets. Aucun défaut ou budget augmenté.

L’hôte appelle l’acquittement seulement après l’application réellement réussie
et une observation fraîche, avant un autre update ou avancement de réservation.
Le reçu emprunte l’implémentation du Service, qui doit lui survivre ; l’agent
peut être supprimé, son handle générationnel refuse. Le propriétaire étranger
ne consomme pas le reçu. Le bon propriétaire le réclame avant toute requête,
y compris si une requête lève une exception ; succès/refus ne sont pas rejoués.
L’hôte sérialise les propriétaires et les sources concernés ; les callbacks de
requête ne peuvent pas les réentrer ou les modifier pendant l’acquittement.
Native ne peut pas vérifier la vérité d’un World externe à partir de valeurs.

Le propriétaire MovementStep vérifie les faits physiques exacts par valeur
(zéros signés équivalents), le repos observé et précédent, le préfixe ordonné,
la tolérance publique effective, la route/provider actuels, le support à la
pose finale et l’intervalle déjà publié dans la réservation. Il ne simule rien,
ne fait pas avancer le suivi et ne réserve aucun maintien futur. La réussite
réutilise completeDestination, extrait de la fin de segment existante : état
succeeded, aucun nouveau mouvement. La réservation reste possédée et inchangée.
Ce fait de fin logique ne promet pas de parking physique indéfini.

La portée privée refuse les actions, formations, noLocomotion, freinage et
routes composites. Une formation liée refuse par ownership ; ses seules
sorties passent par reset de requête ou échec, qui rendent l’ancien reçu
inutilisable. Aucune invalidation supplémentaire dans l’orchestrateur de
formation n’est nécessaire. Celui-ci reste inchangé ; sa complexité42 héritée
est conservée sous ARCH-001/KIN-001/LINT-002, séparée des unités du lot.

## Validation ciblée

Huit seuls contrats directs à la référence et au raccord natif Windows/Linux :
driven-motion, driven-motion-api, engine-driven, engine-driven-interruption,
engine-composite-traffic, engine-moving-formation, engine-setup,
lab-physics-branch. Les sept premiers passent sur le code natif final. Le
dernier correctif ne touche que l’ordre des vérifications de fixture : seul
lab-physics-branch est alors reconstruit et rejoué. Les empreintes natives
restent identiques entre ces deux portées ; le premier échec étendu est conservé.
Arbres configurés réutilisés. Aucun autre corpus, Java,
Studio ou benchmark. Le catalogue a sa preuve séparée de18 tests Python/OS.

30 parcours physiques complets par OS, cinq catégories, trois échelles et deux
orientations : six fins logiques acceptées ;24 refus après arrivée physique
(observation, mutation/requête, agent supprimé, réservation).3245 pas réellement
appliqués par OS. Trois variantes d’observation, trois mutations de publication
et trois invalidations de réservation sont exercées deux fois chacune.
Six contrôles supplémentaires refusent une vraie observation mobile conforme
au modèle, avant la fin du trajet. Chaque fin vérifie propriétaire étranger,
consommation unique, absence de commande/application/travail supplémentaire,
et maintien de l’occupation. Les générations32/64 vérifient incrément,
saturation et retraite permanente. Les anciennes sorties des huit CTests
restent exactes,12224 lignes par OS. Onze unités,22 décisions strictes/cognitives
propres ; diagnostics et erreurs originaux conservés, aucun seuil assoupli.

La fixture respecte le refus existant de freinage sous réservation : elle
retire explicitement sa liaison avant de demander le freinage, sans libérer
l’occupation. Le test d’agent supprimé a reproduit un refus accompagné d’un état
idle incohérent ; le résultat renvoie maintenant la sortie habituelle d’agent
inconnu/failed, sans changer l’attente. Les vérifications du but physique précèdent aussi l’acquittement qui
peut supprimer l’agent ou révoquer sa route ; la fixture ne consulte plus un
ancien contrôleur après cette mutation. Reconstruction réelle et empreintes
finales sont conservées ; aucun résultat ancien d’un binaire périmé utilisé.

![Acquittements mesurés](completion.png)

Bleu : acquittement logique accepté ; orange : refus attendu. Chaque barre
compte six parcours physiques complets ; mêmes axes sur les deux OS. La figure
vient des sorties natives, sans trajectoire reconstruite.

## Portée et suites

Un seul agent, région entière réservée exclusivement sur une durée finie,
backend linéaire privé et parcours Ground de fixture. Dense, perturbations
composées, autres topologies/domaines, contacts/actions et ports publics restent
à qualifier. Aucun mode ou ABI public C++/C/Java/Studio ajouté, aucun fallback,
arrêt instantané, renouvellement de grant ou optimisation algorithmique livré.
Prochaine tranche : qualifier le propriétaire composé face aux perturbations,
puis l’admission dense, avant les parités publiques. remaining128/222,
11 tickets actifs ; aucune qualification globale ni clôture de ces tickets.

O(1) propre aux faits/identités, stockage fixe du reçu et un uint64 par agent.
Le reçu retient une référence partagée à la table existante, sans recopier ses
réservations. Route, support, callbacks, diagnostic, allocation/libération
conservent leurs coûts propres. Aucune amélioration CPU annoncée.

Preuve archivée et vérifiée avant retrait du scratch. La prévision16MiB a été
dépassée ponctuellement par19 684 448 octets de logs accumulés ; leur compression
vérifiée a ramené le scratch à4 718 427 octets. Les cohortes suivantes compressent
leurs logs fermés avant copie/rétention. Aucun SDK, binaire ou arbre configuré
dupliqué. storage.json distingue ce dépassement et le contrôle final Linux,
sans déduire une rétention historique complète de /tmp. Vérification :
`python -B -X utf8 verify.py` dans ce dossier.
