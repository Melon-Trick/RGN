# Studio : identité et version des sources de navigation

KIN-001 / ARCH-001 / REG-002, base `cbb732c1`, 28 octobre 2026.

Le reçu rouge reproduit une collision de provenance : `Runner::current` et
`reportCurrent` acceptaient un document indépendant ayant la même révision.
Ni les corps, ni les providers, ni le rapport ne provenaient pourtant de cette
source. Un numéro de révision local ne constitue pas une identité de document.

`DocumentSourceIdentity` est maintenant une identité opaque, immuable et détenue.
Chaque nouveau document/chargement reçoit son identité ; copies et snapshots
partagent celle de leur source. Runner conserve séparément source d'exécution
et source du rapport, y compris lors d'un build refusé. La continuation capture
également cette provenance. Les pins empêchent la réutilisation d'adresse tant
qu'un propriétaire existe, sans retenir le document ou son historique géométrique.

Le contrôle chaud est O(1) en temps/espace auxiliaire : identité et révision,
aucune allocation, callback ou empreinte du contenu. Chaque identité a son
allocation de taille fixe ; snapshots, builds, allocations et libérations finales
gardent leurs coûts propres. Aucun gain CPU/RSS n'est revendiqué. L'identité n'est
ni sérialisée, ni un réglage utilisateur, ni une nouvelle autorité de mouvement.
Le schéma JSON reste inchangé. Les modifications publiques de géométrie ou de
configuration doivent toujours avancer la révision via l'éditeur/l'application ;
ce correctif ne détecte pas des écritures arbitraires non versionnées.

Une requête étrangère est refusée avant cancellation/révocation de la vraie
source. Les éditions versionnées de cette même source gardent leur invalidation
existante. Les jobs capturent identité/version et read-set de continuation avant
le préparateur interchangeable, puis rattachent ces reçus indépendamment du résultat
fourni. L'import capture l'identité et la version du document d'origine ;
l'ancienne signature scalaire et tous ses appels sont remplacés. La publication
applicative vérifie origine et destination : un import autorisé peut changer de
source, mais une autre scène ne peut pas adopter un job par collision de révisions.

## Cinq catégories

- Provenance : documents distincts de révision égale, rapports et continuations
  étrangères refusés ; step/reset ne déplacent ni ne réinitialisent la vraie source.
- Durée de vie : deux formes de copie/snapshot acceptées, document temporaire
  détruit avec pin conservé, dernier propriétaire libéré, rapport d'un build refusé
  distinct d'une source d'exécution valide.
- Mutations en action : deux cartes/deux sens, géométrie bloquante et rayon du
  profil modifié, soit huit cas par OS. Observation/programme/modèle, horloges,
  trails et propriétaire d'action restent inchangés sur refus. Undo produit une
  nouvelle version et ne renouvelle pas l'ancienne autorisation.
- Asynchronisme : la requête étrangère conserve le ticket d'intents pending ;
  les deux familles conservent leurs 16 comparaisons exactes sync/async par OS.
  Les jobs réels et le préparateur substitué, qui forge sa révision de retour,
  conservent le reçu d'origine imposé par SceneJob.
- Publication Windows : deux sources étrangères et deux captures périmées refusées,
  deux publications fraîches admises, puis six arrivées au repos avec l'autorité
  attendue. Imports : origine ancienne et destination nouvelle restent distinctes.

Les huit mutations terminent après **réinitialisation explicite du simulateur**,
pas après une replanification physique en vol. Les quatre parcours de continuation
historiques restent complets ; leurs guides d'action sont identiques à la référence
conservée, sur les deux OS. Cela ne résout pas la réponse aux contacts, les autres
gabarits ou la récupération physique générique après mutation d'un monde réel.
Les rapports cinématiques gardent `physics=not_simulated`, `verdict=unverified`.

Six seuls CTests Windows et cinq Linux, via le runner de développement et chemins
explicites. Le seul contrat retouché après revue/formatage est rejoué sous Windows ;
les autres campagnes ne sont pas répétées. Les deux archives Native C++ restent
identiques à leur capture initiale. Aucun benchmark ni test Java n'est lancé.
Douze unités passent la revue stricte/cognitive finale avec le filtre standard.
Le contrôle élargi des headers retrouve deux constats également reproduits sur
la base par overlay de fichiers : 43 octets de padding dans Runner et initialiseur
redondant d'`ActorObservation::dynamics`. Ils restent sous LINT-002/ARCH-001 ; aucune
revue globale propre de tous les headers n'est annoncée.
Memcheck du seul contrat Document/édition : 39 442 384 allocations/libérations,
zéro erreur et zéro octet restant. Ce résultat ne qualifie pas la mémoire du
consommateur Jolt, dont l'incompatibilité antérieure n'est pas rejouée.

![Périmètre contrôlé](metrics.png)

Les sorties d'intents dépassaient l'estimation initiale de 128 Mio : 280 414 231
octets Windows, compressés en 11 745 088 octets avant retrait. La rétention est
corrigée avant Linux : plafond de scratch 384 Mio, une seule plateforme brute
à la fois, compression/vérification dans `/tmp` avant copie. Aucun budget de
navigation n'est modifié et aucun SDK n'est dupliqué. Le premier lancement Linux
s'arrête avant tests pour préserver un ancien dossier ; le wrapper final le met
temporairement à l'écart et le restaure avec toutes ses empreintes inchangées.
Le reçu `cleanup.json` conserve le retrait des sorties brutes des deux plateformes
et du dernier rejeu Windows : 564 272 359 octets logiques au total. Les copies
de scratch sont retirées après vérification intégrale ; seul `NEXT.json` reste
dans leur propriétaire. Builds configurés et ancien dossier Linux sont conservés.
Cela ne mesure pas une contraction du VHD WSL ni une baisse de mémoire du moteur.

Rejeu : `studio-document-source`, plus sa variante Windows pour la publication
applicative. Le scope ponctuel `studio-document-regression` désigne seulement la
continuation d'action. `verify.py --check-source` contrôle les archives imbriquées,
reçus, compteurs, guides conservés et sources. Les limites physiques restent
ouvertes ; compteur `remaining` inchangé à 128/222, 94 ouvertes.
